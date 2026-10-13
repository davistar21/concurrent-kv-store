# 04 — Turn the contract into executable checks

## 1. Start from your finished lesson 03

You have a `SingleLockStore` with four working operations in `include/kv/single_lock_store.hpp`. Your `kv_demo` program calls them and prints results. Keep both files: this lesson adds a second program that checks results automatically. It uses the **same header**, not another copy of your class.

Printing `missing` let you inspect one result manually. A test instead asks “is this optional absent?” and reports failure if the answer is no. A **test harness** is just the small program that runs those questions and reports success or failure. It is not a new library or special Visual Studio project type.

Today you edit only `tests/store_tests.cpp`, plus Visual Studio project settings if needed. Do not add threads or alter correct store behavior.

## 2. Connect the test program to Visual Studio

Your solution may already contain `kv_tests`. If it does, skip creating it and check the remaining steps.

1. Open `ConcurrentKV/ConcurrentKV.slnx`. In Solution Explorer, right-click the **solution**, choose **Add > New Project**, select C++ **Console App**, and name it `kv_tests`. Use the existing `ConcurrentKV` folder as its location.
2. Under `kv_tests > Source Files`, remove its generated main source from the project. Right-click Source Files → **Add > Existing Item** and choose the existing outer `tests/store_tests.cpp`. Only that file should define `main()` in `kv_tests`.
3. Right-click **kv_tests > Properties**. Select **All Configurations**, **x64**. Under **C/C++ > General > Additional Include Directories**, add `$(SolutionDir)..\include`, preserving inherited entries. Apply and close. C++17 or later is sufficient; your working C++20 setting can remain.
4. Right-click `kv_tests` → **Set as Startup Project**. Select **Debug | x64** in the toolbar.

You may add `single_lock_store.hpp` to this project's Header Files filter for easy navigation, but the include path is what makes compilation work. Your store is header-defined, so no project reference to `kv_demo` is needed. `kv_demo` and `kv_tests` are separate programs, each with one main; they are not supposed to call each other's main.

## 3. Replace the placeholder with one complete test

Replace the **whole contents of `tests/store_tests.cpp`** with this starter. Keep your store implementation unchanged:

```cpp
#include <iostream>
#include <exception>
#include <stdexcept>
#include <string>
#include "kv/single_lock_store.hpp"

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Store>
void test_contract() {
    Store store;
    require(!store.get("missing").has_value(),
            "Missing get should return no value");
    // Add the remaining contract checks here, one case at a time.
}

int main() {
    try {
        test_contract<kv::SingleLockStore>();
        std::cout << "Contract tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << '\n';
        return 1;
    }
}
```

Save and run **Ctrl+F5**. Expect `Contract tests passed`. At this point that message means **one check** passed, not that the whole store has been tested. If you still see “not implemented,” confirm that you replaced the right file, saved it, and selected the correct startup project.

Understand the new structure before adding more:

- `require(condition, message)` returns normally if the condition is true. If false, it throws an error carrying your message.
- `throw` interrupts the test and transfers control to main's matching `catch`. `error.what()` gives the diagnostic text. Return 1 signals failure; return 0 signals success.
- `template<class Store>` means the function can use a supplied store type. The call `test_contract<kv::SingleLockStore>()` tells the compiler which type `Store` stands for. Lesson 06 will supply another class to the same function.
- The local `Store store;` creates an empty store for this invocation. Do not create one global store shared by all tests.
- Helpers and test functions belong **above main**, outside every other function. Do not paste a second main or define a test inside main.

Before continuing, temporarily change the condition in this first check to `false`. Run again: expect `TEST FAILED: Missing get should return no value` and exit code 1. Restore the real condition and rerun. Now you know the harness actually detects failure.

Avoid relying on `assert`: Release builds can remove assertions, and expressions inside them must not perform required operations.

## 4. Turn each demo operation into a check

Inside `test_contract`, **after the existing missing check**, add:

```cpp
store.put("a", "one");
auto result = store.get("a");
require(result.has_value(), "a should be present after put");
require(*result == "one", "a should contain one");
```

Run again. This checks the same write/read you previously printed in `demo.cpp`. `*result` accesses the contained string, so the presence check must come first. The `require` exception prevents the second check from running if the optional is absent.

Now write the overwrite case yourself: put `a=two`, get a **new result** (the earlier result owns an old copy), require presence, and compare with `two`. Build and run before adding the next case. Do the same for every row below.

## Required test cases

| Case | Actions | Expected result |
|---|---|---|
| Missing | Get/check/erase `missing` | No value, false, false. |
| Insert | Put `a=one`; get/check `a` | Present `one`, true. |
| Overwrite | Put `a=two`; get `a` | Present `two`. |
| Erase | Erase `a` twice; get/check | True, false, absent, false. |
| Isolation | Put `a=one`, `b=two`; erase `a` | `b` still equals `two`. |
| Empty value | Put `empty=""` | Present optional containing empty text. |
| Empty key | Put `""=value`; get/erase empty key | Normal write/read/delete behavior. |
| Case | Put `Key=upper`, `key=lower` | Both remain independent. |
| Copy ownership | Get `a=old`; overwrite then erase `a` | Previously returned optional still holds `old`. |
| Caller mutation | Modify a returned string | A later get still returns the stored original. |
| Growth | Insert 10,000 numbered keys; read all | Every expected value survives growth. |

Check presence before accessing a value. For example:

```cpp
auto result = store.get("a");
require(result.has_value(), "a should be present");
require(*result == "one", "a should contain one");
```

Use fresh instances or deliberately reset state between cases so one test does not accidentally supply another's prerequisites. Test behavior through public methods; you do not need a public `size()` for this project.

For independent cases, place each case in a brace block inside `test_contract`, with its own `Store store;`. A block-local variable can have the same name as one outside that block, but it refers to a fresh object. Alternatively, use separate template test functions above main. Keep your first version simple and consistent. For growth, generate keys using `"key-" + std::to_string(i)` and values using `"value-" + std::to_string(i)`; insert in one loop and check in a second loop.

## Check that the tests detect mistakes

Temporarily break overwrite so it only inserts. Run the tests, observe a nonzero exit and a useful message, then restore the implementation. Repeat by returning an empty string for a missing key. If tests stay green, fix the checks before continuing.

Select **Debug | x64**, build `kv_tests`, and run with **Ctrl+F5**. Require the success message and exit code 0; a failure must print its message and return 1. Use **F5** with a breakpoint on the failing `require` call to inspect the actual value and call stack. The debugger's Output window reports the process exit code. These tests run in your console harness, not Test Explorer.

On failure, reduce to one key and one operation. A compiler error concerns code structure/types; a linker error often means a missing definition; a test failure means the built program violated an expectation. Record which you encountered and the root cause.

Checkpoint: all cases pass and a deliberately broken implementation fails. Your tests must keep running in Release mode too.

## Leave the project ready for lesson 05

Switch the toolbar to **Release | x64**, run the tests again, then switch back to Debug. Keep `kv_tests` as the startup project and keep `test_contract` and `require`: all later test lessons extend this file.

You should now have unchanged sequential store operations plus automated checks for the table above. Record the result in `WORK_LOG.md`. Next is [05 — Add locking](05-threads-and-single-lock.md): you will edit the existing store header, rerun these same tests, and only then introduce workers. Do not replace this test file with a new placeholder.
