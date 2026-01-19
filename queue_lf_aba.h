#pragma once
#include <stdatomic.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    void *ptr;
    uint64_t tag;
} qtag_ptr_t;

typedef struct ms_aba_node {          // node next ABA-tagged
    _Atomic(qtag_ptr_t) next;  
    struct ms_aba_node *rnext; 
    int val;
} ms_aba_node_t;

typedef struct {
    _Atomic(ms_aba_node_t*) top;   // top of recycler stack
} qrecycler_t;

static inline void qrecycler_init(qrecycler_t *r) {
    atomic_store(&r->top, NULL);
}

static inline void qrecycler_put(qrecycler_t *r, ms_aba_node_t *n) {
    ms_aba_node_t *old;
    do {
        old = atomic_load(&r->top);
        n->rnext = old;                    
        atomic_store(&n->next, ((qtag_ptr_t){ .ptr=NULL, .tag=0 }));
    } while (!atomic_compare_exchange_strong(&r->top, &old, n));
}

static inline ms_aba_node_t *qrecycler_get(qrecycler_t *r) {
    ms_aba_node_t *old, *next;
    do {
        old = atomic_load(&r->top);
        if (!old) return NULL;
        next = old->rnext;                 
    } while (!atomic_compare_exchange_strong(&r->top, &old, next));
    return old;
}

typedef struct {
    _Atomic(qtag_ptr_t) head; 
    _Atomic(qtag_ptr_t) tail;  
    qrecycler_t rec;   
} queue_lf_aba;

static inline qtag_ptr_t qatomic_l(_Atomic(qtag_ptr_t) *a) {
    return atomic_load(a);
}
static inline bool qatomic_cas(_Atomic(qtag_ptr_t) *a, qtag_ptr_t *old, qtag_ptr_t newv) {
    return atomic_compare_exchange_strong(a, old, newv);
}

static inline queue_lf_aba *queue_lf_aba_create(void) {
    queue_lf_aba *q = (queue_lf_aba*)calloc(1, sizeof(*q));
    ms_aba_node_t *dummy = (ms_aba_node_t*)calloc(1, sizeof(*dummy));
    atomic_store(&dummy->next, ((qtag_ptr_t){ .ptr=NULL, .tag=0 }));
    qtag_ptr_t d = { .ptr = dummy, .tag = 0 };
    atomic_store(&q->head, d);
    atomic_store(&q->tail, d);
    qrecycler_init(&q->rec);
    return q;
}

static inline bool queue_lf_aba_enqueue(queue_lf_aba *q, int v) {
    ms_aba_node_t *n = qrecycler_get(&q->rec);
    if (!n) n = (ms_aba_node_t*)malloc(sizeof(*n));
    if (!n) return false;
    atomic_store(&n->next, ((qtag_ptr_t){ .ptr=NULL, .tag=0 }));
    n->val = v;

    for (;;) {
        qtag_ptr_t t  = qatomic_l(&q->tail);
        ms_aba_node_t *tp = (ms_aba_node_t*)t.ptr;
        qtag_ptr_t tn = atomic_load(&tp->next);

        qtag_ptr_t t_now = atomic_load(&q->tail);
        if (t.ptr == t_now.ptr && t.tag == t_now.tag) {
            if (tn.ptr == NULL) {
                qtag_ptr_t tn_new = { .ptr = n, .tag = tn.tag + 1 };
                if (qatomic_cas(&tp->next, &tn, tn_new)) {
                    qtag_ptr_t tail_new = { .ptr = n, .tag = t.tag + 1 };
                    (void)qatomic_cas(&q->tail, &t, tail_new); // best effort
                    return true;
                }
            } else {
                qtag_ptr_t tail_new = { .ptr = tn.ptr, .tag = t.tag + 1 };
                (void)qatomic_cas(&q->tail, &t, tail_new); }// help advance 
            }
    }
}

static inline bool queue_lf_aba_dequeue(queue_lf_aba *q, int *out) {
    for (;;) {
        qtag_ptr_t h= qatomic_l(&q->head);
        qtag_ptr_t t = qatomic_l(&q->tail);
        ms_aba_node_t *hp = (ms_aba_node_t*)h.ptr;
        qtag_ptr_t hn = atomic_load(&hp->next);

        qtag_ptr_t h_now = atomic_load(&q->head);
        if (h.ptr == h_now.ptr && h.tag == h_now.tag) {
            if (hn.ptr == NULL) {
                return false; // empty
            } 
            if (h.ptr == t.ptr && h.tag == t.tag) {
                qtag_ptr_t tail_new = {.ptr = hn.ptr, .tag = t.tag + 1};
                (void)qatomic_cas(&q->tail, &t, tail_new); // help
            } 
            else {
                ms_aba_node_t *hnp = (ms_aba_node_t*)hn.ptr;
                int val = hnp->val;
                qtag_ptr_t head_new = {.ptr = hn.ptr, .tag = h.tag + 1};
                if (qatomic_cas(&q->head, &h, head_new)) {
                    qrecycler_put(&q->rec, hp); // recycle old dummy
                    *out = val;
                    return true;
                }
            }
        }
    }
}
