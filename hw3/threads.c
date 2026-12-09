#include "threadtools.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
// Tasks must explicitly call worker_return(val), worker_yield(), or
// worker_join(task_id). No natural returns allowed.

void worker_main(int worker_id) {
    // worker init
    worker_init(worker_id);
    while (1) {
        // worker got task id, task type, task args
        if (CURRENT_TASK->type == 1) {
            // Fibonacci
            CURRENT_TASK->i++;
            if (CURRENT_TASK->i <= 2) {
                CURRENT_TASK->x = CURRENT_TASK->y = 1;
            } else {
                /* We don't need to save tmp, so it's safe to declare it
                 * locally. */
                int tmp = CURRENT_TASK->y;
                CURRENT_TASK->y = CURRENT_TASK->x + CURRENT_TASK->y;
                CURRENT_TASK->x = tmp;
            }
            printf("[Worker %d]Task %d (Fibonacci): f(%d) = %d\n",
                   CURRENT_WORKER_ID, CURRENT_TASK->id, CURRENT_TASK->i,
                   CURRENT_TASK->y);
            sleep(1);
            if (CURRENT_TASK->i == CURRENT_TASK->arg) {
                worker_return(CURRENT_TASK->y);
            } else {
                worker_yield();
            }
        } else if (CURRENT_TASK->type == 2) {
            // Factorial
            // TODO:
            CURRENT_TASK->i++;
            if (CURRENT_TASK->i == 1) {
                CURRENT_TASK->x = 1;
            } else {
                CURRENT_TASK->x = CURRENT_TASK->x * CURRENT_TASK->i;
            }
            printf("[Worker %d]Task %d (Factorial): %d! = %d\n",
                   CURRENT_WORKER_ID, CURRENT_TASK->id, CURRENT_TASK->i,
                   CURRENT_TASK->x);
            sleep(1);
            if (CURRENT_TASK->i == CURRENT_TASK->arg) {
                worker_return(CURRENT_TASK->x);
            } else {
                worker_yield();
            }
        } else if (CURRENT_TASK->type == 3) {
            // Find nth prime
            // TODO:
            // x: number has been iterated
            // printf("here!!!\n");
            CURRENT_TASK->i++;
            if (CURRENT_TASK->i == 1) {
                CURRENT_TASK->x = 2;
            } else {
                while (1) {
                    CURRENT_TASK->x++;
                    int is_prime = 1;
                    for (int i = 2; i < CURRENT_TASK->x; ++i) {
                        if (CURRENT_TASK->x % i == 0) {
                            is_prime = 0;
                            break;
                        }
                    }
                    if (is_prime)
                        break;
                }
            }
            printf("[Worker %d]Task %d (Prime): Found #%d -> %d\n",
                   CURRENT_WORKER_ID, CURRENT_TASK->id, CURRENT_TASK->i,
                   CURRENT_TASK->x);
            sleep(1);
            if (CURRENT_TASK->i == CURRENT_TASK->arg) {
                worker_return(CURRENT_TASK->x);
            } else {
                worker_yield();
            }
        } else if (CURRENT_TASK->type == 4) {
            // Adder
            // TODO:
            int a = CURRENT_TASK->arg >> 16;  
            int b = CURRENT_TASK->arg & 0xFFFF;
            if(CURRENT_TASK->i == 0) {
                CURRENT_TASK->i++;
                printf("[Worker %d]Task %d (Adder): Waiting for target#%d value...\n",
                    CURRENT_WORKER_ID, CURRENT_TASK->id, a);
                worker_join(a);
            }   
            if(CURRENT_TASK->i == 1) {
                CURRENT_TASK->i++;
                printf("[Worker %d]Task %d (Adder): Waiting for target#%d value...\n",
                    CURRENT_WORKER_ID, CURRENT_TASK->id, b);
                worker_join(b);
            }
            int sum = task_return_values[a] + task_return_values[b];
            printf("[Worker %d]Task %d (Adder): target#%d + target#%d = %d\n", CURRENT_WORKER_ID, CURRENT_TASK->id, a, b, sum);
            sleep(1);     
            worker_return(sum);
        } else {
            fprintf(stderr, "Error: Unknown task type %d.\n",
                    CURRENT_TASK->type);
            worker_return(-1);
        }
    }
}