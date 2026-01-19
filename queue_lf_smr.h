#pragma once
#include <stdatomic.h>
#include <stdlib.h>
#include <stdbool.h>
#include "smr.h"

typedef struct qnode_s {
    _Atomic(struct qnode_s*) next;
    int val;
} qnode_t;

typedef struct {
    _Atomic(qnode_t*) head;
    _Atomic(qnode_t*) tail;
} queue_lf_smr;

static inline queue_lf_smr *queue_lf_create(void) {
    queue_lf_smr *q = (queue_lf_smr*)calloc(1, sizeof(*q));
    qnode_t *dummy = (qnode_t*)calloc(1, sizeof(*dummy)); // sentinel node
    atomic_store(&dummy->next, NULL);
    atomic_store(&q->head, dummy);
    atomic_store(&q->tail, dummy);
    return q;
}

// Enqueue directly from slide 13-15 pseudocode
static inline bool queue_lf_enqueue(queue_lf_smr *q, int v) {
    qnode_t *n = (qnode_t*)malloc(sizeof(*n));
    if (!n) return false;
    n->val = v;
    atomic_store(&n->next, NULL);

    smr_start_op();
    while (true) {
        qnode_t *t  = atomic_load(&q->tail);
        qnode_t *tn = atomic_load(&t->next);
        if (t == atomic_load(&q->tail)) {          // check tail
            if (tn == NULL) {
                if (atomic_compare_exchange_strong(&t->next, &tn, n)) {
                    atomic_compare_exchange_strong(&q->tail, &t, n); // movie tail
                    smr_end_op();
                    return true;
                }
            } 
            else {
                atomic_compare_exchange_strong(&q->tail, &t, tn); }
        }
    }
}

// dequeue follows slide 13-15 pseudocode 
static inline bool queue_lf_dequeue(queue_lf_smr *q, int *out) {
    smr_start_op();
    while (true) {
        qnode_t *h  = atomic_load(&q->head);
        qnode_t *t  = atomic_load(&q->tail);
        qnode_t *hn = atomic_load(&h->next);
        if (h == atomic_load(&q->head)) {          // validate head
            if (h == t) {
                if (hn == NULL) { smr_end_op(); return false; } // Empty
                atomic_compare_exchange_strong(&q->tail, &t, hn); // Help
            } else {
                int val = hn->val;
                if (atomic_compare_exchange_strong(&q->head, &h, hn)) {
                    *out = val;
                    smr_retire(h);                 // Retire old dummy (page 30)
                    smr_end_op();
                    return true; }
            }
        }
    }
}
