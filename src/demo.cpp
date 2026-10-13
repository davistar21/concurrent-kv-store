#include <iostream>
#include "kv/single_lock_store.hpp"
#include <thread>
using namespace std;
using namespace kv;

int main() {
    //SingleLockStore store;
    //cout << store.get("name").value_or("missing") << '\n';
    //store.put("name", "ada");
    //cout << store.get("name").value_or("missing") << '\n';
    //store.put("name", "Updated");
    //cout << store.get("name").value_or("missing") << '\n';
    //cout << boolalpha;
    //cout << store.contains("name") << '\n';
    //cout << store.contains("unknown") << '\n';
    //cout << store.erase("name") << '\n';
    //cout << store.erase("name") << '\n';
    //cout << store.get("name").value_or("missing") << '\n';
    //cout << store.contains("name") << '\n';

    int answer = 0;
    auto task = [&answer] {
        answer = 42;
        };
    thread worker(task);
    worker.join(); // join waits for a thread
    cout << answer << '\n';
    return 0;
}