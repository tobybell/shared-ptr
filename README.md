# shared-ptr

A tiny C++ atomic shared pointer implementation.

## Overview

My goals with this implementation were (a) to distill only the most essential
aspects of implementing an atomic strong- and weak-reference counting pointer,
and (b) to yield a shorter, leaner implementation with less impact to compile
time than including `<memory>` from the standard library.
Both of these goals generally encouraged pursuing simplicity in the
implementation.

### Features

- `Shared<T>` and `Weak<T>` types analogous to `std::shared_ptr<T>` and `std::weak_ptr<T>`
- Short, simple implementation
- Separate header and implementation files to keep compile time low
- Separate C- and C++-compatible APIs
- Single-pointer-sized `Shared<T>` and `Weak<T>` types (`sizeof(Shared<T>) == sizeof(void*)`)
- Atomic/thread-safe (equivalent to `std::shared_ptr<T>`)

### Limitations

- Only manages a single pointer—no ability to point at sub-objects like `std::shared_ptr`
- Separate implementation files may reduce compiler optimizations

### Repo Contents

- `shared.cc` → Main implementation (C++)
- `shared.h` → API (C)
- `shared.hh` → API (C++ wrapper)
- `test.cc` → Example C++ usage and unit test program

## Interface

This implementation has two interfaces—one in C (`shared.h`)
and one in C++ (`shared.hh`).
The C interface consists of eight free functions for creating, accessing, and
retaining and releasing strong and weak references.
The C++ interface uses the C interface internally, but wraps it in
`Shared<T>` and `Weak<T>` types to leverage RAII and more strongly enforce
correct usage at compile time.

### C API

- `shared_make` → Create a shared reference
- `shared_get` → Unwrap a shared reference (get the managed pointer)
- `shared_retain`/`shared_release` → Increment/decrement the strong count
- `weak_retain`/`weak_release` → Increment/decrement the weak count
- `weak_lock` → Attempt to increment the strong count on a weak reference

#### Create a shared reference from an existing pointer `ptr` and deleter `cleanup`
```c
void* shared_make(void* ptr, void (*cleanup)(void*));
```
Returns a new shared reference with a strong count of 1 and a weak count of 1. If ever the strong count drops to 0, `cleanup(ptr)` will execute and the weak count will decrement.
If ever the weak count drops to 0,
the shared reference will be destroyed and `ptr` will be invalid.
Each call to `shared_make` must correspond to exactly one call to `shared_release`.

#### Increment/decrement the strong count for reference `ref`

```c
void shared_retain(void* ref);
void shared_release(void* ref);
```

`ref` must be a valid reference previously returned by `shared_make` and known to have a positive strong count.
It is invalid to call `shared_retain` or `shared_release` on a weak reference (only known to have a positive weak count).
`shared_retain` increments the strong count and is conceptually equivalent to "copying" the reference. `shared_release` decrements the strong count and may destroy the managed object if the strong count drops to 0.
Each call to `shared_retain` should correspond to exactly one call to `shared_release`, and
each call to `shared_release` should correspond to exactly one call to one of `shared_retain`, `shared_make`, or `weak_lock`.

#### Increment/decrement the weak count for reference `ref`

```c
void weak_retain(void* ref);
void weak_release(void* ref);
```

`ref` must be a valid reference previously returned by `shared_make` and known to have a positive weak count.
Note that if the pointer is known to have a positive strong count, then it is known to have a positive weak count
(therefore, it is valid to call `weak_retain` on a strong reference to create a weak reference from it).
Each call to `weak_release` should correspond to exactly one call to `weak_retain` and vice versa.

#### Retrieve the managed pointer for a shared reference `ref`

```c
void* shared_get(void* ref);
```

Returns the `ptr` that was originally passed to `shared_make`.
`ref` must be a valid shared reference and known to have a positive strong count.
It is invalid to call `shared_get` on a weak reference without first calling `shared_lock`.

#### Attempt to increment the strong count on weak reference `ref`

```c
void* weak_lock(void* ref);
```

`ref` must be a valid reference (known to have a positive weak count). Returns the same reference if the managed pointer is still valid, or `null` if it is not. If it returns `null`, the strong count is zero and the managed object was already destroyed. If it returns non-null, the strong count is guaranteed to be positive.
Each successful call to `weak_lock` should correspond to exactly one call to `shared_release`.

### C++ API

The C++ API simply wraps the C API and provides ergonomic types `Shared<T>` and `Weak<T>` with analogous behavior to `std::shared_ptr<T>` and `std::weak_ptr<T>`.

## Building

To build and run the example `test.cc` program:

```sh
clang++ -std=c++20 -O2 shared.cc test.cc && ./a.out
```

If the program runs and exits cleanly, the internal assertions passed.
To use the code as a library in another project,
copy only `shared.cc`, `shared.hh`, and `shared.h` into your project,
and add an appropriate rule for the `shared.cc` translation unit in your build system.

## License

This software is distributed under the [MIT license](LICENSE). Go wild.
