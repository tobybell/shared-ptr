extern "C" {
#include "shared.h"
}

#include <atomic>

#define check(c) ((c) || (__builtin_trap(), 0))

struct Ctl {
  void* ptr;
  void (*del)(void*);
  std::atomic<int> strong {1};
  std::atomic<int> weak {1};
};

void* shared_make(void* ptr, void (*del)(void*)) {
  check(ptr);
  check(del);
  return new Ctl {ptr, del};
}

void shared_retain(ref s) {
  auto c = (Ctl*) s;
  check(c->strong.fetch_add(1, std::memory_order_relaxed) > 0);
}

void shared_release(ref s) {
  auto c = (Ctl*) s;
  auto n = c->strong.fetch_sub(1, std::memory_order_acq_rel);
  check(n > 0);
  if (n != 1)
    return;
  c->del(c->ptr);
  c->ptr = 0;
  weak_release(s);
}

void weak_retain(ref w) {
  auto c = (Ctl*) w;
  check(c->weak.fetch_add(1, std::memory_order_relaxed) > 0);
}

void weak_release(ref w) {
  auto c = (Ctl*) w;
  auto n = c->weak.fetch_sub(1, std::memory_order_acq_rel);
  check(n > 0);
  if (n == 1)
    delete c;
}

char weak_lock(ref w) {
  auto c = (Ctl*) w;
  auto n = c->strong.load(std::memory_order_acquire);
  while (n) {
    check(n > 0);
    if (c->strong.compare_exchange_weak(n, n + 1, std::memory_order_acq_rel))
      return 1;
  }
  return 0;
}
