#include "shared.hh"

#define check(c) ((c) || (__builtin_trap(), 0))

template <class T> constexpr T&& move(T& x) { return (T&&) x; }
template <class T> constexpr T&& move(T&& x) { return (T&&) x; }

struct Object {
  bool& dead;
  ~Object() { dead = 1; }
};

int main() {
  {
    auto s = Shared(new int(5));
    check(*s == 5);
    *s = 6;
    check(*s == 6);
  }

  {
    bool dead {};
    auto s = Shared(new Object {dead});
    s = {};
    check(dead);
  }

  {
    bool dead {};
    { auto s = Shared(new Object {dead}); }
    check(dead);
  }

  {
    bool dead {};
    {
      Shared<Object> s2;
      {
        auto s1 = Shared(new Object {dead});
        s2 = s1;
      }
      check(!dead);
      check(s2);
    }
    check(dead);
  }

  {
    bool dead {};
    auto s1 = Shared(new Object {dead});
    { auto s2 = move(s1); }
    check(dead);
    check(!s1);
  }

  {
    bool dead {};
    auto s = Shared(new Object {dead});
    auto w = Weak(s);
    s = {};
    check(dead);
    check(!w.lock());
  }

  {
    bool dead {};
    auto s = Shared(new Object {dead});
    auto w = Weak(s);
    auto s2 = w.lock();
    check(s2);
    s = {};
    check(!dead);
    s2 = {};
    check(dead);
  }

  {
    bool dead {};
    auto s = Shared(new Object {dead});
    auto w = Weak(s);
    auto s2 = w.lock();
    check(s2);
    s = {};
    check(!dead);
    s2 = {};
    check(dead);
  }

  {
    bool dead1 {};
    bool dead2 {};
    auto s1 = Shared(new Object {dead1});
    auto s2 = Shared(new Object {dead2});

    auto tmp = move(s1);
    s1 = move(s2);
    s2 = move(tmp);

    check(!dead1);
    check(!dead2);

    s1 = {};
    check(dead2);
    check(!dead1);

    s2 = {};
    check(dead1);
  }

  {
    Shared<Object> arr[50];
    bool dead {};
    auto s = Shared(new Object {dead});
    for (int i {}; i < 50; ++i)
      arr[i] = s;
    s = {};
    for (int i = 49; i > 0; --i)
      arr[i] = {};
    check(!dead);
    arr[0] = {};
    check(dead);
  }

  // Limitation: These tests currently do not test atomic operations from
  // multiple threads.
}
