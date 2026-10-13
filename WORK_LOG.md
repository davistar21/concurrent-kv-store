# Build log and evidence

This file is yours to fill. Empty checkboxes and blank results mean not yet verified.

## Daily progress

| Date (2026) | Planned milestone | Completed / evidence | Blocker or next step |
|---|---|---|---|
| Sep 25 | Setup and foundations | | |
| Sep 26 | Sequential API and contract tests | | |
| Sep 27 | Single-lock store and first workers | | |
| Sep 28 | Sharded store and concurrent suite | | |
| Sep 29 | Repeated benchmark runs and report | | |
| Sep 30 | Fresh build and oral defense | | |
| Oct 06 | Lesson 04: functional tests | User reported that all current test checks passed. | Continue to lesson 05; deliberate bug check not performed. |

## October 6, 2026 — Lesson 04 progress

- Outcome: user reported no failures in the current functional tests. This is a user-reported run, not an independently verified test run by the assistant.
- Topics covered: overwrite checks, a growth test that inserts 10,000 numbered keys before reading them all, and using a separate local store within a scoped block in `test_contract()`.
- Understanding reinforced: local object lifetime and how RAII uses destruction to release owned resources.
- Validation limits: exact test output, configuration/platform, and complete case coverage were not independently verified. The suggested deliberate overwrite bug check was not performed; no implementation change was made for it.
- Next step: lesson 05 — add mutex protection to the baseline, rerun the functional tests, then introduce the first concurrent test.

## Session template

Copy this section for each session:

- Date and time spent:
- What I predicted:
- What I implemented:
- Commit ID/message and push status:
- Visual Studio startup project, configuration/platform, build/run action, and outcome:
- What failed and why:
- What I can now explain without notes:
- What remains unclear:
- Next concrete step:

## Final evidence locations

- Visual Studio/MSVC version and configuration/platform:
- Functional and concurrent test results:
- Debugger observations and diagnostic limitations (do not claim a race detector ran):
- Benchmark raw CSV:
- Benchmark report:
- Rebuild Solution verification in Debug and Release:
- Five-minute walkthrough attempted on:

Do not paste invented results. Record a failure as a failure; understanding and fixing it is part of the project.
