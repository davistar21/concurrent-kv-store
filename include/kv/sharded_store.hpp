#pragma once

// ShardedStore<ShardCount>: keys are hashed across a fixed number of shards,
// each with its own map and mutex. Same public API as SingleLockStore.
// Status: in progress.

namespace kv {
// TODO: implement ShardedStore.
}
