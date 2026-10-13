# 05 — Make the baseline safe under concurrency

Goal: protect the complete operation, not just the write statement.

## 1. Start from the tests you just finished

Lesson 04 left `kv_tests` as the startup project, with `require`, `test_contract<Store>`, and one main containing try/catch. Confirm it still passes before editing. Keep that entire harness.

This lesson changes two existing files: add synchronization to `include/kv/single_lock_store.hpp`, then add one worker test to `tests/store_tests.cpp`. No new Visual Studio project or include-directory setting is needed. Your actual map may be named `data` rather than `data_`; keep your chosen name consistently.

Read the next explanation before changing the store. The small number example below is safe to try independently. **Do not run multiple workers against your store until step 2's locking is in place.** The sequential store from lesson 03 is not safe for concurrent access.

## Threads share memory, but not an execution order

### A. What is a thread?

Your program already has a thread: the one executing `main()`. A thread is a sequence of instructions being executed. Until now, your main thread called `put`, waited for that call to return, then called `get`.

Creating a second thread lets another sequence of instructions make progress independently of main. Main can continue while that worker does its task. On different CPU cores they may execute at the same time; on one core their execution can be interleaved. You do not choose which thread the operating system runs next.

“Worker” is just our name for a thread given a task. It is not a separate C++ keyword.

### B. First understand the function we give it

A **callable** is something you can invoke like a function. Here is an ordinary function and a normal call:

```cpp
void print_message() {
    std::cout << "Hello\n";
}

// Inside main:
print_message(); // The main thread executes this function itself.
```

A **lambda** is another way to define a callable, right where you need it:

```cpp
auto task = [] {
    std::cout << "Hello\n";
};

task(); // Still runs on the main thread. A lambda does not create a thread.
```

`[]` introduces the lambda. Its braces contain its instructions. Assigning it to `task` gives you an object you can call later. We will explain what can go inside the square brackets shortly.

### C. Give one task to one thread, then wait

This is an optional standalone experiment. To try it, temporarily use the following as the **whole contents of `src/demo.cpp`**, after preserving any demo code you want to keep in notes. Set **kv_demo** as startup. Do not replace `store_tests.cpp` or add another main to the same project.

```cpp
#include <iostream>
#include <thread>

int main() {
    int answer = 0;

    auto task = [&answer] {
        answer = 42;
    };

    std::thread worker(task);
    worker.join();

    std::cout << answer << '\n';
}
```

Run with Ctrl+F5. Expect `42`.

Read it in order:

1. Main creates `answer`.
2. Main defines `task`. This does **not** execute its body yet. `[&answer]` lets it access the original `answer` by reference.
3. Constructing `worker` starts a new thread that executes `task`. We pass `task`, not `task()`: the worker needs the task itself, not a call performed by main beforehand.
4. `worker.join()` makes main wait until that worker finishes. If it has already finished, there is nothing left to wait for.
5. Only after joining does main read and print `answer`. The worker is finished writing, and joining makes that completed write visible to main.

**`join()` waits for a thread; it does not start it.** Moving the print before `join()` would allow main to read while the worker writes, which would make this example unsafe. Keep it after the join.

The variable `worker` is a C++ object managing the thread. The execution itself is not a function you must repeatedly call to keep it moving.

After this experiment, switch the startup project back to **kv_tests**. Leave the test harness unchanged. You may restore your store demo whenever you want; the remainder of this lesson edits the store header and test source.

### D. What does `[&store, id]` mean?

A lambda needs permission to use local variables from its surrounding scope. Its square brackets are the **capture list**, which specifies how those variables are made available:

```cpp
[&store, id] {
    store.put("worker-" + std::to_string(id), "finished");
}
```

- `&store`: refer to the existing store. All workers must operate on that same object for this test. Capturing by reference does **not** make access thread-safe; the store's mutex will provide that protection.
- `id`: save a copy of the current id inside this particular lambda. A lambda created when id is 0 keeps 0 even after the loop moves to 1.

Compare with the reference/copy exercise from lesson 02: one capture borrows an existing object; the other preserves its own value. Capturing the changing loop id by reference would let workers access the same changing variable, risking a data race and later a dangling reference when that variable goes out of scope.

The store must stay alive until every worker using its reference finishes. Construct it before launching workers, and join workers before leaving the store's scope.

### E. Expand to four workers

The following is a **reading example**, not the next code to paste. It assumes a store that is already protected by a mutex and omits error cleanup to show the normal path. Step 3 supplies the complete worker helper you will actually use.

```cpp
std::vector<std::thread> workers;
for (int id = 0; id < 4; ++id) {
    workers.emplace_back([&store, id] {
        store.put("worker-" + std::to_string(id), "finished");
    });
}
for (auto& worker : workers) worker.join();
```

Here is what every part does:

1. `std::vector<std::thread> workers;` creates an empty collection of thread objects. No workers exist yet.
2. The **main thread** runs the for loop with id 0, 1, 2, and 3.
3. `workers.emplace_back(...)` constructs a new thread object directly in that vector, passing the lambda as its task. Constructing the thread starts it; main then continues the loop.
4. Each worker calls `put` with its own key: `worker-0`, `worker-1`, `worker-2`, or `worker-3`. Every value is the string `finished`.
5. After launching all four, main reaches the second loop. `auto& worker` refers to each existing thread object, and `worker.join()` waits for it. Thread objects are not copied here.

By the end of the joins, every worker has completed. The keys should all be present. However, worker 3 may have performed its write before worker 0. Their numeric IDs describe the tasks, not the completion order.

Joining worker 0 first does not prevent workers 1–3 from running while main waits. That is why two loops matter:

```text
Two loops:        start 0 → start 1 → start 2 → start 3 → wait for each
Immediate joins:  start 0 → wait for 0 → start 1 → wait for 1 → ...
```

The second arrangement waits for one worker before even creating the next, so the worker tasks cannot overlap. The first allows overlap, although scheduling may still cause some tasks to finish before later threads start.

### F. Why thread cleanup needs more care than ordinary scope cleanup

You learned that local objects are destroyed at scope exit. That still applies, but **a `std::thread` destructor does not automatically join its thread**. Destroying a joinable thread object calls `std::terminate`, ending the program.

“Joinable” means the object still represents a thread that has not been joined or detached. It does not mean “currently executing”: even a finished worker remains joinable until joined. For this project, always join; do not detach workers from the objects and data they use.

There are two error cases, handled in step 3:

- Creating a later worker can fail after earlier workers have started. Before propagating that error, join the workers that already exist.
- A worker's task can throw. Main's try/catch does not catch exceptions escaping another thread. Catch inside that worker, save the error, join all workers, then report the saved error on main.

You do not need to write that cleanup yet. First understand the normal path above, then add locking in step 2. Step 3 provides the reusable helper and explains its cleanup. The start-gate mechanism belongs to lesson 07 and is not needed at this point.

**Checkpoint before continuing:** explain what starts the worker, what the lambda contains, why store is captured by reference and id by value, and what joining waits for. If these are clear, continue to the data-race explanation and then step 2. Do not paste the four-worker reading example into the unprotected store.

## Data races versus logical races

Unsynchronized conflicting accesses to the same memory, with at least one write, can constitute a data race and cause undefined behavior. It may appear to work; it may corrupt memory. Do not treat a few successful runs as evidence of safety. [C++ memory-model reference](https://eel.is/c++draft/intro.races)

A hash map being read while another thread inserts or erases is not generally safe. Different keys in the same map do not authorize simultaneous structural changes. A `const` lookup does not protect against somebody else's write.

A logical race can remain even with correctly synchronized individual methods. Two threads can both read `counter=0`, then both put `counter=1`. There was no unsynchronized memory access, but one intended increment was lost. Our API does not promise atomic read-modify-write.

## 2. Add one mutex to your existing class

Add `<mutex>` and a private `mutable std::mutex mutex_;`. At the start of **each** public operation, create:

```cpp
std::lock_guard<std::mutex> lock(mutex_);
```

Precisely: put `#include <mutex>` with the header's other includes, put the mutex member next to the private map, and insert the guard as the first statement inside each existing `put`, `get`, `contains`, and `erase` body. Keep the map and your operation logic; do not paste a second class. Do not put the guard in main or make it a class member.

Save and run the existing contract tests now. Expect the same success output. Locking should preserve all sequential behavior. Only continue once these pass.

Leave your map algorithm inside that scope. The guard unlocks when the method exits, including during exception unwinding. `mutable` lets const read methods lock the mutex; it does not permit callers to mutate stored data. A mutex excludes competing owners and establishes synchronization between a release and later successful acquisition. [Mutex reference](https://eel.is/c++draft/thread.mutex)

Draw this timeline for `get`:

```text
lock → find → inspect iterator → copy result → unlock → caller uses its copy
```

In a return expression, the returned object is initialized before local guards are destroyed. Therefore `return it->second;` inside the locked scope copies while protected. Do not unlock after `find` and then copy: an erase could invalidate the element between those actions.

The mutex automatically prevents the store's default copy/move operations. For this lesson, rely on that and keep constructing stores locally and passing them by reference. No constructor edits are required. If you later explicitly delete copy constructors for documentation, also declare `SingleLockStore() = default;` so ordinary default construction remains available.

## Audit before running workers

For every map access, point to the guard that protects it. There must be no public raw map, iterator, pointer, or reference escape. Do not call `contains` from inside locked `get`: trying to acquire the same ordinary mutex again in the same thread can deadlock. Implement each operation directly.

## 3. Add a reusable way to launch and join workers

In `tests/store_tests.cpp`, add `<thread>`, `<vector>`, `<exception>`, and `<cstddef>` to the includes. Keep all lesson 04 code. Insert this helper **after `require` and before your test functions**, outside any function:

```cpp
template<class Work>
void run_workers(std::size_t count, Work work) {
    std::vector<std::thread> workers;
    std::vector<std::exception_ptr> errors(count);
    workers.reserve(count);
    try {
        for (std::size_t id = 0; id < count; ++id) {
            workers.emplace_back([&, id] {
                try {
                    work(id);
                } catch (...) {
                    errors[id] = std::current_exception();
                }
            });
        }
    } catch (...) {
        for (auto& worker : workers) {
            if (worker.joinable()) worker.join();
        }
        throw;
    }
    for (auto& worker : workers) worker.join();
    for (const auto& error : errors) {
        if (error) std::rethrow_exception(error);
    }
}
```

This is supporting machinery, not a store implementation. `Work` stands for a callable such as a lambda. `work(id)` executes the task you supplied for worker id. `[&, id]` borrows surrounding objects but gives each worker its own id. Each worker writes only its own fixed error slot. After joining, main's existing catch can report a rethrown worker failure.

The outer catch handles failure to create a thread: it joins any already-created workers before propagating the error. Worker tasks must finish independently; do not make them wait for another worker to be created. Lesson 07 adds a safely released start gate.

## 4. Write one threaded test and call it

Add this skeleton **above main, below the helpers**:

```cpp
template<class Store>
void test_distinct_writes() {
    Store store;
    run_workers(4, [&](std::size_t id) {
        // TODO: put 1,000 worker-specific keys here.
    }); // Returns only after workers have joined; failures are rethrown.
    // TODO: verify every key here using require, on the main thread.
}
```

Implement the two TODOs yourself:

1. Inside the lambda, loop `i` from 0 through 999. Use key `"t:" + std::to_string(id) + ":" + std::to_string(i)` and value `"value:" + std::to_string(i)`. Call `store.put`.
2. After `run_workers`, loop over all four ids and all 1,000 indices. Reconstruct each key, get it, require presence, then require the expected value. Do not check while other workers may still be writing.

Inside main's existing try block, **after the contract call and before the success message**, add:

```cpp
test_distinct_writes<kv::SingleLockStore>();
```

Change the success message to `Contract and distinct-write tests passed`. Run with Ctrl+F5. A helper or test you never call proves nothing; confirm both TODOs are implemented before accepting the success message. This is a concurrency exercise, not a proof covering all schedules.

## Explain the tradeoff

This baseline is simple to reason about because all map access uses one lock. Even unrelated keys wait for each other. Reads also serialize because `std::mutex` is exclusive. Copying a large result keeps the lock occupied longer, but protects the returned value's creation.

Checkpoint: describe the guarded interval in each operation, explain why a const read still locks, and distinguish a data race from the lost-update example. Keep this implementation permanently for comparison.

Next: [06 — Add sharding](06-sharding.md). Keep the baseline header and all test helpers. You will fill the other header and run your existing tests against the new type; no new executable is needed.
