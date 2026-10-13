# 07 — Test concurrency without inventing an order

Goal: exercise overlap and check properties that must hold under every allowed winner. Run every case against the baseline and `ShardedStore<1>` and `<16>` using template test functions.

## 1. Start from the three passing store types

Lesson 06 left one `store_tests.cpp` with tests for the baseline and the two shard counts. Keep `kv_tests` as startup and run once before editing. You will work in **that same file** for this entire lesson. Keep `require`, `test_contract`, and the store headers; do not create another program.

First improve `run_workers`, then extend the distinct-key test, then add shared-key tests one by one. Each new test is a template function **above main**. Each must be called from main, or from the suite function introduced below, before its passing message means anything.

## 2. Replace the worker helper with a start-gated version

Add `#include <atomic>` at the top. Keep `<thread>`, `<vector>`, `<exception>`, and `<cstddef>` from lesson 05. Replace **only the existing `run_workers` definition** with:

```cpp
template<class Work>
void run_workers(std::size_t count, Work work) {
    std::atomic<bool> start{false};
    std::vector<std::thread> workers;
    std::vector<std::exception_ptr> errors(count);
    workers.reserve(count);
    try {
        for (std::size_t id = 0; id < count; ++id) {
            workers.emplace_back([&, id] {
                while (!start.load()) std::this_thread::yield();
                try {
                    work(id);
                } catch (...) {
                    errors[id] = std::current_exception();
                }
            });
        }
    } catch (...) {
        start.store(true);
        for (auto& worker : workers) {
            if (worker.joinable()) worker.join();
        }
        throw;
    }
    start.store(true);
    for (auto& worker : workers) worker.join();
    for (const auto& error : errors) {
        if (error) std::rethrow_exception(error);
    }
}
```

The start flag holds early workers until main has created all of them. This encourages overlap; it does not promise simultaneous execution. A thread-launch failure also releases it before joining, otherwise the cleanup could wait forever on workers that cannot start.

Build and run your existing tests now. Their expectations have not changed. Do not add a second start gate inside your test lambdas; this helper supplies it.

## Build a reliable worker harness

Start with `std::atomic<bool> start{false};` from `<atomic>`. Workers spin briefly with `while (!start.load()) std::this_thread::yield();`. After creating all workers, the main thread calls `start.store(true)` and joins them. The default sequentially consistent atomic operations are sufficient here. A plain shared boolean is not safe. No memory-order optimization is needed.

Do not let exceptions escape a thread function: they terminate the process instead of reaching main's catch. Pre-size `std::vector<std::exception_ptr> errors(thread_count);`; each worker catches all exceptions and stores `std::current_exception()` only in `errors[id]`. After all joins, main rethrows non-null entries and reports failure. Include `<exception>`. Different workers may write different elements of this fixed-size vector; nobody resizes it during execution. Avoid `std::vector<bool>`, whose packed elements can share storage.

If worker creation fails midway, release the start flag and join the workers already launched before rethrowing. Never perform a throwing main-thread test assertion while joinable workers remain unmanaged.

## 3. Test A: extend `test_distinct_writes`

Launch 4 workers with 1,000 keys each. Worker t writes `t:<id>:<i>` with value `value:<i>`. Join and verify every key. This checks concurrent growth and avoids ambiguous winners. Extend it with a second phase in which each worker erases its own even-numbered keys; join and verify exactly those keys are absent.

You already wrote the insertion phase in lesson 05. Keep it. After its verification loop, call `run_workers` a second time with the same `store` captured by reference. Each worker loops through even indices and erases its own keys. After that helper returns, check every even key is absent and every odd key still contains its original value. These are two separate joined phases, not overlapping insertion/deletion.

## Test B: shared-key overwrites

Create `template<class Store> void test_shared_overwrites()` above main. It starts with `Store store;`. Prepare a `std::vector<std::string>` of four candidate values before workers start, such as strings of 64 repeated `A`, `B`, `C`, and `D` characters. Capture this immutable vector and the store by reference in the worker lambda.

Launch 4 workers, each repeatedly writing one complete worker-specific value to `shared` (for example a long string of one repeated character). Run 10,000 iterations per worker. Readers can be additional workers calling `get` repeatedly.

Without a prepopulation write, absence is legal before the first put. After joining, `shared` must be present and equal **in full** to one of the four values that writers supplied. Do not expect the highest thread ID, the last-created worker, or a particular final writer. Every observed present read must also match one complete candidate value, not a partial combination.

This exercises contention and copying; it is not a formal proof of linearizability.

Use `run_workers(6, ...)`: ids 0–3 write their candidate value; ids 4–5 read. Each executes 10,000 operations. Include `<algorithm>` and use `std::find(candidates.begin(), candidates.end(), *value) != candidates.end()` to check a present read. Check presence before dereferencing. After joining, require the final value is present and is one candidate. A thrown `require` inside a worker is caught by the helper and rethrown after joining.

## Test C: one winner among competing erases

Create `template<class Store> void test_competing_erases()` above main, with its own local store. Use the same helper; no explicit thread vector or join loop belongs in this test.

Prepopulate `victim`. Start 8 workers, each making exactly one `erase("victim")`, with no concurrent puts. Give each worker a separate slot in `std::vector<int> removed(8, 0)`. After joining, sum the results: exactly one must be 1, and the key must be absent. This has an exact expectation because no worker reinserts it.

Inside the lambda assign only `removed[id]`. After `run_workers` returns, sum using an ordinary loop and `require(total == 1, ...)`. Do not resize the vector while workers run.

## Test D: shared-key mixed traffic

Create `template<class Store> void test_mixed_access()` above main, again with a fresh store. Build the key and legal-value vectors before launching four workers.

Predefine eight keys and a finite set of legal values. Workers repeatedly choose among `put`, `get`, `erase`, and `contains` using a deterministic per-worker schedule. Allow absence because erases occur. Each present get must equal a legal inserted value. Do not assert that a preceding `contains` predicts the next `get`.

After joining, perform a controlled final write from main and verify its value. Then erase and verify absence. This checks post-stress usability without guessing the stress phase's final state. Combine this with tests A–C; permissive mixed checks alone could miss a broken operation.

For a concrete schedule, let each worker run 10,000 iterations, select key index `(i + id) % keys.size()`, and select operation `(i + id) % 4`: 0 put, 1 get, 2 erase, 3 contains. Choose put values from your prepared legal pool. Only get results need a legal-value check; do not demand a specific contains/erase outcome while writes compete.

## 4. Connect each test to the runner

After implementing each new test, add its three calls to main's try block and run before implementing the next one. Once A–D are complete, simplify the call list by adding this function **after all test definitions and before main**:

```cpp
template<class Store>
void run_suite() {
    test_contract<Store>();
    test_distinct_writes<Store>();
    test_shared_overwrites<Store>();
    test_competing_erases<Store>();
    test_mixed_access<Store>();
}
```

Replace the old individual test calls inside main's try block with:

```cpp
run_suite<kv::SingleLockStore>();
run_suite<kv::ShardedStore<1>>();
run_suite<kv::ShardedStore<16>>();
```

Keep the catch and return codes. Change the final message to `All store suites passed`. Run once first; only then add repetitions below. If a test function is “not declared,” check that its definition appears above `run_suite` and that the names match.

## Run repeatedly, but interpret correctly

In `kv_tests`, wrap calls to your complete suite in a 20-iteration loop inside main's existing try/catch. Each test must construct a fresh store and join all its workers before returning. Print the repetition number before starting each suite so a hang is identifiable; stop on the first failure and return 1. Print a final success message only after all repetitions finish.

The loop contains the three `run_suite` calls above, not a second main. Use `std::endl` for the progress message if you want it flushed before work begins. Leave the success message and `return 0` **after** the loop, so the program cannot exit after its first repetition.

Run **Debug | x64** first, then **Release | x64**, using **Ctrl+F5**. Debugger stepping changes scheduling, so also exercise the tests without it. Stress tests sample schedules; sleep calls do not establish a correct ordering.

## Investigate a hang in Visual Studio

This console harness has no automatic timeout. If progress stops unexpectedly, run with **F5** and use **Debug > Break All** while it is stuck. Open **Threads**, **Call Stack**, and **Parallel Stacks** from **Debug > Windows**. [Microsoft's multithreaded debugging reference](https://learn.microsoft.com/en-us/visualstudio/debugger/debug-multithreaded-applications-in-visual-studio)

1. Locate the main thread: is it waiting in `join`, waiting for workers to become ready, or still launching them?
2. Inspect worker stacks: identify the store method or start-gate loop where each is blocked.
3. If a worker is acquiring a mutex, inspect its caller for a nested operation that tries to lock the same mutex again.
4. If workers wait at the start gate, inspect `start`, the ready count, and the launch-exception cleanup path.
5. Stop debugging, fix the cause, and rerun the full suite without breakpoints.

Prefer a conditional breakpoint for one worker or a failing condition instead of stopping on every operation. Avoid freezing a thread that might own a mutex while expecting its peers to progress. Do not inspect a running map by adding an unsynchronized debug-only read to your code.

The debugger helps inspect execution; it is not a data-race detector. These lessons do not require a separate sanitizer environment. Record that the evidence consists of lock-design review and functional/concurrent testing, plus any debugger observations. Passing runs do not prove every possible schedule safe.

Checkpoint: all functional and concurrent tests pass, and you can explain which expectations are exact, which allow multiple legal outcomes, and what remains unproven.

Next: [08 — Benchmarking](08-benchmarking.md). You will keep this test executable intact and create a separate measurement executable. A passing test answers “did the checked behavior hold?”; the benchmark will answer “how many operations completed per second under these conditions?”
