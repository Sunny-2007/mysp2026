#ifndef THREADTOOL
#define THREADTOOL
#include "queue.h"
#include <setjmp.h>
#include <signal.h>

#define WORKER_MAX 16
#define TASK_MAX 16
#define JMP_ALRM 1
#define JMP_TSTP 2
#define JMP_JOIN 3
#define JMP_RETURN 4
#define JMP_INIT 5
#define JMP_START 6
struct tcb {
    int id;
    jmp_buf environment;
    int type;
    int arg;
    int i, x, y, z, num[11];
    int priority; // 0 代表高優先權 (High)，1 代表低優先權 (Low)
    int waiting_for;
    int return_value;
    int has_env; // 0 代表沒有 checkpoint，1 代表有 checkpoint
    int completed;
};

struct worker {
    int worker_id;
    int has_job;              // 0 代表空閒，1 代表忙碌
    struct tcb *current_task; // 指向當前正在執行的 tcb
    jmp_buf tmp_env;
};

// extern: 定義在別的檔案裡的變數
extern void assign_jmp_buf(jmp_buf *dest, jmp_buf *src);

extern int timeslice;
extern int num_worker;
extern jmp_buf sched_buf;
extern Queue ready_queue_high;
extern Queue ready_queue_low;
extern Queue waiting_queue;
extern struct tcb *CURRENT_TASK;
extern int CURRENT_WORKER_ID;
extern struct worker *workers[WORKER_MAX];
extern int task_completed[TASK_MAX];
extern int task_return_values[TASK_MAX];
extern sigset_t base_mask, tstp_mask, alrm_mask;

void sighandler(int signo);
void scheduler();
void put_task(struct tcb *t);
struct tcb *take_task();
void allocate_task();

// Signals are only unmasked and handled during worker_yield().

// INVARIANT: 任何巨集在 setjmp 回傳非 0 後都不得再執行程式碼，
// 因為其他 task 可能繼承這個 env，並預期進入下一輪worker迴圈。

// TODO:
#define tcb_create(_type, _id, _arg, _init_priority)                                               \
    do {                                                                                           \
        struct tcb *new_task = malloc(sizeof(struct tcb));                                         \
        new_task->id = _id;                                                                        \
        new_task->type = _type;                                                                    \
        new_task->arg = _arg;                                                                      \
        new_task->priority = _init_priority;                                                       \
        new_task->i = 0;                                                                           \
        new_task->x = 0;                                                                           \
        new_task->y = 0;                                                                           \
        new_task->z = 0;                                                                           \
        new_task->waiting_for = -1;                                                                \
        new_task->return_value = 0;                                                                \
        new_task->has_env = 0;                                                                     \
        new_task->completed = 0;                                                                   \
        if (new_task->priority == 0)                                                               \
            enqueue(&ready_queue_high, new_task);                                                  \
        else                                                                                       \
            enqueue(&ready_queue_low, new_task);                                                   \
    } while (0)

#define worker_create(_worker_id)                                                                  \
    do {                                                                                           \
        if (setjmp(sched_buf) == 0) {                                         \
            worker_main(_worker_id);                                                               \
        }                                                                                          \
    } while (0)

#define worker_init(_worker_id)                                                                    \
    do {                                                                                           \
        if (setjmp(workers[_worker_id]->tmp_env) == 0) {                                           \
            longjmp(sched_buf, JMP_INIT);                                                          \
        }                                                                                          \
    } while (0)

#define worker_return(_val)                                                                        \
    do {                                                                                           \
        task_completed[CURRENT_TASK->id] = 1;                                                      \
        task_return_values[CURRENT_TASK->id] = _val;                                               \
        CURRENT_TASK->completed = 1;                                                               \
        int n = waiting_queue.size;                                                                \
        for (int k = 0; k < n; ++k) {                                                              \
            struct tcb *t = dequeue(&waiting_queue);                                               \
            if (t->waiting_for == CURRENT_TASK->id) {                                              \
                put_task(t);                                                                       \
            } else {                                                                               \
                enqueue(&waiting_queue, t);                                                        \
            }                                                                                      \
        }                                                                                          \
        workers[CURRENT_WORKER_ID]->has_job = 0;                                                   \
        workers[CURRENT_WORKER_ID]->current_task = NULL;                                           \
        allocate_task();                                                                           \
        longjmp(sched_buf, JMP_RETURN);                                                            \
    } while (0)

#define worker_yield()                                                                             \
    do {                                                                                           \
        sigset_t old_mask;                                                                         \
        sigprocmask(SIG_UNBLOCK, &tstp_mask, &old_mask);                                           \
        sigprocmask(SIG_SETMASK, &old_mask, NULL);                                                 \
        sigprocmask(SIG_UNBLOCK, &alrm_mask, &old_mask);                                           \
        sigprocmask(SIG_SETMASK, &old_mask, NULL);                                                 \
    } while (0)

#define worker_join(_task_id)                                                                      \
    do {                                                                                           \
        if (task_completed[_task_id] == 1) {                                                       \
            break;                                                                                 \
        } else {                                                                                   \
            CURRENT_TASK->waiting_for = (_task_id);                                                \
            enqueue(&waiting_queue, CURRENT_TASK);                                                 \
            struct tcb *t = take_task();                                                           \
            if (t == NULL) {                                                                       \
                workers[CURRENT_WORKER_ID]->has_job = 0;                                           \
            }                                                                                      \
            workers[CURRENT_WORKER_ID]->current_task = t;                                          \
            longjmp(sched_buf, JMP_JOIN);                                                          \
        }                                                                                          \
    } while (0)
#endif // THREADTOOL
