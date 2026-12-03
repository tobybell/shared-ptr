#pragma once

extern "C" {
#include "shared.h"
}

constexpr void* xchg(void*& a, void* b) {
  auto c = a;
  a = b;
  return c;
}

template <typename T>
struct Shared {
  void* s {};
  Shared() = default;
  explicit Shared(T* p): s(shared_make(p, [](void* _) { delete (T*) _; })) {}
  Shared(void* s, int): s(s) {}
  Shared(Shared const& o): s(o.s) { s && (shared_retain(s), 0); }
  Shared(Shared&& o): s(o.s) { o.s = 0; }
  ~Shared() { s && (shared_release(xchg(s, 0)), 0); }
  Shared& operator=(Shared o) { return s = xchg(o.s, s), *this; }
  T* get() const { return s ? (T*) shared_get(s) : 0; }
  T& operator*() const { return *get(); }
  T* operator->() const { return get(); }
  explicit operator bool() const { return s; }
};

template <typename T>
struct Weak {
  void* w {};
  Weak() = default;
  Weak(void* w, int): w(w) {}
  Weak(Shared<T> const& o): w(o.s) { w && (weak_retain(w), 0); }
  Weak(Weak const& o): w(o.w) { w && (weak_retain(w), 0); }
  Weak(Weak&& o): w(o.w) { o.w = 0; }
  ~Weak() { w && (weak_release(xchg(w, 0)), 0); }
  Weak& operator=(Weak o) { return w = xchg(o.w, w), *this; }
  Shared<T> lock() const { return {w ? weak_lock(w) : 0, 0}; }
};
