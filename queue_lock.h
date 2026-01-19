#pragma once
#include <pthread.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct Q_Node {
    struct Q_Node *next;
    int value;
} Q_Node;

typedef struct QueueLock {
    pthread_mutex_t lock;    
    Q_Node *head;          
    Q_Node *tail;          
} QueueLock;

static inline QueueLock *ql_create(void) {
    QueueLock *q = (QueueLock *)calloc(1, sizeof(QueueLock));
    if (!q) return NULL; // Just being cautious
    pthread_mutex_init(&q->lock, NULL);
    Q_Node *dummy = (Q_Node *)calloc(1, sizeof(Q_Node));
    if (!dummy) {
        free(q);
        return NULL;
    }
    q->head = dummy;
    q->tail = dummy;
    return q;
}
static inline bool ql_enqueue(QueueLock *q, int val) {
    Q_Node *n_node = (Q_Node *)malloc(sizeof(Q_Node));
    if (!n_node) return false;  
    n_node->value = val;
    n_node->next = NULL;
    pthread_mutex_lock(&q->lock);
    q->tail->next = n_node;
    q->tail = n_node;
    pthread_mutex_unlock(&q->lock);
    return true;
}

static inline bool ql_dequeue(QueueLock *q, int *out_val) {
    pthread_mutex_lock(&q->lock);
    Q_Node *f_node = q->head->next;
    if (!f_node) {
        pthread_mutex_unlock(&q->lock);
        return false; // queue is empty
    }
    *out_val = f_node->value;
    Q_Node *old_dummy = q->head;
    q->head = f_node;
    pthread_mutex_unlock(&q->lock);
    free(old_dummy); // clean up old dummy node
    return true;
}
