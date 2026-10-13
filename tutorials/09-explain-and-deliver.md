# 09 — Finish and defend the work

Use September 30 to make the project reproducible and explainable. Do not expand the API today.

## 1. Start from the files lesson 08 produced

You should now have one solution at `ConcurrentKV/ConcurrentKV.slnx` containing three programs: `kv_demo` demonstrates operations, `kv_tests` checks behavior, and `kv_bench` measures workloads. The two store headers are shared code. `results/raw.csv` and `results/report.md` contain the measurements and your interpretation.

Open that solution. If a prior lesson's checkpoint is incomplete, finish it first; a checklist here cannot substitute for missing code or measurements. You will mainly edit the outer `README.md`, `WORK_LOG.md`, and `results/report.md`. Do not create another project, class, or main.

## 2. Verify the deliverable in a fixed order

1. Choose **Debug | x64**, then **Build > Rebuild Solution**. If any build fails, fix the first relevant error in Output > Build before running an old executable.
2. Right-click `kv_tests` → **Set as Startup Project**, then Ctrl+F5. Require all 20 repetitions to finish and the final success message. Record the date, configuration, and result in the work log.
3. Select **Release | x64**, rebuild, and run the same test project again. Record that result separately.
4. Set `kv_demo` as startup and run its current demonstration. Explain which operations produced its output; your extra lesson 03 experiments may mean it prints more than the original nine lines.
5. Preserve any earlier CSV you intend to keep by renaming it. Set `kv_bench` as startup and run Release without the debugger. Require its completion message and a newly saved complete CSV. If measured results changed, update the report using that run rather than mixing unmatched rows from different experiments.

When switching startup projects, you are choosing which program Ctrl+F5 runs. This does not move source files or merge their main functions.

## 3. Write instructions another person could follow

At the top of the outer project `README.md`, add a short **Implementation status** section describing what is actually complete. Keep the tutorial links below it. Add **Run the project** with these concrete details:

- Open `ConcurrentKV/ConcurrentKV.slnx` in Visual Studio with native C++ support.
- Select x64 and rebuild. State the language standard/toolset you actually used.
- Select `kv_demo`, `kv_tests`, or `kv_bench` as startup depending on the desired task.
- Identify the test success message and benchmark output path; specify Release without the debugger for benchmarks.
- Link `results/report.md` and explain that no persistence, transactions, or network server is provided.

In `WORK_LOG.md`, record the final verification outcomes and remaining limitations. Check that the report's reproduction settings match the source and that claimed results can be traced to its CSV rows. Mark only the checklist items you have actually verified.

## Final acceptance checklist

- [ ] Both implementations expose the same documented four-operation contract.
- [ ] All maps are private, every concurrent access is guarded, and get returns an owned optional string.
- [ ] The baseline remains available alongside fixed-count independently locked shards.
- [ ] Functional tests cover absence, overwrites, deletion, empty inputs, growth, and result ownership.
- [ ] Concurrent tests cover distinct keys, shared overwrites, competing erases, and mixed access.
- [ ] Every worker is joined; worker exceptions become visible test/benchmark failures.
- [ ] Debug and Release tests pass after rebuilding the native solution in each configuration.
- [ ] Debugger observations and diagnostic limitations are recorded accurately; no unperformed race-detector check is claimed.
- [ ] Benchmark evidence includes both workloads, both designs, multiple thread counts, repetitions, and raw data.
- [ ] The report records environment, method, measurements, and limitations.
- [ ] You can reproduce a demo and explain the code without reading a prepared script.

Use **Build > Rebuild Solution** in **Debug | x64**, then run `kv_tests`. Repeat in **Release | x64**. Set `kv_demo` as startup and verify the demo, then run `kv_bench` in Release without the debugger. Confirm that a new results file is produced and that its run completes successfully. Update the project README with implementation status, the solution filename, project roles, and selected configurations. Keep these tutorials as the learning trail.

## Five-minute walkthrough

Practice this after the verification pass. Keep the two headers, test source, and results report open in editor tabs. Explain aloud once with notes, then once without reading prose. If you cannot explain a line, revisit its lesson and make a short note in your own words.

1. **Problem (30 seconds):** Several threads need reads/writes to shared in-memory string data. State the four operations and missing-value behavior.
2. **Baseline (60 seconds):** Show one map, one mutex, and one get operation. Explain guard lifetime and where the value is copied.
3. **Sharding (60 seconds):** Draw the routing formula and separate maps/locks. Explain which calls still contend.
4. **Correctness (60 seconds):** Run tests, explain competing-erase expectations, and distinguish per-method atomicity from transactions.
5. **Evidence and limits (90 seconds):** Show your actual comparison, one unexpected result, and limits such as hot keys, value-copy cost, and no persistence.

## Questions you should answer aloud

Try each first. The checks below describe what a sound answer should cover; do not memorize them as scripts.

| Question | Your answer should cover |
|---|---|
| Why `unordered_map`? | Average lookup cost, string hashing/copying cost, collisions, worst-case behavior. |
| Why lock reads? | Readers may overlap structural writes; const does not synchronize. |
| Why RAII? | Scope-bound unlock, early returns, exceptions, fewer forgotten unlocks. |
| Why return by value? | Caller ownership; no unprotected reference to erasable/mutable internals. |
| Why not `operator[]` for get? | It inserts missing entries. |
| What makes sharding safe? | Stable routing within the object, one mutex per independently owned map, same-key serialization. |
| Why not several locks around one map? | Different-key structural mutations still share container state. |
| Is a get-then-put increment safe? | Individually safe calls are not one atomic read-modify-write operation. |
| What is the linearization point? | A conceptual instant during the locked lookup or mutation; result copying stays protected. |
| Does a passing stress test prove safety? | No; sampled schedules plus design reasoning and optional diagnostics provide evidence. |
| What if all requests target one key? | They contend on one shard; sharding cannot parallelize that key's exclusive operations. |
| Why 16 shards? | A starting design choice, not an optimum; measurements and workload determine usefulness. |
| Can reads overlap within one shard? | Not with the chosen exclusive mutex. A shared mutex is an optional measured alternative. |
| Can you resize the shard count live? | Not in this design; moving keys requires coordination and changes routing. |
| What happens after a restart? | Data is gone; this is in-memory only. |
| What does the benchmark exclude? | Setup, thread creation, network, disk, and operations absent from the measured mix. |

## Demonstrate reasoning with a trace

Draw two workers both reading `counter=0` and writing `1`. Mark four legal lock acquisitions. Explain why the final result can be 1 despite method-level safety. Then sketch an optional `increment` method that would need to perform read and write under one key's lock. Do not implement it unless the required project is complete.

Draw one worker returning a borrowed reference and another erasing its element. Explain why unlocking before the caller uses the reference is unsafe. Contrast that with this project's owned copy.

## Map résumé claims to evidence

| Claim | Evidence you must be able to show |
|---|---|
| Hash-based multi-threaded store | Both headers, runnable demo, concurrent test cases. |
| Mutexes and RAII; no mutable internal references | Guarded method bodies, get's return type, ownership tests. |
| Independently locked partitions and baseline | Shard layout/routing and the retained single-lock class. |
| Tests and workload comparisons | Named cases, test output, raw CSV, report with real measurements. |

Until those exist, use “Building an in-memory concurrent key-value store in C++” and describe completed work only. Once complete, you may describe the implemented behavior. A numerical speedup claim must name the workload and thread count and match your report. “Compared throughput across thread counts” remains accurate even when sharding did not win.

## If you have extra time after completion

Choose only one: measure shard counts 1/4/16/64, evaluate a shared mutex for reads, or benchmark longer values. Make a prediction first and retain the original comparison. These are follow-up experiments, not requirements for the deadline.

If you ask for commits later, group build setup, store implementation, tests, benchmarks, and tutorial/documentation changes logically, following this repository's atomic-commit rules.

## Finish line

You are done when the checklist is satisfied, another person can follow the README to run the programs, and you can explain the walkthrough using your actual code and evidence. Use [the Git workflow](01a-git-workflow.md) to review and publish logical milestone commits when ready. There is no next implementation lesson: additional features are optional follow-up work.
