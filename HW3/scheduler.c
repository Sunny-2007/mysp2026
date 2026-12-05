#include "threadtools.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signal.h>
#include <unistd.h>

static struct tcb *take_task(void) {
    if(ready_queue_high.head != NULL) return dequeue(&ready_queue_high);
    if(ready_queue_low.head != NULL) return dequeue(&ready_queue_high);
    return NULL;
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

    } else if (signo == SIGTSTP) {
        printf("Caught SIGTSTP\n");
    }
}

/*
 * Prior to calling this function, both SIGTSTP and SIGALRM should be blocked.
 */
void scheduler() {
    // TODO:
    int id = 0;
    while(1) {
        int worker_busy = 0;
        for(int i = 0; i < num_worker; ++i) {
            struct tcb *t = take();
            if(t == NULL) break;
            workers[i]->current_task = t;
            workers[i]->has_job = 1;
            CURRENT_TASK = t;
            CURRENT_WORKER_ID = workers[i]->worker_id;
        }
        if(worker_busy == 0) {
            printf("All tasks have completed. Exiting program.\n");
            return;
        }
    }
}
