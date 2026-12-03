#pragma once

void* shared_make(void*, void (*)(void*));
void shared_retain(void*);
void shared_release(void*);
void weak_retain(void*);
void weak_release(void*);
void* weak_lock(void*);
static inline void* shared_get(void* s) { return *(void**) s; }
