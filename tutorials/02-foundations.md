# 02 — Refresh only the C++ you need

Use the existing `src/demo.cpp` in your working `kv_demo` project as the playground. Do not create another file or project. Replace the statements inside its existing `main()` with each exercise, add any required includes at the top, and run with Ctrl+F5. Keep only one `main()`; the snippets below are pieces to try inside it, not complete replacement programs. Your successful `ready`/`missing` exercise means you can start immediately.

## Values, references, and lifetime

`std::string` owns its text. A copy is a separate value. A reference borrows an existing object. `const std::string&` avoids copying an input while preventing changes through that reference; it does not extend arbitrary lifetimes or make other threads safe.

```cpp
std::string original = "first";
std::string copy = original;
const std::string& borrowed = original;
original = "second";
// Predict copy and borrowed, then print both.
```

The copy remains `first`; the reference observes `second`. A returned reference to a local variable dangles after the function returns. A reference to a map value also depends on the map's lifetime and whether the element is erased. Our store returns a copy so the caller owns its result.

`std::move(x)` permits move-aware operations to consume `x`; it does not itself move bytes. A moved-from string is valid but its contents are unspecified. For this project, prefer simple copies first and explain any later move optimization. You do not need raw `new`, `delete`, inheritance, or smart pointers.

## Hash storage

Include `<unordered_map>` and try:

```cpp
std::unordered_map<std::string, std::string> data;
data.insert_or_assign("name", "ada");
auto it = data.find("name");
if (it != data.end()) {
    std::cout << it->second << '\n';
}
```

The map owns both strings. `it->first` is the key and `it->second` the value. A hash maps a key to a number; the container uses hash buckets and equality checks to distinguish colliding keys. Different keys with equal hashes are still distinct entries. Lookup is average O(1) in entry count, with worst-case O(n); hashing a string and copying its value also cost time proportional to their lengths.

Exercises:

1. Insert the same key twice with different values. Explain why there is one entry.
2. Find an absent key and compare `size()` before and after.
3. Access an absent key using `data["absent"]`. Observe the inserted empty string. This is why `operator[]` is inappropriate for a read API.
4. Call `erase("name")` twice and print its return values (1, then 0).
5. Insert many entries. Explain why rehashing makes concurrent structural modification especially dangerous. Reserving capacity may reduce rehashes; it does not provide synchronization.

## Missing is different from empty

Include `<optional>`. `std::optional<std::string>` holds either a string or no value. An empty string is a present value:

```cpp
std::optional<std::string> missing = std::nullopt;
std::optional<std::string> empty = std::string{};
// missing.has_value() is false; empty.has_value() is true.
```

Use `if (result)` before `*result`; `value()` throws if absent. Do not use an empty string or the text `"not found"` as a missing sentinel because those may be legitimate values.

## Classes and const

A class keeps its map private so every access follows its API. Public methods express the operations callers may perform. A trailing `const`, as in `get(...) const`, promises not to change the object's logical content through that method. Later a `mutable` mutex allows a const lookup to synchronize without making the map mutable.

Define short methods inside the class in a header and use `#pragma once`. Such definitions are implicitly inline and can be included by several executables. Include what you use rather than relying on headers to include each other.

## RAII and scope

RAII means an object's lifetime controls a resource. A `std::lock_guard<std::mutex>` locks on construction and unlocks on destruction. That cleanup happens on ordinary scope exit, early return, and exception unwinding. You will keep the guard alive until the lookup and result copy finish.

Checkpoint: without looking back, explain map ownership, `find` versus `[]`, optional versus empty string, const inputs, and why returning a borrowed map value would undermine this API.

Next: [03 — Turn your foundations playground into a store](03-contract-and-sequential-store.md). Start at step 1 with your current `demo.cpp`. It walks through adding the existing header, setting its include path, creating a class, and implementing each operation with a build/run checkpoint. You do not need to configure anything separately before reading it.
