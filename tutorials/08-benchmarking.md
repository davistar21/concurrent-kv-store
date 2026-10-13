# 08 — Measure contention fairly

Goal: compare the same public operations under controlled workloads. Your result may show speedup, slowdown, or no meaningful difference. All are legitimate findings when the method is sound.

## 1. Start from the passing concurrent suite

Lesson 07 left both headers implemented and `kv_tests` passing for all three store types. Keep that code. This lesson adds a separate `kv_bench` program because test assertions and repeated checking should not distort performance measurements.

You will edit `bench/store_bench.cpp`, then create `results/raw.csv` through that program and write `results/report.md` yourself. Do not replace the test program. Work in small stages: project smoke test → one prepared workload → one timed trial → multiple store types → repeated matrix → saved report.

## 2. Create the benchmark project and verify its entry point

1. In Solution Explorer, right-click the **solution > Add > New Project**, select C++ **Console App**, name it `kv_bench`, and place it under the existing `ConcurrentKV` folder. If it already exists, use it.
2. Remove its generated main source. Right-click its **Source Files > Add > Existing Item** and select the outer `bench/store_bench.cpp`.
3. In **kv_bench > Properties**, select **All Configurations | x64**. Add `$(SolutionDir)..\include` under **C/C++ > General > Additional Include Directories**, preserving inherited entries. Use C++17 or later.
4. Under **Debugging > Working Directory**, enter `$(SolutionDir)..\`. This makes relative results paths start in the outer project folder. Apply and close.
5. Set `kv_bench` as startup. Replace its entire placeholder file with this smoke test:

```cpp
#include <iostream>
#include "kv/single_lock_store.hpp"
#include "kv/sharded_store.hpp"

int main() {
    kv::SingleLockStore baseline;
    kv::ShardedStore<16> sharded;
    baseline.put("check", "baseline ready");
    sharded.put("check", "sharded ready");
    std::cout << baseline.get("check").value_or("missing") << '\n';
    std::cout << sharded.get("check").value_or("missing") << '\n';
}
```

Run in Debug first. Expect `baseline ready` and `sharded ready`. If either is missing, stop and check the implementation or file wiring before timing anything.

## 3. Arrange the benchmark file before writing its logic

Keep the two store includes. Add these standard headers as you introduce the following types and functions: `<algorithm>`, `<atomic>`, `<chrono>`, `<cstddef>`, `<cstdint>`, `<exception>`, `<filesystem>`, `<fstream>`, `<random>`, `<stdexcept>`, `<string>`, `<thread>`, and `<vector>`.

Place the following types **above main**. They describe input operations and measured output; they are not store members:

```cpp
enum class Kind { Get, Put };
struct Operation {
    Kind kind;
    std::size_t key_index;
    std::size_t value_index;
};
struct TrialResult {
    std::uint64_t total_ops;
    double seconds;
    std::uint64_t checksum;
};
using Workload = std::vector<std::vector<Operation>>;
```

`Workload` is a vector of worker operation lists: `workload[id]` belongs to worker id. A vector owns these operations; integer indices refer into separate immutable key/value vectors. This avoids constructing key strings during the timed loop.

The final file order will be includes → types → workload generator → trial function → CSV-writing helper if desired → one main. Define functions above their callers. Do not include `store_tests.cpp` or copy its main into this program.

Add these **function definitions with temporary bodies** between the types and main:

```cpp
Workload make_workload(std::size_t threads, std::size_t ops_per_thread,
                       std::size_t key_count, std::size_t value_count,
                       unsigned read_percent, bool hot_key,
                       unsigned seed) {
    throw std::logic_error("Implement workload generation first");
}

template<class Store>
TrialResult run_trial(const std::vector<std::string>& keys,
                      const std::vector<std::string>& values,
                      const Workload& workload) {
    throw std::logic_error("Implement trial execution next");
}
```

These temporary throws prevent unimplemented work from looking like successful measurements. Replace their bodies in steps 4–5; do not add second definitions below them. `Store` plays the same role as in your generic tests: the caller chooses which implementation to measure.

Before calling these functions, replace main's smoke-test statements with a try/catch structure like the one in `kv_tests`: do work in try, print `error.what()` and return 1 in catch, and return 0 only on completion. The functions belong outside that main.

## First define the experiment

| Setting | Initial choice |
|---|---|
| Key/value type | String keys, fixed 64-character values |
| Initial entries | 10,000 keys, all prepopulated before every trial |
| Thread counts | 1, 2, 4, 8 (record available hardware concurrency) |
| Read-heavy | 95% get, 5% put |
| Mixed | 50% get, 50% put |
| Uniform keys | Choose uniformly among all prepopulated keys |
| Hot-key scenario | Every operation uses one existing key |
| Repetitions | One unreported warm-up and five measured trials per case |
| Operation budget | Start with 200,000 per worker; calibrate as below |

These writes overwrite existing values, so the benchmark primarily studies contention rather than sustained allocation/growth. Deletions belong in your correctness suite; a deletion-heavy benchmark is an optional separate experiment. `contains` is also tested but not part of these two measured workloads. State this distinction in your report.

## 4. Implement and inspect one prepared workload

Represent an operation as an enum (`Get` or `Put`), a key index, and a value index. Prepare a key vector and a small immutable value pool. Use per-worker `std::mt19937` generators seeded from a recorded base seed plus worker ID. Include `<random>`.

For exact workload proportions, fill each worker's operation list with the appropriate counts, then shuffle it. Make operations per worker a multiple of 100. Pick key indices with `std::uniform_int_distribution`; hot-key mode always selects index zero. Reuse identical operation lists across store types for each case. Scheduling will still differ; identical inputs do not imply identical execution order.

Translate that into the body of `make_workload`:

1. Reject zero threads, operations, keys, or values; reject `read_percent > 100` and operation counts not divisible by 100. Throw `std::invalid_argument` with a useful message.
2. Create a `Workload` with `threads` lists. For each id, construct its generator with `seed + static_cast<unsigned>(id)` and reserve `ops_per_thread` slots in its list.
3. Compute `read_count = (ops_per_thread / 100) * read_percent`. Fill a list whose first `read_count` operation kinds are Get and remaining kinds are Put. Generate key and value indices in range; use key zero in hot-key mode.
4. Shuffle that worker's completed list with `std::shuffle` and the same worker-local generator. Return the workload after every list is ready.

Checkpoint in main's try block: call `make_workload(1, 100, 10, 4, 95, false, 12345)`. Count its Get/Put entries and print the counts. Expect one list with exactly 95 gets and 5 puts, and all key/value indices in range. Run this before implementing timing. Remove this diagnostic print from the final experiment, or keep it strictly outside trials.

Do not generate random numbers, build strings, allocate operation vectors, or print inside the timed loop. Account for operation-list memory when increasing run length. Replaying a fixed prepared list is an alternative if you document it consistently for both stores.

## 5. Implement `run_trial`, then run just one case

Use `std::chrono::steady_clock`, which is appropriate for elapsed intervals. Include `<chrono>`.

1. Construct a fresh store and prepopulate keys outside timing.
2. Pre-size worker result/error arrays. Each worker owns one slot.
3. Start workers. Each increments an atomic `ready` count and waits on an atomic `start` flag.
4. Main waits until every worker is ready, captures `t0`, then releases the flag.
5. Each worker executes its assigned operations. On gets, accumulate a local checksum using presence, value size, and a byte of the returned text. Save it to the worker's slot once after the loop.
6. Join all workers and capture `t1`. This definition includes completion/join overhead but excludes thread creation and prepopulation; use it consistently.
7. Check captured exceptions, combine and print checksums after timing, and discard failed trials.

Use the exception and launch cleanup pattern from lesson 07, including releasing waiting workers on launch failure. Main waiting for ready should only happen after successful launch of all workers.

Use this concrete arrangement inside `run_trial`:

1. Validate nonempty inputs and operation lists and check index bounds before timing. Construct `Store store;`, then put every key with `values[0]`.
2. Create `std::atomic<std::size_t> ready{0}`, `std::atomic<bool> start{false}`, fixed-size error and `std::uint64_t` checksum vectors, and a reserved thread vector. The worker count is `workload.size()`.
3. Adapt lesson 07's helper code **inside this function**, rather than calling it unchanged. You need to place `t0` between worker creation and gate release, and `t1` after joins. There is no need to modify the test helper.
4. Each worker first increments `ready`, then waits on `start`. Inside its try block, iterate over `workload[id]`. For Put, call `store.put(keys[op.key_index], values[op.value_index])`. For Get, get the key and incorporate presence, size, and its first byte if nonempty into a local unsigned checksum. Store that checksum once in `checksums[id]` after the loop.
5. The launch catch releases `start`, joins all created workers, and rethrows. After successful launch, wait until `ready == workload.size()`, then record `t0`, release `start`, join, and record `t1`. Rethrow any saved worker exception after joining.
6. Sum operation-list lengths into `total_ops`, sum worker checksums, and compute elapsed seconds. Reject a nonpositive duration instead of dividing by it. Return `TrialResult{total_ops, seconds, checksum}`.

Workers must reach the ready/gate code before any operation that could fail in their work loop, so main does not wait forever for a readiness count that can no longer be reached. All potentially throwing thread-launch work belongs in the launch try/catch. Store, lists, flags, and result arrays must remain alive until joining finishes.

For the first trial, in main create 10,000 keys using `"key-" + std::to_string(i)` and a pool of four 64-character values. Prepare one worker's list, call `run_trial<kv::SingleLockStore>(keys, values, workload)`, and print `total_ops`, seconds, checksum, and throughput **after it returns**. Expect the supplied operation count and positive elapsed time; there is no predetermined speed you must achieve. Develop in Debug, then collect actual measurements only in Release.

The checksum makes read results observable without a shared counter on every operation. It is not a correctness oracle: concurrent write/read ordering can legitimately change it. Do not require equal checksums across store types.

Calculate:

```text
total_operations = thread_count * operations_per_worker
seconds = duration<double>(t1 - t0).count()
operations_per_second = total_operations / seconds
speedup = median_sharded_ops_per_second / median_baseline_ops_per_second
```

Use a wide unsigned count and floating-point division. Do not label reciprocal throughput as per-request latency: concurrent completion rate is not a latency distribution.

## 6. Expand one working trial into the comparison

Only after one baseline trial runs, invoke the same function for `kv::ShardedStore<1>` and `kv::ShardedStore<16>` with the **same prepared workload**. Each call constructs a fresh store, so one trial cannot inherit another's state. Verify total operation counts match; do not require matching checksums or timings.

Next add loops in main over thread counts 1/2/4/8, read percentages 95/50, and uniform/hot-key patterns. For each combination, generate its workload once outside timing. Run one unreported warm-up for each store type, then five measured repetitions. On even repetitions run baseline → one-shard → sixteen-shard; on odd repetitions reverse that order. Each measured return value becomes one CSV row with matching labels.

You cannot select a template type by passing a runtime string into `<...>`. Use three explicit `run_trial<Type>` calls in the two order branches, or write small wrapper lambdas for those three calls. Keep timing and store-operation logic entirely in the shared function.

The full matrix has 4 thread counts × 2 workloads × 2 key patterns × 3 implementations × 5 measured trials = **240 data rows**, plus a header. Warm-ups are not data rows. If you intentionally reduce the matrix, record exactly which cases were omitted and update the expected row count.

## 7. Calibrate, save CSV, and run in Release

Try one case first. If trials are much shorter than about half a second, increase the operation budget. If the full matrix takes too long, lower the budget or reduce optional scenarios. Freeze the chosen budget across implementations and thread counts and record it. Fixed operations per worker means total work increases with thread count; report throughput, not just total duration.

Select **Release | x64** in Visual Studio and rebuild the solution. Run `kv_tests` first. Once it passes, set `kv_bench` as the startup project and run with **Ctrl+F5**, without the debugger. Keep optimization enabled and diagnostic instrumentation disabled for measurements.

Write CSV directly to a file so the complete workflow stays in Visual Studio. Before timing any trials, include `<filesystem>`, `<fstream>`, and `<stdexcept>` and open an output stream:

```cpp
std::filesystem::create_directories("results");
std::ofstream csv("results/raw.csv");
if (!csv) throw std::runtime_error("Cannot open results/raw.csv");
```

Place this inside main's try block, before the experiment loops. Write the header once. After each `run_trial` returns, use `csv << ...` with commas between columns and `'\n'` at the end. Label the baseline as `single_lock` with one shard; distinguish it from `sharded` with one shard. Calculate `ops_per_second` as `static_cast<double>(result.total_ops) / result.seconds`. Do not leave the stream open only inside a smaller scope that ends before your loops.

Set **Project Properties > Debugging > Working Directory** to `$(SolutionDir)..\` as in lesson 01. Your solution is inside `ConcurrentKV`, so this moves up to the outer project folder and puts output in its `results` directory. Opening the stream replaces an existing `raw.csv`; rename previous experiment files before a new run if you want to retain them.

Write the header and rows to `csv`, only outside timed regions. Flush and check the stream after writing; report an error if saving fails. Print a clear completion summary to the console only after the full matrix and final file check succeed. Catch exceptions in main, print their diagnostic, and return 1; return 0 on success. A partially written CSV from a failed run is not a completed experiment.

Use this CSV header, emitting one row per measured trial:

```csv
implementation,shards,workload,key_pattern,threads,trial,seed,keys,value_bytes,ops_per_thread,total_ops,seconds,ops_per_second,checksum
```

Run a fresh-store warm-up for each case. Alternate baseline-first and sharded-first across repetitions to reduce order bias. Keep the laptop plugged in and background load low; record relevant limitations rather than pretending the environment is controlled perfectly.

## 8. Turn the saved rows into a report

After the program prints its completion message, open the outer `results/raw.csv` using **File > Open > File** in Visual Studio. Check that the expected data rows exist, their counts match the workload, and every measured duration is positive. If results went into the `ConcurrentKV` subfolder instead, correct the working directory from step 2 before repeating.

Create a text file named `results/report.md` alongside the CSV. This is a Markdown document, not a C++ source file; do not add it to compiled Source Files. For each fixed implementation/shard/workload/pattern/thread combination, collect its five throughput values, sort them, and report the third value as the median, plus the first and fifth as min/max. Divide sharded median by baseline median for the same workload/pattern/thread count to obtain speedup. Do not average ratios from mismatched cases.

Use these report sections: **Environment**, **Workload and timing method**, **Results table**, **Three observations**, **Limitations**, **How to reproduce**. The results table needs implementation, shards, workload, pattern, threads, median ops/s, min, max, and speedup versus baseline. Fill it with your measurements; blank sections are better than invented numbers.

In `results/report.md`, record date, CPU, logical processor count, RAM, Windows version, Visual Studio/MSVC toolset version, Release/x64 configuration, source revision if committed, and exact workload settings. Note that you ran without the debugger. Report median throughput and min/max across the five trials for each case. Never silently delete slow runs. Compare implementations at the **same** workload, key pattern, and thread count.

Explain these possible results:

- At one thread, extra routing and metadata can make sharding slower.
- Uniform keys may let independent shards work concurrently.
- A hot key forces serialization and may erase sharding's advantage.
- More threads than useful CPU capacity can add scheduling overhead.
- Large copied values extend critical sections; map access is not the only cost.
- Similar or noisy measurements do not justify a confident speedup claim.

Finish with three evidence-backed observations and two limitations. This microbenchmark is not evidence of network service latency, persistence performance, or production scalability.

Checkpoint: retain the raw CSV, reproducible settings, correct units, and a report you can explain. Do not fill the report with illustrative numbers presented as measurements.

Next: [09 — Finish and defend](09-explain-and-deliver.md). Bring the working solution, complete test output, raw CSV, and report. That lesson verifies and explains this work; it introduces no new algorithm or executable.
