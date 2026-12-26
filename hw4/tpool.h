/*
 * tpool.h - Shisa's Ramen Shop (SP 2026 HW4)
 *
 * You MAY define struct tpool, add your own types, and add more #include
 * lines (e.g. <pthread.h>). You MUST NOT change the signatures of the four
 * API functions below.
 *
 * Only pthread (pthread_mutex_t / pthread_cond_t) and the standard C library
 * are needed. Do not keep mutable pool state in global or static variables
 * (C6): every pool must own and manage its own state, and several pools may
 * be alive at the same time.
 */
#ifndef HW4_TPOOL_H
#define HW4_TPOOL_H

#include "kitchen.h"
#include <pthread.h>
#include <stdbool.h>
/*
 * TODO: Define any helper types you need. A suggested design uses an
 * order queue (main thread -> frontend) and a job queue (frontend ->
 * workers); other organizations are allowed as long as every requirement
 * holds. With that design you might need, for example:
 *   - an entry of the order queue
 *   - a job of the job queue
 *   - per-order / per-bowl bookkeeping
 */

/*
 * The pool's state. Only the declaration is given here; define the full
 * struct tpool yourself, either in this file or in tpool.c. Typical members
 * include:
 *   - the frontend thread and the worker threads
 *   - mutex(es) and condition variable(s)
 *   - your queues (e.g. an order queue and a job queue)
 *   - whatever you use to track outstanding work, so tpool_synchronize()
 *     knows when every covered order has been served
 *   - a flag telling the threads to shut down
 */

#define COOK_NOODLE 1
#define CUT_TOPPING 2
#define BREW_SOUP 3
#define SERVE 4

typedef struct { int o, i, n, s, t; } arg_t;

typedef struct order_queue_node {
    Order *od;
    struct order_queue_node *next;
} OrderQueueNode;

typedef struct {
    OrderQueueNode *head;
    OrderQueueNode *tail;
    int size;
} OrderQueue;

typedef struct{
    Noodle  noodles;     // 每碗一份
    Topping toppings;    // 每碗一份
    bool noodles_check;
    bool toppings_check;
    bool claimed;
}Checklist;

typedef struct {
    Order   *order;    
    Soup     soup;        // 一張 order 一份
    int soup_check;
    int bowls_left;
    Checklist* checker;
} order_ctx_t;

typedef struct job {
    order_ctx_t *ctx;
    int type;
    int bowl_id;
} Job;

typedef struct job_queue_node {
    Job *jb;
    struct job_queue_node *next;
} JobQueueNode;

typedef struct {
    JobQueueNode *head;
    JobQueueNode *tail;
    int size;
} JobQueue;

void queue_init_order(OrderQueue *q);
void enqueue_order(OrderQueue *q, Order *o);
Order *dequeue_order(OrderQueue *q);

void queue_init_job(JobQueue *q);
void enqueue_job(JobQueue *q, Job *jb);
Job *dequeue_job(JobQueue *q);

typedef struct tpool{
    int shutdown; // 0:working; 1: shutdown
    int orders_left;
    int num_threads;
    pthread_t frontend;
    pthread_t* worker;
    pthread_mutex_t lock;
    pthread_cond_t worker_cond;
    pthread_cond_t frontend_cond;
    pthread_cond_t sync_cond;
    OrderQueue order_queue;
    JobQueue job_queue;
}Tpool;

/* Create 1 frontend thread and num_threads worker threads (1..32). */

void* worker(void* tp);

void* frontend(void* tp);
struct tpool *tpool_init(int num_threads);

/*
 * Submit an order without waiting for any cooking or for a free worker (R8).
 * Brief lock contention or memory allocation is fine.
 */
void tpool_order(struct tpool *pool, Order *order);

/* Block until every order accepted before this call is fully served. */
void tpool_synchronize(struct tpool *pool);

/*
 * Before returning, make sure every thread of the pool has terminated, its
 * thread resources have been reclaimed, and everything the pool allocated
 * has been released (R12).
 */
void tpool_destroy(struct tpool *pool);

#endif /* HW4_TPOOL_H */
