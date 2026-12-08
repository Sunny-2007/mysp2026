#include "threadtools.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signal.h>
#include <unistd.h>

struct tcb *take_task(void) {
    if(ready_queue_high.head != NULL) return dequeue(&ready_queue_high);
    if(ready_queue_low.head != NULL) return dequeue(&ready_queue_low);
    return NULL;
}

void allocate_task() {
    // printf("here!!\n");
    for(int i = 0; i < num_worker; ++i) {
        if(workers[i]->has_job) continue;
        else {
            // printf("worker %d is available\n", i);
            struct tcb *t = take_task();
            if(t == NULL) {
                // printf("no tasks\n");
                break;
            }
            // printf("Allocating job to worker %d...\n", i);
            workers[i]->current_task = t;
            workers[i]->has_job = 1;
        }
    }
    return;
}
void put_task(struct tcb* t) {
    // printf("enqueue task %d...\n", t->id);
    if(t->priority == 0) enqueue(&ready_queue_high, t); // high
    else enqueue(&ready_queue_low, t);
    return;
}

void assign_jmp_buf(jmp_buf *dest, jmp_buf *src) {
    // usage: assign_jmp_buf(&dest, &src);
    // If src is NULL, dest will be set to all zeros.
    // otherwise, dest will be set to the value of src.
    if (dest == NULL) {
        fprintf(stderr, "Error: NULL pointer passed to assign_jmp_buf\n");
        exit(EXIT_FAILURE);
    }
    if (src == NULL) {
        memset(dest, 0, sizeof(jmp_buf));
    } else {
        memcpy(dest, src, sizeof(jmp_buf));
    }
}

/*
 * Print out the signal you received.
 * If SIGALRM is received, reset the alarm here.
 * After handling a scheduling signal, hand control back to the scheduler.
 */
void sighandler(int signo) {
    // TODO:
    if (signo == SIGALRM) {
        printf("Caught SIGALRM\n");
        alarm(timeslice);
        longjmp(sched_buf, JMP_ALRM);
    } else if (signo == SIGTSTP) {
        printf("Caught SIGTSTP\n");
        struct tcb* t = workers[CURRENT_WORKER_ID]->current_task;
        t->priority = !t->priority;
        put_task(t);
        struct tcb* new_task = take_task();
        if(new_task == NULL) workers[CURRENT_WORKER_ID]->has_job = 0;
        workers[CURRENT_WORKER_ID]->current_task = new_task;
        longjmp(sched_buf, JMP_TSTP);      
    }
}

/*
 * Prior to calling this function, both SIGTSTP and SIGALRM should be blocked.
 */
void scheduler() {
    // TODO:
    switch (setjmp(sched_buf))
    {
    case 0:
        allocate_task();
        break;
    default:
        break;
    }
    // printf("CURRENT_WORKER_ID = %d\n", CURRENT_WORKER_ID);
    for(int k = 1; k <= num_worker; ++k) {
        int id = (CURRENT_WORKER_ID+k) % num_worker;
        // printf("id = %d\n", id);
        if(workers[id]->current_task != NULL) {
            CURRENT_WORKER_ID = id;
            CURRENT_TASK = workers[id]->current_task;
            // printf("task type %d\n", CURRENT_TASK->type);
            longjmp(workers[id]->tmp_env, JMP_START);
        }
    }
    printf("All tasks have completed. Exiting program.\n");
    exit(0);
}
