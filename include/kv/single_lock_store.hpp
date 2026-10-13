#pragma once

// Lesson 03: define kv::SingleLockStore and its four public operations here.
// Define methods inside the class body for this header-only project.
// Lesson 05: add the mutex and RAII guards before using concurrent callers.

#include <optional>
#include <string>
#include <unordered_map>

using namespace std;

namespace kv {
	class SingleLockStore {
	private:
		unordered_map<string, string> data;
	public:
		void put(const string& key, const string& value) {
			//data[key] = value;
			data.insert_or_assign(key, value);
			//data.emplace(key, value);
		}
		optional<string> get(const string& key) const {
			auto it = data.find(key);
			if (it != data.end()) {
				return it->second;
			}
			else return nullopt;
		}
		bool contains(const string& key) const {
			auto it = data.find(key);
			if (it != data.end()) {
				return true;
			}
			else return false;
		}
		bool erase(const string& key) {
			auto it = data.find(key);
			if (it != data.end()) {
				data.erase(it);
				return true;
			}
			else return false;
		}
	};
}
