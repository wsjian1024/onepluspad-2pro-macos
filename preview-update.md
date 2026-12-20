<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# preview 保留数据升级

适用于已安装本项目的平板。目标是只更新 ESP 启动文件，保留分区表、Android 存储和 macOS 系统盘、用户文件与设置。全程只用 `tools/install update`。**无法兼容就停下**，不要改用 `--keep-android-linux`（清空 macOS）、`--erase-android` 或手动刷分区。

开始前按 [AI 助手安装流程](docs/AGENT-INSTALL.md#第-0-步问清楚)核对目标设备、已装版本、内存、容量、原布局和分区大小、原安装备份及重要数据备份。下例对应一加平板 2 Pro，16 GB 内存、512 GB 存储、Android 64 GiB + macOS。参数以原安装为准。操作设备须有本次授权。

## 1. 在 Mac 上给本次升级打标签

从下一次升级开始，**每次新升级先打标签**，不补打已完成的升级。格式为 `{主 tag}-preview.{N}`。主 tag 是该提交对应的上游正式标签，保留 `v` 前缀。取私有 `origin` 下同一主标签的最大数字编号加一，从 1 开始，换主标签重新计数。例如 `v1.2.3-preview.9` 后是 `v1.2.3-preview.10`。不用改 `VERSION`。

在仓库根目录开一个 Bash 会话并保留到升级结束。每段命令都要成功才继续。先确认工作区干净、本地 `preview` 与私有远端一致、正式标签属于该提交的历史。

```bash
set -euo pipefail
test "$(git branch --show-current)" = preview
test -z "$(git status --porcelain)"
sha=$(git rev-parse HEAD)
git fetch --no-tags origin refs/heads/preview
test "$(git rev-parse FETCH_HEAD)" = "$sha"
base="v$(git show "$sha:VERSION")"
git fetch --no-tags https://github.com/yzddmr6/onepluspad-2pro-macos.git "refs/tags/$base"
git merge-base --is-ancestor 'FETCH_HEAD^{commit}' "$sha"

prefix="refs/tags/$base-preview."
next=$(git ls-remote --refs --tags origin "$prefix*" |
  awk -v p="$prefix" 'index($2,p)==1 {
    n=substr($2,length(p)+1)
    if (n ~ /^[1-9][0-9]*$/ && n+0>max) max=n+0
  } END {print max+1}')
tag="$base-preview.$next"
git tag -a "$tag" "$sha" -m "$tag ($sha)"
git push --no-follow-tags origin "refs/tags/$tag:refs/tags/$tag"
test "$(git ls-remote --exit-code origin "refs/tags/$tag^{}" | cut -f1)" = "$sha"
printf 'tag=%s\nsha=%s\n' "$tag" "$sha"
```

只向 `origin` 推送这一个带注释的标签。重名、推送失败或远端标签解析出的提交不符时停止，核对本地和远端记录。禁止强推、移动或覆盖标签。仅在继续同一次升级且已核实标签和完整提交号时沿用原标签。

## 2. 在 builder 上按标签打升级包

另开终端 `ssh builder`，进入 Bash，把上一步打印的 `tag=…` 和 `sha=…` 两行原样粘贴进去。使用已有的私有 `recipe.toml`、`inputs` 和构建缓存。目录名中的 `eb630468` 是首次构建的历史名称。构建会替换其中的 `update-android-macos`，先确认旧包已归档、没有其他构建在用这个目录。

preview 改过 Wi-Fi 驱动，正式版预构建件可能不匹配。用 `--from-source --update-only`，不加 `--development`。缺少输入时按[构建说明](docs/BUILD.md#在-linux-上取得-apple-sdk)和当前 [锁文件](pins/kernel-build.lock.toml)准备。此环境的 Xcode 26.5 提供 XNU 用的 iPhoneOS SDK，26.1 提供驱动和桌面程序用的 macOS SDK，另需 KDK 26.5.2（25F84）。

```bash
set -euo pipefail
umask 077
root="$HOME/erhai-macos"
out="$root/build-preview-eb630468"
share=/mnt/nfs/macos-1plus
(cd "$share" && findmnt -T . -no FSTYPE | grep -E '^nfs4?$')
test ! -e "$share/$tag"
git clone --depth 1 --single-branch --branch "$tag" \
  git@github.com:wsjian1024/onepluspad-2pro-macos.git "$root/src-$tag"
cd "$root/src-$tag"
test "$(git rev-parse HEAD)" = "$sha"
test -z "$(git status --porcelain)"
build=(sudo -n -u ubuntu -g docker -- env ERHAI_BUILD_JOBS=8
  python3 -u tools/build bundle --from-source --update-only
  --layout android-macos --disk-gib 512 --android-gib 64
  --recipe "$root/recipe.toml" --inputs "$root/inputs" --output "$out")
"${build[@]}" --dry-run
```

检查预检结果、系统盘大小和缓存复用情况。此布局为 404427 MiB。确认无误再构建，保持连接，等待退出码为 0 和 `Bundle: …/update-android-macos`。缓存命中不能证明平板兼容。

```bash
("${build[@]}" 2>&1 | tee "$root/$tag.build.log") &
wait "$!"
LC_ALL=C grep -aFq "onepluspad-2pro-macos $(cat VERSION) (${sha:0:12})" \
  "$out/update-android-macos/BOOT.BIN"
```

## 3. 从 builder 直接交付到私有共享盘

只从本次生成的目录重新打包。共享盘挂载异常就停止，升级包、解压目录和校验清单都留在 `macos-1plus`，不落到 Mac 本地硬盘，不对外发布。新包按标签分目录，保留旧包供回退。

```bash
cd "$share"
findmnt -T . -no FSTYPE | grep -E '^nfs4?$'
stage=$(mktemp -d "$share/.preview-XXXXXXXX")
tar -C "$out" -czf "$stage/update.tar.gz" update-android-macos
cd "$stage"
tar -xzf update.tar.gz
printf '%s %s\n' "$tag" "$sha" > REVISION
sha256sum REVISION update.tar.gz update-android-macos/* > SHA256SUMS
sha256sum -c SHA256SUMS
cd "$share"
mv -nT "$stage" "$tag"
test ! -e "$stage"
sha256sum "$tag/SHA256SUMS"
```

回到 Mac 原 Bash 会话。确认共享盘已挂载，把 `SUMS_HASH` 换成 builder 最后一行的 64 位摘要。预览前和执行前都运行 `check_bundle`，核对标签、源码、归档及实际读取的解压文件。

```bash
sums=SUMS_HASH
dir="/Volumes/macos-1plus/$tag"
bundle="$dir/update-android-macos"
check_bundle() (
  set -euo pipefail
  test "$(git rev-parse HEAD)" = "$sha"
  test "$(git rev-parse "$tag^{commit}")" = "$sha"
  test -z "$(git status --porcelain)"
  cd "$dir"
  printf '%s  SHA256SUMS\n' "$sums" | shasum -a 256 -c -
  shasum -a 256 -c SHA256SUMS
  test "$(cat REVISION)" = "$tag $sha"
  cat "$bundle/install.json"
)
check_bundle
```

确认 `format` 为 `update-1`，`layout` 为原布局。若有上次的 `install.json`，先比较 `disk_bytes`、`store_bytes`、`root_code_sha256` 和 `root_inputs_sha256`，任一不符即停。`project_sha256` 可以变化。最终以实机只读预览为准。

## 4. 只读预览，等用户确认

仅在用户明确指定并授权这台平板后操作。确认供电、USB 连接和[安装电脑环境](docs/INSTALL.md#安装用的电脑)，让平板进入 bootloader fastboot。先列出设备，逐条把 `SERIAL` 换成核实过的序列号，不依赖环境变量。三项应依次为 `no`、`a`、`yes`。目标不唯一或状态不符就停。

```bash
fastboot devices
fastboot -s SERIAL getvar is-userspace 2>&1
fastboot -s SERIAL getvar current-slot 2>&1
fastboot -s SERIAL getvar unlocked 2>&1
```

Mac 上单独保留私有日志和原启动文件备份。记下 `work` 路径，后续沿用，旧备份只增不删。这里的备份不包含个人文件。

```bash
umask 077
mkdir -p "$HOME/erhai-macos"
work=$(mktemp -d "$HOME/erhai-macos/update-$tag-XXXXXXXX")
echo "$work"
(caffeinate -i python3 -B -u tools/install update --serial SERIAL \
  --bundle "$bundle" --work "$work" 2>&1 | tee "$work/preview.log") &
wait "$!"
```

把标签、提交号、`Installed VERSION`、`Candidate VERSION`、`Project image`、兼容性检查结果和写入范围给用户看。版本号可能相同。逐项确认以下结果。

- 安装器核对通过，系统盘大小和两项根卷哈希匹配。只更新 ESP，分区表、Android 的 `userdata` 和 macOS 的 Root、Data 都不写。
- 输出包含 `boot_a: unchanged`、`Read-only update plan` 和 `Returned to fastboot without issuing storage write commands.`。
- 遇到 `install anew`、`boot_a: re-hook required`、任何报错或意外变化，停止并说明原因。`re-hook` 涉及试启动和改写 `boot_a`，超出本流程。

**等用户看过本次预览，明确同意保留数据升级，才进入下一步。**

## 5. 执行并验证实际启动版本

重新运行 `check_bundle` 和第 4 步的四条 fastboot 命令。确认设备、包和预览一致。若有变化，重新预览并征得同意。保持同一个 `--work`，只给安装器增加 `--execute`，不要断线或中断。

```bash
(caffeinate -i python3 -B -u tools/install update --serial SERIAL \
  --bundle "$bundle" --work "$work" --execute 2>&1 | tee "$work/update.log") &
wait "$!"
```

成功时退出码为 0，总结以 `boot_a, Root and Data were not written.` 结尾，随后平板重启。核对 `$work/update-backup/<时间>/` 下被替换的文件。ESP 上的 `BOOT.BIN` 更新时会留下 `BOOT.PREV.BIN`，连续启动失败可能自动回退。

等 macOS 进入桌面。只有用户确认 `pad` 指向本次设备并授权只读验证后，才运行以下命令。

```bash
ssh -o BatchMode=yes -o ConnectTimeout=5 pad '
  sw_vers
  ioreg -p IODeviceTree -n chosen -r -l | grep system-firmware-version
  cat "/Library/Application Support/onepluspad-2pro-macos/VERSION"
  df -h / /System/Volumes/Data
  launchctl print "gui/$(id -u)/org.erhai.boot-healthy" | grep -E "runs =|last exit code ="
'
```

`system-firmware-version` 与项目 `VERSION` 中的 `commit=` 都应匹配标签提交号前 12 位。检查 Data 卷已挂载、`boot-healthy` 已运行且退出码为 0。记录标签、提交号、共享目录、备份路径和实际验证范围。未启动 Android 时如实注明。发现回退或异常就保留日志并停止。手动回退须另获授权，用系统盘兼容的旧包重新[预览和确认](docs/INSTALL.md#用-update-升级)。
