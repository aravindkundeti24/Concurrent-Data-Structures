#pragma once
#include <stdatomic.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct aba_node {
    struct aba_node *next;
    int val;
} aba_node_t;

typedef struct {
    _Atomic(aba_node_t*) top;
} recycler_t;

static inline void recycler_init(recycler_t *r) {
    atomic_store(&r->top, NULL);
}
static inline void recycler_put(recycler_t *r, aba_node_t *n) {
    aba_node_t *old;
    do { old = atomic_load(&r->top); n->next = old; }
    while (!atomic_compare_exchange_strong(&r->top, &old, n));
}
static inline aba_node_t *recycler_get(recycler_t *r) {
    aba_node_t *old, *next;
    do {
        old = atomic_load(&r->top);
        if (!old) return NULL;
        next = old->next;
    } while (!atomic_compare_exchange_strong(&r->top, &old, next));
    return old;
}

// ABA-tagged Treiber stack 
typedef struct {            // 16B tagged 
    aba_node_t *ptr;
    uint64_t tag;
} tagged_ptr_t;

typedef struct {
    _Atomic(tagged_ptr_t) top;  // ABA-protected (16B CAS)
    recycler_t rec;  
} stack_lf_aba;

static inline stack_lf_aba *stack_lf_aba_create(void) {
    stack_lf_aba *s = (stack_lf_aba*)calloc(1, sizeof(*s));
    tagged_ptr_t init = { .ptr = NULL, .tag = 0 };
    atomic_store(&s->top, init);
    recycler_init(&s->rec);
    return s;
}

static inline bool stack_lf_aba_push(stack_lf_aba *s, int v) {
    aba_node_t *n = recycler_get(&s->rec);
    if (!n) n = (aba_node_t*)malloc(sizeof(*n));
    if (!n) return false;
    n->val = v;

    for (;;) {
        tagged_ptr_t old = atomic_load(&s->top);
        n->next = old.ptr;
        tagged_ptr_t neu = (tagged_ptr_t){ .ptr = n, .tag = old.tag + 1 };
        if (atomic_compare_exchange_strong(&s->top, &old, neu)) return true;
    }
}

static inline bool stack_lf_aba_pop(stack_lf_aba *s, int *out) {
    for (;;) {
        tagged_ptr_t old = atomic_load(&s->top);
        aba_node_t *p = old.ptr;
        if (!p) return false;
        tagged_ptr_t neu = (tagged_ptr_t){ .ptr = p->next, .tag = old.tag + 1 };
        if (atomic_compare_exchange_strong(&s->top, &old, neu)) {
            *out = p->val;
            recycler_put(&s->rec, p);  // recycle
            return true;
        }
    }
}
