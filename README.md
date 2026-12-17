# Concurrent KV Store

A thread-safe, in-memory key-value store written in C++17. The project compares two locking strategies against the same tests and workloads:

1. **Single-lock store:** one `std::unordered_map` guarded by one `std::mutex`. This is the simple, correct baseline.
2. **Sharded store:** keys are hashed across a fixed number of shards, and each shard has its own map and mutex. Threads touching different shards don't wait on each other.

The question it answers: how much throughput does lock sharding actually buy, and under which workloads?

> **Status: work in progress.** The single-lock store and its functional tests are done. The sharded store, concurrent tests and benchmarks are still being built. No performance numbers are published until they've been measured.

## API

Both stores expose the same interface:

```cpp
#include "kv/single_lock_store.hpp"

kv::SingleLockStore store;

store.put("user:1", "ada");          // insert or overwrite
std::optional<std::string> v = store.get("user:1");   // returns an owned copy, or std::nullopt
bool present = store.contains("user:1");
bool removed = store.erase("user:1");               // true if the key existed
```

Design notes:

- `get` returns a **copy** wrapped in `std::optional`, never a reference into the map, so callers can't hold a pointer that another thread later invalidates.
- Locks use RAII (`std::lock_guard`), so they're released on every exit path, including exceptions.
- The mutex is `mutable`, which lets read-only methods (`get`, `contains`) stay `const` while still locking.

## Roadmap

| Component | Status |
|---|---|
| `SingleLockStore`: `put` / `get` / `erase` / `contains` | ✅ Done |
| Functional tests (contract, overwrite, 10k-key growth) | ✅ Done |
| `ShardedStore<N>` with per-shard mutexes | 🚧 In progress |
| Concurrent tests (disjoint keys and shared hot keys) | ⏳ Planned |
| Benchmarks: read-heavy and mixed workloads, scaling with thread count | ⏳ Planned |
| Results write-up with raw CSV | ⏳ Planned |

**Out of scope:** networking, persistence, TTL and eviction, transactions, lock-free structures and dynamic resharding. This is a library for studying lock contention, not a database server.

## Layout

```text
include/kv/
  single_lock_store.hpp   # baseline: one map, one mutex
  sharded_store.hpp       # sharded design (in progress)
src/demo.cpp              # small usage demo
tests/store_tests.cpp     # functional and concurrent tests
bench/store_bench.cpp     # throughput benchmark (planned)
ConcurrentKV/             # Visual Studio solution
tutorials/                # step-by-step build notes
WORK_LOG.md               # progress log
```

## Building

The stores are header-only. The demo, tests and benchmark are separate executables.

Open `ConcurrentKV/ConcurrentKV.slnx` in Visual Studio, select `x64`, and run the `kv_demo` or `kv_tests` project. Use the `Release` configuration for any benchmarking.

So far it has only been built with MSVC. Support for GCC and Clang is planned.

## Tutorials

This repo was built step by step. The [tutorials](tutorials/README.md) cover each stage: the store's contract, threads and the single-lock baseline, sharding, concurrent testing, and how to benchmark honestly.
