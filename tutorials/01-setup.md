# 01 — Wire the project into Visual Studio 2026

## Your current position: setup complete for lesson 02

You created `ConcurrentKV/ConcurrentKV.slnx`, added the `kv_demo` project, replaced its generated source with the existing `src/demo.cpp`, and successfully printed both `ready` and `missing`. **Start lesson 02 now.** You do not need the test or benchmark projects yet.

A project tells Visual Studio which files to compile into one program. A solution groups projects so you can manage them together. `.slnx` is the solution file; opening it restores your projects. F5 runs the selected startup project, not whichever source file happens to be open.

When reopening this work, open `ConcurrentKV/ConcurrentKV.slnx` rather than just the outer folder. Keep using `kv_demo` and Ctrl+F5 for the foundations exercises.

## Later: add a program when its lesson needs it

Your solution is inside the `ConcurrentKV` subfolder. Leave it there. Eventually it will contain three projects, each building a separate program:

| Project | Add this existing source file | Purpose |
|---|---|---|
| `kv_demo` | `src/demo.cpp` | Playground and store demonstration |
| `kv_tests` | `tests/store_tests.cpp` | Your executable test harness |
| `kv_bench` | `bench/store_bench.cpp` | Workload measurements |

At lesson 04, right-click the **solution** in Solution Explorer → **Add > New Project** → C++ **Console App**, named `kv_tests`. Place it under the existing `ConcurrentKV` folder. At lesson 08, repeat for `kv_bench`. This adds projects to the same solution; do not create another solution. Right-click the project you want to run → **Set as Startup Project**.

Remove the template-generated main file from each project before adding its assigned file through **Add > Existing Item**. Keep the existing files in their current repository locations; do not make duplicate copies. Each executable must contain exactly one `main`. Never add all three `.cpp` files to one project.

The headers under `include/kv/` are your implementation placeholders. Add them to each project's Header Files filter if you want them visible there; each project uses the same physical headers. Filters organize Solution Explorer, not disk paths. No separate library project or project-reference chain is needed because you will define store methods inside their classes in headers.

## Before lesson 03: let the demo find your headers

No settings change is needed for the foundations exercise that already runs. Before including `kv/single_lock_store.hpp` in lesson 03, apply the settings below to `kv_demo`. Apply them to the other projects when you create those later.

For **each** project, open Properties, select **All Configurations** and **x64**, then set:

- **C/C++ > Language > C++ Language Standard:** ISO C++17.
- **C/C++ > General > Additional Include Directories:** add `$(SolutionDir)..\include`, preserving inherited entries. Your solution is one folder below the project root; `..` goes back up to find `include`.
- **C/C++ > Precompiled Headers:** Not Using Precompiled Headers. The supplied files do not use `pch.h`; remove generated `pch.cpp` from the project if present.
- **C/C++ > General > Warning Level:** Level 4.
- **Debugging > Working Directory:** `$(SolutionDir)..\`, so the benchmark's relative `results/` path points to the outer project folder. You only need this setting when reaching lesson 08.

Use **Debug | x64** during implementation. Keep the normal Debug and Release optimization defaults; measure with **Release | x64**. Verify these settings apply to both configurations. [Microsoft's project-properties reference](https://learn.microsoft.com/en-us/cpp/build/working-with-project-properties)

## Work through the lessons

Set `kv_demo` as the startup project and run the existing smoke test; it prints `ready`. From lesson 04 onward, switch the startup project to `kv_tests` when checking correctness. In lesson 08, run `kv_bench` for measurements. These are ordinary console projects; the hand-written test harness does not automatically appear in Test Explorer.

The test and benchmark placeholders intentionally return 1. That currently means “not implemented,” not a Visual Studio setup failure. They should return 0 only after their real work completes successfully.

## Debug only what needs debugging

- Use **F5** for breakpoints and **Ctrl+F5** to run without the debugger. Use **Build > Rebuild Solution** for final verification in each configuration.
- For a failed test, break in `require` when its condition is false; inspect Locals, Watch, and Call Stack. Exception Settings can also break on thrown C++ exceptions before your harness catches them.
- For a hang, use **Debug > Break All**, then inspect **Debug > Windows > Threads** and **Parallel Stacks**. Lesson 07 explains what to look for.
- If a build fails, read the first relevant error in **Output > Build**. Do not run a previous successful executable and mistake it for your current code.

| Symptom | Check first |
|---|---|
| Cannot open `kv/single_lock_store.hpp` | Solution location and include-directory setting on the failing project/configuration. |
| Missing `pch.h` / unexpected end looking for precompiled header | Disable precompiled headers and remove any file-specific override. |
| `main` already defined | A generated main or another executable's source was added to this project. |
| Unresolved external symbol for a store method | A declaration exists without a definition; define the method inside the header's class. |
| Your changes do not appear | Correct startup project, configuration, successful build, and original source file rather than a copied file. |

Checkpoint for now: the demo runs and changing its value changes its output. You have already passed this. Start lesson 02; return to the header settings before lesson 03, then add the other projects only when their lessons need them.

Before your first milestone commit, read [01a — Git workflow](01a-git-workflow.md). It explains how to commit and publish from Visual Studio without creating a nested repository.
