#pragma once

// SingleLockStore: the baseline thread-safe store.
// One unordered_map guarded by one mutex; every operation takes the lock.

#include <optional>
#include <string>
#include <unordered_map>
#include <mutex>
using namespace std;

namespace kv {
	class SingleLockStore {
	private:
		unordered_map<string, string> data;
		mutable mutex mutex; // logical constness: mutable allows modification in const methods 
		// and locking mutex only changes the internal state of the mutex, not the logical state of the store
		
	public:
		void put(const string& key, const string& value) {
			lock_guard<std::mutex> lock(mutex);
			//data[key] = value;
			data.insert_or_assign(key, value);
			//data.emplace(key, value);
		}
		optional<string> get(const string& key) const {
			lock_guard<std::mutex> lock(mutex);
			auto it = data.find(key);
			if (it != data.end()) {
				return it->second;
			}
			else return nullopt;
		}
		bool contains(const string& key) const {
			lock_guard<std::mutex> lock(mutex);
			auto it = data.find(key);
			if (it != data.end()) {
				return true;
			}
			else return false;
		}
		bool erase(const string& key) {
			lock_guard<std::mutex> lock(mutex);
			auto it = data.find(key);
			if (it != data.end()) {
				data.erase(it);
				return true;
			}
			else return false;
		}
	};
}
