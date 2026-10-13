# 06 — Partition storage and locks together

Goal: operations on separate partitions can overlap. They are not guaranteed to run faster on every machine or workload.

## 1. Start with the locked baseline still working

At the end of lesson 05, `single_lock_store.hpp` has one map and one mutex. `store_tests.cpp` contains `require`, `run_workers`, `test_contract`, `test_distinct_writes`, and one main that invokes both tests for the baseline. Run `kv_tests` once to confirm that state. Do not erase or rename any of it.

This lesson fills `include/kv/sharded_store.hpp` and adds test calls in the **existing** `kv_tests` project. `ShardedStore` is a second class, not a replacement for `SingleLockStore`. Both will coexist so lesson 08 can compare them.

In Solution Explorer, right-click **kv_tests > Header Files > Add > Existing Item**, select the outer `include/kv/sharded_store.hpp`, and open it. Your existing include-directory setting already covers this file. Add `#include "kv/sharded_store.hpp"` next to the baseline include in `tests/store_tests.cpp`. Do not add another main or another project.

## The design

For a fixed positive shard count N, select `std::hash<std::string>{}(key) % N`. Each shard owns **its own map and mutex**. Every operation uses the same routing function. Hash collisions do not lose data: the selected map still distinguishes keys by equality.

```text
key → hash(key) % N → one shard → acquire its mutex → access its map
                         ├─ shard 0: mutex + unordered_map
                         ├─ shard 1: mutex + unordered_map
                         └─ ...
```

Multiple mutexes around one shared map are not this design. Structural changes to that one map would still race. The independently owned maps are essential.

## 2. Create the new class shell

Replace the **entire placeholder header** with this starting structure:

```cpp
#pragma once
#include <array>
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

namespace kv {
template<std::size_t ShardCount = 16>
class ShardedStore {
    static_assert(ShardCount > 0, "ShardCount must be positive");
    struct Shard {
        mutable std::mutex mutex;
        std::unordered_map<std::string, std::string> data;
    };
    std::array<Shard, ShardCount> shards_;
    std::size_t shard_index(const std::string& key) const {
        return std::hash<std::string>{}(key) % ShardCount;
    }
public:
    // Add the four operation definitions here in step 3.
};
} // namespace kv
```

`template<std::size_t ShardCount = 16>` takes a number at compile time. `kv::ShardedStore<1>` and `kv::ShardedStore<16>` are types with different fixed array lengths. This differs from `test_contract<Store>`, which takes a type. The `static_assert` rejects a zero-length design during compilation, before modulo by zero can occur.

Everything before `public:` is private because this is a class. `Shard` is a small nested struct grouping one mutex and one map. `std::array` owns exactly `ShardCount` of those groups.

Save and build `kv_tests` now, **without adding new test calls yet**. Existing baseline tests should still pass. This checkpoint checks header syntax, not the unimplemented sharded behavior.

## 3. Port one operation at a time

Copy your baseline's four method definitions into the new header's public section as a starting point. Do not copy the entire baseline class or its private members. Before building, change every method to select one shard and access only that shard's map.

At the start of `put` and `erase`, use:

```cpp
auto& shard = shards_[shard_index(key)];
std::lock_guard<std::mutex> lock(shard.mutex);
```

At the start of the trailing-const `get` and `contains`, use:

```cpp
const auto& shard = shards_[shard_index(key)];
std::lock_guard<std::mutex> lock(shard.mutex);
```

Remove the copied baseline guard using `mutex_`. Change **every** old map access, including `end()` comparisons, to `shard.data`. For example, a lookup starts with `shard.data.find(key)`. Preserve your insert/overwrite, missing-value, deletion, and owned-copy logic. Do not unlock before finishing a return-value copy.

The `&` matters: you are referring to the shard in the array, not copying its noncopyable mutex. No global mutex or free-standing map belongs in this class.

Include `<array>`, `<cstddef>`, `<functional>`, `<mutex>`, `<optional>`, `<string>`, and `<unordered_map>`. `std::array` gives fixed storage and avoids growing/moving a container of nonmovable mutex-owning objects. Keep shard count fixed for the store's lifetime. You do not need pointers or heap-owned shards.

1. Write a private `std::size_t shard_index(const std::string& key) const` using the formula above.
2. In each method, compute the index, select the shard, lock its mutex, and operate on **that shard's map**.
3. In const methods, use a const shard reference. Its `mutable` mutex remains lockable while its map remains logically read-only.
4. Copy the returned value before the shard guard is destroyed.
5. Keep all four public signatures identical to the baseline. Do not add a global mutex.

## 4. Run the tests you already wrote against the new type

After all four operations have bodies, add these calls **inside main's try block in `store_tests.cpp`, after the existing baseline calls and before its success message**:

```cpp
test_contract<kv::ShardedStore<1>>();
test_contract<kv::ShardedStore<16>>();
test_distinct_writes<kv::ShardedStore<1>>();
test_distinct_writes<kv::ShardedStore<16>>();
```

Keep the baseline calls. Set the message to `Baseline and sharded tests passed`, then run `kv_tests` with Ctrl+F5. Your unchanged test functions now exercise three types. One shard should behave correctly and serves as a comparison point for routing overhead.

If an error mentions a deleted copy constructor, check for `auto shard = ...` instead of a reference. If a method is inaccessible, check `public:`. If results are wrong, verify all four methods use the same routing function and that no copied `data`/`data_` access remains outside `shard.data`.

## Reason about correctness before measuring speed

The same key always selects the same shard within this store, so its competing operations serialize under one mutex. Different keys may select the same shard and contend. Different shards have separate state and locks, allowing concurrent execution. No operation here needs more than one lock, simplifying deadlock reasoning.

Sharding reduces the number of operations competing for one lock when keys distribute well. It does not improve average hash-map lookup complexity. A hot key still has one lock. More shards cost additional map/mutex metadata and can increase cache overhead. Hash values need not be stable between implementations or runs; this project is neither persistence nor a distributed routing protocol.

## Why omit global operations?

Summing each shard's size under separate locks would not necessarily describe a single instant while writes occur. An atomic global snapshot or `clear` with snapshot semantics needs a broader contract and coordination. Leave these out. If you later add multi-key operations, establish one consistent lock ordering or use an appropriate deadlock-avoidance facility.

Checkpoint: draw the layout from memory; explain why independent maps matter; explain why 16 shards does not mean 16-times speedup. Then run the concurrent suite from lesson 07 for both classes.

Continue to [07 — Concurrent tests](07-concurrent-tests.md). Keep both headers unchanged unless a test reveals a bug. That lesson extends `store_tests.cpp` and replaces only the worker helper, not your contract tests.
