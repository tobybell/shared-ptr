#pragma once

typedef void* ref;
ref shared_make(void*, void (*)(void*));
void shared_retain(ref);
void shared_release(ref);
void weak_retain(ref);
void weak_release(ref);
char weak_lock(ref);
static inline void* shared_get(ref s) { return *(void**) s; }
