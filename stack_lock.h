#pragma once
#include <pthread.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct sl_node {
    struct sl_node *next;
    int val;
} sl_node_t;

typedef struct StackLock {
    pthread_mutex_t mtx; // one mutex ONLY
    sl_node_t *top;
} StackLock;

static inline StackLock *sl_create(void) {
    StackLock *s = (StackLock*)calloc(1, sizeof(*s));
    pthread_mutex_init(&s->mtx, NULL);
    s->top = NULL;
    return s;
}

static inline bool sl_push(StackLock *s, int v) {
    sl_node_t *n = (sl_node_t*)malloc(sizeof(*n));
    if (!n) return false;
    n->val = v;
    pthread_mutex_lock(&s->mtx);
    n->next = s->top;
    s->top  = n;
    pthread_mutex_unlock(&s->mtx);
    return true;
}

static inline bool sl_pop(StackLock *s, int *out) {
    pthread_mutex_lock(&s->mtx);
    sl_node_t *n = s->top;
    if (!n) {pthread_mutex_unlock(&s->mtx); return false; }
    s->top = n->next;
    pthread_mutex_unlock(&s->mtx);
    *out = n->val;
    free(n);
    return true;
}
