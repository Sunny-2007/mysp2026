/*
 * tpool.c - Shisa's Ramen Shop (SP 2026 HW4)
 *
 * Implement the thread pool described in the spec.
 * Read the Requirements (R1-R12) and Implementation Constraints (C1-C8)
 * carefully before you start.
 *
 * This starter only compiles: tpool_init() returns NULL and the other three
 * functions abort(). Replace every function body below.
 */
#include "tpool.h"
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

/* Incomplete starter. Define struct tpool and implement all four APIs. */

/*
 * TODO: Frontend thread.
 * Splits each order into jobs (one soup job per order, one noodle job and
 * one topping job per bowl) and hands them to the workers. It never calls a
 * kitchen function. A suggested design: the frontend takes orders from an
 * order queue and pushes jobs into a job queue. Other organizations are
 * allowed as long as every requirement holds.
 */

/*
 * TODO: Worker threads.
 * Repeatedly take a job (e.g. from the job queue) and run it. The worker that
 * completes the last missing ingredient of a bowl makes sure the bowl gets
 * served. Idle threads must sleep on a condition variable (C4), and a
 * worker never blocks waiting for soup (C5).
 */


void queue_init_order(OrderQueue *q) {
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
}

void enqueue_order(OrderQueue *q, Order *o) {
    OrderQueueNode *node = malloc(sizeof(OrderQueueNode));
    node->od = o;
    node->next = NULL;
    if (q->tail == NULL) {
        q->head = node;
        q->tail = node;
    } else {
        q->tail->next = node;
        q->tail = node;
    }
    q->size++;
}

Order *dequeue_order(OrderQueue *q) {
    if (q->head == NULL) return NULL;
    OrderQueueNode *temp = q->head;
    Order *od = temp->od;
    q->head = q->head->next;
    if (q->head == NULL) {
        q->tail = NULL;
    }
    free(temp);
    q->size--;
    return od;
}

void queue_init_job(JobQueue *q) {
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
}

void enqueue_job(JobQueue *q, Job *j) {
    JobQueueNode *node = malloc(sizeof(JobQueueNode));
    node->jb = j;
    node->next = NULL;
    if (q->tail == NULL) {
        q->head = node;
        q->tail = node;
    } else {
        q->tail->next = node;
        q->tail = node;
    }
    q->size++;
}

Job *dequeue_job(JobQueue *q) {
    if (q->head == NULL) return NULL;
    JobQueueNode *temp = q->head;
    Job *jb = temp->jb;
    q->head = q->head->next;
    if (q->head == NULL) {
        q->tail = NULL;
    }
    free(temp);
    q->size--;
    return jb;
}

void* worker(void* _tp){
    struct tpool* tp = (struct tpool*) _tp;
    while(true) {
        pthread_mutex_lock(&tp->lock);
        while(!tp->job_queue.size && !tp->shutdown) {
            pthread_cond_wait(&tp->worker_cond, &tp->lock);
        }
        if(!tp->job_queue.size) { //shutdown
            pthread_mutex_unlock(&tp->lock);
            return NULL;
        }
        Job* jb = dequeue_job(&tp->job_queue);
        pthread_mutex_unlock(&tp->lock);
        if (jb->type == BREW_SOUP) {
            Soup sp = brew_soup(jb->ctx->order);
            pthread_mutex_lock(&tp->lock);
            jb->ctx->soup = sp;
            jb->ctx->soup_check = 1; 
            for(int i = 0; i < jb->ctx->order->num_bowls; ++i) {
                if(jb->ctx->checker[i].noodles_check && jb->ctx->checker[i].toppings_check &&  jb->ctx->soup_check && !jb->ctx->checker[i].claimed) {
                    jb->ctx->checker[i].claimed = 1;
                    Job* serve_jb = (Job*)malloc(sizeof(Job));
                    serve_jb->bowl_id = i;
                    serve_jb->type = SERVE;
                    serve_jb->ctx = jb->ctx;
                    enqueue_job(&tp->job_queue, serve_jb);
                }      
            }
            pthread_cond_broadcast(&tp->worker_cond);
            pthread_mutex_unlock(&tp->lock);
        }
        else if(jb->type == SERVE) { 
            serve(jb->ctx->order, jb->bowl_id, jb->ctx->checker[jb->bowl_id].noodles, jb->ctx->soup, jb->ctx->checker[jb->bowl_id].toppings);
            pthread_mutex_lock(&tp->lock);
            // todo 1 
            jb->ctx->bowls_left--;
            if(jb->ctx->bowls_left == 0) {
                //cond
                tp->orders_left--;
                free(jb->ctx->checker);
                free(jb->ctx);
                if(tp->orders_left == 0) {
                    pthread_cond_signal(&tp->sync_cond);
                }
            }
            pthread_mutex_unlock(&tp->lock);
        }
        else {
            if (jb->type == COOK_NOODLE) {
                Noodle noo = cook_noodle(jb->ctx->order, jb->bowl_id);
                pthread_mutex_lock(&tp->lock);
                jb->ctx->checker[jb->bowl_id].noodles = noo;
                jb->ctx->checker[jb->bowl_id].noodles_check = 1;
            }
            else{ // CUT_TOPPING
                Topping topp = cut_topping(jb->ctx->order, jb->bowl_id);
                pthread_mutex_lock(&tp->lock);
                jb->ctx->checker[jb->bowl_id].toppings = topp;
                jb->ctx->checker[jb->bowl_id].toppings_check = 1;
            }
            if( jb->ctx->checker[jb->bowl_id].noodles_check && jb->ctx->checker[jb->bowl_id].toppings_check &&  jb->ctx->soup_check && !jb->ctx->checker[jb->bowl_id].claimed) {
                jb->ctx->checker[jb->bowl_id].claimed = 1;
                Job* serve_jb = (Job*)malloc(sizeof(Job));
                serve_jb->bowl_id = jb->bowl_id;
                serve_jb->type = SERVE;
                serve_jb->ctx = jb->ctx;
                enqueue_job(&tp->job_queue, serve_jb);
                pthread_cond_broadcast(&tp->worker_cond);
            }
            pthread_mutex_unlock(&tp->lock);
        }
        free(jb);
    }
}

void* frontend(void* _tp){
    struct tpool* tp = (struct tpool*) _tp;
    while(true) {
        pthread_mutex_lock(&tp->lock);
        while(!tp->order_queue.size && !tp->shutdown) {
            pthread_cond_wait(&tp->frontend_cond, &tp->lock);
        }
        if(!tp->order_queue.size) { //shutdown
            pthread_mutex_unlock(&tp->lock);
            return NULL;
        }
        Order* od = dequeue_order(&tp->order_queue);
        pthread_mutex_unlock(&tp->lock);
        order_ctx_t* octx = (order_ctx_t*)malloc(sizeof(order_ctx_t));
        int bowls = od->num_bowls;
        octx->bowls_left = bowls;
        octx->soup = 0;
        octx->soup_check = 0;
        octx->checker = (Checklist*)calloc(bowls, sizeof(Checklist));
        octx->order = od;
        pthread_mutex_lock(&tp->lock);
        for(int i = 0; i <= 2 * bowls; ++i) {
            Job* jb = (Job*)malloc(sizeof(Job));
            jb->ctx = octx;
            if(i == 0) {
                jb->type = BREW_SOUP;
                jb->bowl_id = -1;
            } else {
                if (i % 2) {
                    jb->type = COOK_NOODLE;
                }
                else {
                    jb->type = CUT_TOPPING;
                }
                jb->bowl_id = (i-1)/2;
            
            }
            enqueue_job(&tp->job_queue, jb);
        }
        pthread_cond_broadcast(&tp->worker_cond);
        pthread_mutex_unlock(&tp->lock);
    }
}
struct tpool *tpool_init(int num_threads)
{
    /*
     * TODO: Allocate and initialize the pool, then create exactly
     * 1 frontend thread and num_threads worker threads (C1).
     */
    // (void)num_threads;
    struct tpool* tp = (struct tpool*)malloc(sizeof(struct tpool));
    tp->worker = (pthread_t*)malloc(sizeof(pthread_t)*num_threads);
    tp->orders_left = 0;
    tp->shutdown = 0;
    tp->num_threads = num_threads;
    pthread_cond_init(&tp->frontend_cond, NULL);
    pthread_cond_init(&tp->worker_cond, NULL);
    pthread_cond_init(&tp->sync_cond, NULL);
    pthread_mutex_init(&tp->lock, NULL);
    queue_init_order(&tp->order_queue);
    queue_init_job(&tp->job_queue);
    pthread_create(&tp->frontend, NULL, frontend, (void*) tp);
    for(int i = 0; i < num_threads; ++i) {
        pthread_create(&tp->worker[i], NULL, worker, (void*) tp);
    }
    return tp;
}

void tpool_order(struct tpool *pool, Order *order)
{
    /*
     * TODO: Hand the order to the frontend (R8). Do not wait for any
     * cooking or for a free worker; brief lock contention or memory
     * allocation is fine.
     * The pool only borrows the order: never free or modify it (C8).
     */
    pthread_mutex_lock(&pool->lock);
    pool->orders_left++;
    enqueue_order(&pool->order_queue, order);
    pthread_cond_signal(&pool->frontend_cond);
    pthread_mutex_unlock(&pool->lock);
    return;
}

void tpool_synchronize(struct tpool *pool)
{
    /*
     * TODO: Block until every order accepted by this pool before this call
     * has been fully served (R9, R10). After it returns, the pool must not
     * touch those orders again (R11).
     * Remember: empty queues do not mean every order has been served.
     */
    // condi fully served
    pthread_mutex_lock(&pool->lock);
    while(pool->orders_left) {
        pthread_cond_wait(&pool->sync_cond, &pool->lock);
    }
    pthread_mutex_unlock(&pool->lock);
    return;
}

void tpool_destroy(struct tpool *pool)
{
    /*
     * TODO: Stop the pool. Before returning, make sure every thread of
     * this pool has terminated and its thread resources have been reclaimed
     * (joining is one common way), and that every resource the pool
     * allocated, including the pool itself, has been released (R12, C7).
     */
    pthread_mutex_lock(&pool->lock);
    pool->shutdown = 1;
    pthread_mutex_unlock(&pool->lock);
    pthread_cond_broadcast(&pool->frontend_cond);
    pthread_cond_broadcast(&pool->worker_cond);
    pthread_join(pool->frontend, NULL);
    for(int i = 0; i < pool->num_threads; ++i) {
        pthread_join(pool->worker[i], NULL);
    }
    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->frontend_cond);
    pthread_cond_destroy(&pool->worker_cond);
    pthread_cond_destroy(&pool->sync_cond);
    free(pool->worker);
    free(pool);
    return;
}
