#include <iostream>
#include <stdexcept>
#include <exception>
#include <string>
//#include "kv/single_lock_store.hpp"
#include "../include/kv/single_lock_store.hpp"
// Functional contract tests for the stores. Concurrent tests are in progress.
#include <cstddef>
#include <thread>
#include <vector>
using namespace std;
using namespace kv;

void require(bool condition, const string& message) {
    if (!condition) throw runtime_error(message);
}

template<class Work>
void run_workers(size_t count, Work work) {
}


template<class Store>

void test_contract() {
    Store store;
    require(!store.get("missing").has_value(),
        "Missing get should return no value");
    store.put("a", "one");
    auto result = store.get("a");

    require(result.has_value(), "a should be present after put");
    require(*result == "one", "a should contain one");
    store.put("a", "two");
	auto updated = store.get("a");
    require(updated.has_value(), "a should still exist after overwrite");
    require(*updated == "two", "a should contain two after overwrite");
    //require(store.contains("a"), "a whatever")
    // Add the remaining contract checks here, one case at a time.
    {
        Store growthStore;
        for (int i = 0; i < 10000; i++) {
			string key = "key" + to_string(i);
			string value = "value" + to_string(i);
			growthStore.put(key, value);
        }
        for (int i = 0; i < 10000; i++) {
			string key = "key" + to_string(i);
			string value = "value" + to_string(i);
			auto result = growthStore.get(key);
            require(result.has_value(), "Missing key: " + key);
			require(*result == value, "Incorrect value for key: " + key);
        }
    }
}


int main() {

    try {
        test_contract<SingleLockStore>();
        cout << "Contract tests passed" << endl;
        return 0;
    } catch (const exception& error) { 
        cerr << "TEST FAILED: " << error.what() << endl;
        return 1;
    }
}
