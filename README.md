# Concurrent key-value store: build it, test it, explain it

Your deadline is **September 30, 2026**. Start here on September 25. This is a guided implementation project, not a completed codebase: you will write the store, tests, and benchmark yourself. The lessons provide the contract, small examples, algorithms, Visual Studio build/run steps, expected observations, and debugging help. No external course is required.

Build a C++17 library that stores string keys and string values in memory. First protect one hash map with one mutex. Then partition keys across multiple independently locked maps and compare both implementations using the same tests and workloads.

## Read and build in order

**Current checkpoint:** your `kv_demo` project runs the existing `src/demo.cpp`, and you have verified `ready` and `missing`. Continue with [02 — Foundations](tutorials/02-foundations.md). Lesson 01 is now a reference for settings and projects you will add later; do not repeat setup.

| Date | Lesson | Deliverable and stopping condition |
|---|---|---|
| Sep 25 | [01 — Setup](tutorials/01-setup.md), [02 — Foundations](tutorials/02-foundations.md) | A compiled smoke test; explain ownership, optional values, and hash lookup. |
| Sep 26 | [03 — Contract and sequential store](tutorials/03-contract-and-sequential-store.md), [04 — Functional tests](tutorials/04-functional-tests.md) | All four operations pass edge-case tests. |
| Sep 27 | [05 — Threads and the single-lock baseline](tutorials/05-threads-and-single-lock.md) | Baseline locks every map access; threads join; returned values own their data. |
| Sep 28 | [06 — Sharding](tutorials/06-sharding.md), [07 — Concurrent tests](tutorials/07-concurrent-tests.md) | Both implementations pass deterministic and shared-key tests. |
| Sep 29 | [08 — Benchmarking](tutorials/08-benchmarking.md) | Raw repeated measurements for both stores, workloads, and thread counts. |
| Sep 30 | [09 — Explain and deliver](tutorials/09-explain-and-deliver.md) | Clean build, evidence, honest conclusions, and a five-minute walkthrough. |

Budget roughly 3–5 focused hours a day, with extra time if C++ is still unfamiliar. Use September 30 for verification and explanation rather than new features. If behind, reduce benchmark combinations and skip optional extensions; retain both implementations, correctness tests, and both workload types.

For each lesson: predict the outcome, implement, run, explain in your own words, then record evidence in [the work log](WORK_LOG.md). Attempt the exercises before opening any hints. Passing a checkpoint means you can explain the result as well as run it.

Use [01a — Git in Visual Studio](tutorials/01a-git-workflow.md) throughout the project to review, stage, commit, and push each milestone. It covers both the built-in UI and optional Git commands in Visual Studio's terminal, using this existing repository.

## Visual Studio 2026 workflow

Open `ConcurrentKV/ConcurrentKV.slnx` in Visual Studio. Your existing `kv_demo` project is enough for lessons 02–03. Add `kv_tests` at lesson 04 and `kv_bench` at lesson 08 using the steps in lesson 01. Build, debug, and run through the IDE throughout these tutorials.

The existing `.cpp` and `.hpp` files are standard C++ and remain useful. Add them as existing items to the appropriate projects; do not copy them or combine their three entry points into one executable. The demo contains a smoke test; the headers remain unimplemented. Tests and benchmarks deliberately return failure until you implement them. The former CMake configuration has been removed.

```text
concurrent-key-value-store/
  README.md
  ConcurrentKV/
    ConcurrentKV.slnx           # open this solution in Visual Studio
    kv_demo/                   # already created
    kv_tests/                  # add at lesson 04
    kv_bench/                  # add at lesson 08
  include/kv/single_lock_store.hpp
  include/kv/sharded_store.hpp
  src/demo.cpp
  tests/store_tests.cpp
  bench/store_bench.cpp
  results/                      # measured CSV and report
  tutorials/
  WORK_LOG.md
```

Use header-defined classes to keep the first build small. The baseline class starts sequential in lesson 03 and becomes thread-safe in lesson 05. Do not use that early version from concurrent threads.

## Scope and completion

Required: `put`, `get`, `erase`, `contains`; overwrite semantics; owned return values; exclusive mutexes and RAII guards; fixed-count sharding; a retained baseline; functional and concurrent tests; read-heavy and mixed benchmarks across thread counts.

Out of scope: networking, persistence, TTL, eviction, transactions, lock-free algorithms, dynamic resharding, and production readiness. A command-line demonstration is enough; this is a library project, not a database server.

The résumé describes the destination. Until your implementation and evidence exist, describe this as **in progress**. Never invent performance figures or claim a diagnostic check passed when it was not run. Use [the final checklist](tutorials/09-explain-and-deliver.md) to determine what you can defend.

Technical references are linked in the lessons. They are supplementary, not prerequisites. The C++ draft is a living reference; this project deliberately uses C++17 features only.
