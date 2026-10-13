# 01a — Commit and publish from Visual Studio

Use this alongside every lesson. Visual Studio has built-in Git controls, and you can also run Git commands in **View > Terminal** if Git for Windows is available. Building does not automatically commit or push: save a deliberate checkpoint after a coherent change. This is your development workflow; an automated build/test pipeline is a separate feature.

## Use the repository you already have

This project is inside the existing `backend-advanced` Git repository. When checked for these instructions, that repository had no configured remote and contained unrelated pending changes. Do not initialize another repository inside this project folder. In Visual Studio, confirm that the active repository is `backend-advanced` and review the selected branch before committing.

Publishing this repository publishes its committed history, not just the current solution folder. If you eventually want a standalone portfolio repository, treat that as a separate decision; for now keep the existing layout and stage only this project's work.

## The everyday loop

1. Implement one coherent change, save, build, and run the relevant demo or tests.
2. Open **View > Git Changes**. Double-click changed files to review the differences.
3. Stage only the files for that change using their **+ / Stage** control. Leave unrelated files unstaged.
4. Enter a descriptive conventional commit message and select **Commit Staged**. This records a local checkpoint.
5. After configuring a remote, use **Push** to upload your commits. Confirm success in Git's output/history and on the remote website.

Prefer separate Commit and Push actions while learning so you can inspect exactly what you are publishing. Git can commit an incomplete implementation, but the message should describe its actual state. Your initial scaffold can be committed while its tests intentionally report “not implemented.” [Microsoft: make a commit](https://learn.microsoft.com/en-us/visualstudio/version-control/git-make-commit) and [push commits](https://learn.microsoft.com/en-us/visualstudio/version-control/git-push-remote)

## Connect this existing repository to GitHub once

Create an **empty** GitHub repository under your account, choosing its visibility deliberately. Do not initialize that remote with another README, license, or ignore file. Copy its HTTPS clone URL.

In Visual Studio, open **Git > Settings**, find the active repository's **Git Repository Settings > Remotes**, and add `origin` with that URL. Authenticate when prompted, then push your current branch. If offered a Publish Branch / upstream prompt, use it to create the corresponding remote branch. Verify the repository and branch in GitHub afterward. Menu labels may vary slightly with the installed update. [Microsoft: Git settings](https://learn.microsoft.com/en-us/visualstudio/version-control/git-settings)

For a future project located outside any existing repository, **Git > Create Git Repository** can create and publish a GitHub repository directly. That initialization path is unnecessary for this project. [Microsoft: create a repository](https://learn.microsoft.com/en-us/visualstudio/version-control/git-create-repository)

## Optional: actual Git commands inside Visual Studio

The UI workflow above is sufficient. If you prefer commands, open **View > Terminal** and switch to the repository root:

```powershell
Set-Location C:\path\to\backend-advanced
git status
git branch --show-current
git remote -v
```

If `git` is not recognized, use the built-in Git UI or install Git for Windows for terminal access. [Microsoft: Git in Visual Studio](https://learn.microsoft.com/en-us/visualstudio/version-control/git-with-visual-studio)

Example for a completed baseline change, from that root:

```powershell
git add -- cpp/projects/concurrent-key-value-store/include/kv/single_lock_store.hpp
git diff --cached
git commit -m "feat(kv): protect baseline operations with a mutex"
```

`git diff --cached` shows everything currently staged, including anything staged previously. Unstage unrelated items in Git Changes before committing. Avoid `git add .` here because this repository contains other projects' pending work.

If you did not already add the remote through the UI, run the following once, replacing the example URL with your own. Do not add a second `origin` if one exists:

```powershell
git remote add origin https://github.com/YOUR_ACCOUNT/YOUR_REPOSITORY.git
git push -u origin HEAD
```

After the initial upstream is established, `git push` uploads subsequent commits. Fetch retrieves remote information; pull integrates remote commits; push uploads local commits. If a push is rejected because the remote moved ahead, fetch, review, and pull/resolve the changes, then rebuild and test before pushing again. Do not force-push to bypass the conflict. [Microsoft: fetch, pull, push, and sync](https://learn.microsoft.com/en-us/visualstudio/version-control/git-fetch-pull-sync)

## Milestone commits

Follow this repository's atomic-commit rule: each commit should represent one understandable change. Examples, used only when the corresponding work exists:

| Milestone | Example message |
|---|---|
| Native solution and starter files | `build(kv): add Visual Studio console projects` |
| Tutorial documentation | `docs(kv): add implementation learning path` |
| Sequential operations | `feat(kv): implement sequential store contract` |
| Contract tests | `test(kv): cover overwrites and missing keys` |
| Baseline locking | `feat(kv): protect baseline operations with a mutex` |
| Sharded implementation | `feat(kv): add independently locked shards` |
| Concurrent tests | `test(kv): exercise shared-key concurrency` |
| Benchmark harness | `perf(kv): compare read-heavy and mixed workloads` |
| Real results and conclusions | `docs(kv): record benchmark measurements` |

Commit the solution file, `.vcxproj` and `.vcxproj.filters` files, source, headers, shared project settings if any, documentation, and intended results. The project ignore file excludes `.vs`, build outputs, and user-specific project settings. Check staged contents before publishing; credentials and generated binaries do not belong in these commits.

Checkpoint: you can distinguish saving, building, staging, committing, and pushing; the remote contains the intended commits; unrelated repository work remains outside your commits. Record the commit ID beside the day's evidence in the work log.
