#pragma once
#include <stdatomic.h>
#include <stdlib.h>
#include <stdbool.h>
#include "smr.h"

typedef struct node_s {
    struct node_s *next;
    int            val;
} node_t;

typedef struct {
    _Atomic(node_t*) top;   
} stack_lf_smr;

static inline stack_lf_smr *stack_lf_create(void) {
    stack_lf_smr *s = (stack_lf_smr*)calloc(1, sizeof(*s));
    atomic_store(&s->top, NULL);
    return s;
}

static inline bool stack_lf_push(stack_lf_smr *s, int v) {
    node_t *n = (node_t*)malloc(sizeof(*n));
    if (!n) return false;
    n->val = v;

    smr_start_op();                     // start epoch 
    node_t *old_top;
    do {
        old_top = atomic_load(&s->top); // load(stack)
        n->next = old_top;
    } while (!atomic_compare_exchange_strong(&s->top, &old_top, n)); 
    smr_end_op();                       // end epoch 
    return true;
}

// Pop — (From Lectures 13-15) pseudocode 
static inline bool stack_lf_pop(stack_lf_smr *s, int *out) {
    smr_start_op();
    node_t *old_top, *next;
    while (true) {
        old_top = atomic_load(&s->top); // load(stack)
        if (old_top == NULL) {          // empty
            smr_end_op();
            return false;
        }
        next = old_top->next;
        if (atomic_compare_exchange_strong(&s->top, &old_top, next)) {
            *out = old_top->val;
            smr_retire(old_top);        // Safe reclamation (page 30)
            smr_end_op();
            return true;
        }
    }
}
