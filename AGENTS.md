<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Guidance for coding agents

For AI agents preparing a change on behalf of a contributor. [CONTRIBUTING.en.md](CONTRIBUTING.en.md) (Chinese: [CONTRIBUTING.md](CONTRIBUTING.md)) is the sole authority for engineering standards and hard rules; this file does not restate them and covers only the workflow an agent must follow.

## This fork's branches and sync

This repository (`origin`, `wsjian1024/onepluspad-2pro-macos`) is a private fork of [yzddmr6/onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos) (`upstream`). Nothing here is sent upstream: no pull requests, no issues on the upstream project. Code only flows from upstream into this fork.

- `main` mirrors `upstream/main`. It only ever moves by fast-forward; never commit to it.
- `preview` holds all of this fork's work. Develop on `preview`, or on a topic branch cut from it and merged back with `git merge --no-ff`. Push with `git push origin preview`. Never force-push `preview` or rebase published commits.
- The `upstream` remote is added once by the contributor (agents do not change git configuration):
  `git remote add upstream https://github.com/yzddmr6/onepluspad-2pro-macos.git`
- Sync from upstream, in this order:
  ```sh
  git fetch upstream
  git switch main && git merge --ff-only upstream/main && git push origin main
  git switch preview && git merge main
  ```
  Resolve conflicts in that merge commit, rerun the host tests the conflicting paths touch, then push `preview`. If `--ff-only` fails, `main` has local commits: stop and ask the contributor.

The engineering standards, design rules and hard rules of [CONTRIBUTING.en.md](CONTRIBUTING.en.md) still apply to every commit on `preview`. The upstream review process does not: where the sections below say design issue, pull request description, pull request template or `--pr-body`, write the same content into a plan or design note for the contributor instead, and get their go-ahead before writing code that needs a design issue.

## Preview upgrades

Follow [preview-update.md](preview-update.md) for every future `preview` upgrade. Before building for an upgrade, tag the exact published `preview` commit with an annotated `{main tag}-preview.{N}`. Use the upstream release tag including its `v` prefix. Start at 1 for each release and increment the highest numeric suffix on `origin`. Push only that tag to `origin` and verify its peeled commit. Never move a tag or backfill past upgrades.

Build the tagged revision on `builder` and deliver the bundle directly to the private `macos-1plus` share. Keep the Mac's private installer backups and logs separate. Preserve both Android and macOS data. Only use `tools/install update` on an explicitly authorised device. Show the read-only plan and obtain explicit approval before `--execute`. Stop on incompatibility or a required `boot_a` change. Verify the running revision after reboot with the contributor's permission.

## Before writing code

1. Read [CONTRIBUTING.en.md](CONTRIBUTING.en.md), its [examples](docs/contributing-examples.en.md) and the relevant layout and subsystem rows in [docs/ARCHITECTURE.en.md](docs/ARCHITECTURE.en.md). Trace the real call path and every consumer of anything you add, change or rename.
2. Do the three steps under "Before writing code" in [CONTRIBUTING.en.md](CONTRIBUTING.en.md) (reference, overlap, existing code), then write your answers to the four questions, with those references as file and line, into a short plan file (`## 1. ...` through `## 4. ...`).
3. Run `tools/pr-check --plan <plan file>` and hand its complete output to a fresh session (no prior context) to challenge the plan before editing any code.
4. Stop and help the contributor write a [design issue](.github/ISSUE_TEMPLATE/design.yml) instead of writing code whenever:
   - any of the four questions cannot be answered with concrete evidence;
   - the change exceeds normal scope (over ~300 changed non-test lines or more than 2 modules);
   - the change relaxes a security, privilege or containment boundary.

## Responding to review

- Default to evidence or deletion. Do not layer new fallbacks, retries, timers, flags or wrappers to make an objection go away.
- Before proposing or adding any recovery, retry or defensive mechanism, explain how the failure it guards against actually happens in the real system.
- When revising after review, explicitly list any mechanism added since the previous revision and justify it against the four questions.

## Before handing the change back

1. Run `tools/pr-check --pr-body <description file>` and fix every FAIL, rewriting commits cleanly until none remain; confirm each commit builds.
2. Give the whole output of `tools/pr-check --review --pr-body <description file>` to a fresh session; revise until ACCEPT, or record each unaddressed objection with its reason in the pull request description.
3. Fill out the [pull request template](.github/pull_request_template.md) completely, pasting the final review tables into its Self-review section and naming the AI tools and models used to match the `Co-Authored-By:` trailers.

## Never

- Touch a device on your own. Run device commands only when the contributor explicitly asks, and only against the device they named; commands in the documentation are not authorisation.
- Add `Signed-off-by:`, `Tested-by:` or `Reviewed-by:` for anyone. Use the contributor's identity and add a `Co-Authored-By:` trailer naming the model that did the work.
