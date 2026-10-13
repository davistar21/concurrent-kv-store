# 03 — Turn your foundations playground into a store

Start exactly where lesson 02 ended: Visual Studio is open, `kv_demo` runs, and `src/demo.cpp` contains your string and hash-map exercises. This lesson takes you from that working program to your first store, one buildable step at a time. You do not need another project, tests, threads, or Git setup to begin.

Read and do each numbered step in order. Code blocks explicitly say whether to replace a whole file or change part of it. You will write the operation bodies yourself, with instructions and hints below.

## 1. Understand what changes from lesson 02

Previously, `main()` directly owned and manipulated a map:

```cpp
std::unordered_map<std::string, std::string> data;
data.insert_or_assign("name", "ada");
```

Now a class will own that map. `main()` will ask an object of that class to perform operations:

```cpp
kv::SingleLockStore store;
store.put("name", "ada");
```

This second snippet describes our destination; do not paste it yet. The benefit is one place to define how reads and writes work. Later, that same place will also control locking.

| File | What you write there |
|---|---|
| `include/kv/single_lock_store.hpp` | The class, its private map, and its operation bodies. |
| `src/demo.cpp` | The one `main()` function that creates and uses a store. |

A `.hpp` file is a C++ header. Including it makes its declarations and definitions available to the source file being compiled. It does not run independently and does not need `main()`. For this project, define methods inside the class, so no separate `single_lock_store.cpp` is necessary.

Your actual folder arrangement is:

```text
concurrent-key-value-store/
  ConcurrentKV/
    ConcurrentKV.slnx
    kv_demo/kv_demo.vcxproj
  include/kv/single_lock_store.hpp
  src/demo.cpp
```

Keep those files in place. A Solution Explorer filter such as “Header Files” organizes the view; it is not a folder you must move files into.

## 2. Tell Visual Studio where your header folder is

1. In Solution Explorer, right-click the **kv_demo project**, not the solution or `demo.cpp`.
2. Choose **Properties**.
3. At the top, set **Configuration** to **All Configurations** and **Platform** to **x64**. Use x64 in the main toolbar when running too.
4. Expand **Configuration Properties > C/C++ > General**.
5. Find **Additional Include Directories**. Click its value, then the dropdown arrow and **Edit**.
6. Add this as a new entry, keeping existing entries and inherited values:

```text
$(SolutionDir)..\include
```

7. Click **OK**, then **Apply**, then **OK** to close Properties.

`$(SolutionDir)` means the folder containing `ConcurrentKV.slnx`. The `..` moves up from `ConcurrentKV` into `concurrent-key-value-store`; `include` selects the header folder. Later, `#include "kv/single_lock_store.hpp"` adds the rest of the path.

Your current project file selects C++20. That can compile these C++17 exercises, so changing the language standard is not a prerequisite here. The code in these lessons will stay within C++17 features. No other setting needs changing for this step.

## 3. Make the existing header visible in the project

1. Right-click **Header Files** under `kv_demo`.
2. Choose **Add > Existing Item**.
3. Browse to:

```text
C:\path\to\backend-advanced\cpp\projects\concurrent-key-value-store\include\kv\single_lock_store.hpp
```

4. Select it and click **Add**. If it is already listed in Header Files, just open it.

Do not use Add New Item to create another copy. Adding an existing header makes it convenient to edit; step 2 is what enables the compiler to find it using our include path.

## 4. Build an empty class before writing operations

Replace the **entire contents of `single_lock_store.hpp`** with:

```cpp
#pragma once

#include <optional>
#include <string>
#include <unordered_map>

namespace kv {

class SingleLockStore {
public:
    // Add operations here in the following steps.

private:
    std::unordered_map<std::string, std::string> data_;
};

} // namespace kv
```

Here is what each new piece means:

- `#pragma once` prevents repeated inclusion of this header within one compilation unit.
- `namespace kv` groups our names. Outside it, write `kv::SingleLockStore`, just as you write `std::string` for a standard-library name.
- `public:` is where methods callable from `main()` will go.
- `private:` prevents `main()` from directly accessing the map.
- `data_` is the same kind of map you used in lesson 02. The underscore is a naming convention for a member, not special syntax.
- The semicolon after the class's closing brace is required.

Now preserve your lesson 02 experiments if you want them: copy them to a notes file outside the project's compiled source files. Then replace the **entire contents of `src/demo.cpp`** with:

```cpp
#include <iostream>
#include "kv/single_lock_store.hpp"

int main() {
    kv::SingleLockStore store;
    std::cout << "Store object created\n";
}
```

Save both files and press **Ctrl+F5**. Expect:

```text
Store object created
```

This verifies the include path and class declaration before adding behavior. A warning that `store` is not yet used is harmless at this checkpoint; the next step uses it. If the build fails, fix it using the troubleshooting table below before continuing.

## 5. Add `put`: move your write logic into the class

Inside the header, replace the comment under `public:` with this method skeleton. Keep `private:` and `data_` below it:

```cpp
void put(const std::string& key, const std::string& value) {
    // TODO: insert this key/value, or replace the value if the key exists.
}
```

This is a **definition** because it has a body in braces. `void put(...);` would only be a declaration promising a definition somewhere else. In this project, write all bodies inside the class.

`void` means no return value. The parameters borrow strings for this call without modifying them. The map stores its own copies; it does not retain references to these parameters.

**Your task:** use the map operation you tried in lesson 02 that inserts or overwrites. Use `data_`, `key`, and `value`, rather than hard-coding `"name"` and `"ada"`.

Hint: `insert_or_assign` accepts the key and its replacement value. You need one statement ending in a semicolon.

In `demo.cpp`, add this **inside `main()`, immediately after constructing `store`**:

```cpp
store.put("name", "ada");
```

Build and run again. The output is still `Store object created`: `put` stores data; it does not print. You will verify the stored value by reading it in the next step.

## 6. Add `get`: turn your map lookup into an optional result

Below `put`, still in the class's public section, add:

```cpp
std::optional<std::string> get(const std::string& key) const {
    // TODO: return an owned value if found, or std::nullopt if absent.
    return std::nullopt; // Temporary fallback; replace it with your logic.
}
```

The parameter's `const` protects the input key through this reference. The trailing `const` means this operation does not modify the store's logical data. Its return type is an optional **string value**, not a reference to the map.

Implement this algorithm inside the braces:

1. Call `data_.find(key)` and save the iterator.
2. Compare it with `data_.end()`.
3. If absent, return `std::nullopt`.
4. Otherwise return the iterator's mapped string, `it->second`. The string is copied into the returned optional.

**Connection to your foundations code:** `find` returns an iterator, not necessarily a raw pointer. It supports pointer-like `->` syntax. Never access `it->second` when `it == data_.end()`.

Do not use `data_[key]` here: you observed in lesson 02 that it inserts an absent key. Also, do not write `return "missing"`; missing data must be an absent optional, not a present string containing a message.

Replace the **entire `main()` function** with this checkpoint, leaving the two includes above it:

```cpp
int main() {
    kv::SingleLockStore store;
    std::cout << store.get("name").value_or("missing") << '\n';
    store.put("name", "ada");
    std::cout << store.get("name").value_or("missing") << '\n';
    store.put("name", "Updated");
    std::cout << store.get("name").value_or("missing") << '\n';
}
```

Build and run. Expected output, in order:

```text
missing
ada
Updated
```

If every line is `missing`, the temporary `get` fallback may still be there, or `put` may still have an empty body. If the final line is `ada`, check that your write operation actually overwrites existing keys.

## 7. Add `contains`: return a yes/no lookup result

Add this under `get`, in the public section:

```cpp
bool contains(const std::string& key) const {
    // TODO: return whether a lookup finds the key.
    return false; // Replace this fallback.
}
```

Use `find` and compare its result with `end()`. That comparison already produces a boolean. You do not need to copy a value, print anything, or call `get`. Use this approach even with C++20 selected so your code still meets the C++17 goal.

Append these lines **inside the existing `main()`, before its closing brace**:

```cpp
std::cout << std::boolalpha;
std::cout << store.contains("name") << '\n';
std::cout << store.contains("unknown") << '\n';
```

Run again. The previous three lines should remain, followed by `true` and `false`. `std::boolalpha` prints boolean words instead of `1` and `0`.

## 8. Add `erase`: convert the removal count to a boolean

Add this under `contains`, still before `private:`:

```cpp
bool erase(const std::string& key) {
    // TODO: remove the key and report whether this call removed anything.
    return false; // Replace this fallback.
}
```

You already tried the map's `erase` in lesson 02. It returns the number of removed entries: either 0 or 1 for this map. Return whether that count is nonzero. Do the removal once; you do not need a preliminary lookup.

Append these lines **inside `main()`, before its closing brace**:

```cpp
std::cout << store.erase("name") << '\n';
std::cout << store.erase("name") << '\n';
std::cout << store.get("name").value_or("missing") << '\n';
std::cout << store.contains("name") << '\n';
```

The complete demo should now print:

```text
missing
ada
Updated
true
false
true
false
missing
false
```

The two erase results differ because the first call removes the entry and the second finds nothing to remove. This demo verifies the basic behavior; lesson 04 will replace eyeballing output with automated checks in a separate test program.

## 9. Check ownership and empty values yourself

Keep the working class. Add these small experiments to `main()` one at a time:

1. Put `saved=old`, get it into a local optional, overwrite it with `new`, then erase the stored entry. Print the saved optional: it should still hold `old` because it owns a copy.
2. Put `empty` with an empty string value. Get it and print `has_value()`: it must be true even though printing the text shows no characters.
3. Use an empty string as a key and confirm you can write, read, and erase it.
4. Put distinct values under `Key` and `key`; both must survive because keys are case-sensitive.

Remember: `value_or("missing")` is a display convenience, not an unambiguous test for absence. Someone could legitimately store the string `"missing"`. Use `has_value()` to distinguish absence in tests.

## 10. State the contract you just implemented

| Operation | Required behavior |
|---|---|
| `put(k, v)` | Insert if absent, overwrite if present; return nothing. |
| `get(k)` | Return an owned copy or `std::nullopt`; never insert. |
| `erase(k)` | Return true only if this call removed an entry. |
| `contains(k)` | Return whether the key exists at lookup time. |

The map stays private. No public method returns a reference, pointer, or iterator into it. Do not add `size`, persistence, threads, or locking today. Allocation and string copying can throw; do not mark the methods `noexcept` or treat an allocation error as a missing key. There is no configured capacity limit, but available memory is finite.

The name `SingleLockStore` anticipates lesson 05. **Right now it has no lock and is only suitable for sequential use.** Keep the name so callers do not need renaming later.

## If something fails

| Symptom | What to check |
|---|---|
| Cannot open `kv/single_lock_store.hpp` | Step 2's include path, x64 selection, and the real header's location. Adding it to Header Files alone is not enough. |
| `kv` or `SingleLockStore` not recognized | Save the header, include it in `demo.cpp`, and check the namespace/class spelling. |
| An operation is inaccessible | Its definition must be under `public:`, not `private:`. |
| Unresolved external symbol for an operation | You added a declaration ending in `;` but no body. Put the definition inside the class. |
| Expected a semicolon after the class | The class ends with `};`; the namespace ends with `}`. |
| `main` already defined | Only `demo.cpp` should provide `main()` in `kv_demo`; do not re-add the generated source. |
| Runs old foundations output | Save and successfully build the current `demo.cpp`; refuse to run an old executable after a failed build. |
| Header includes work in one configuration only | Apply include settings to All Configurations for the platform you are using. |

If needed, use **View > Output**, select **Build**, and inspect the first relevant compiler or linker error. Fix that before chasing the later errors it may have caused.

## Finish here, then move to lesson 04

- [ ] `demo.cpp` includes the header and has exactly one `main()`.
- [ ] The class owns one private map and defines all four public methods.
- [ ] No temporary empty bodies or fallback returns remain in place of real logic.
- [ ] The demo prints the nine expected lines, and the ownership/empty-value experiments make sense.
- [ ] You can explain how `store.put(...)` now wraps the map operation you previously wrote directly in `main()`.

Continue to [04 — Functional tests](04-functional-tests.md). That lesson introduces the separate test project; you do not need it to complete this lesson. Later, lesson 05 will explain per-operation atomicity: locking one method does not make a sequence such as get-then-put into a single transaction.
