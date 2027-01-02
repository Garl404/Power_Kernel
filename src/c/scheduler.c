/* scheduler.c - 调度器 + IPC 实现（0.4.7）：轮转 + 邮箱消息 + 阻塞/睡眠 */
#include <stdint.h>
#include "scheduler.h"

#define MAX_TASKS   32
#define STACK_SIZE  4096

struct tcb {
    uint64_t rsp;
    uint64_t entry;
    char     name[16];
    uint8_t  state;
    uint8_t  pid;
    uint8_t  priority;
    uint8_t  policy;
    uint64_t slice;
    /* 邮箱 */
    char     mailbox[MSG_QUEUE_LEN][MSG_SIZE];
    uint8_t  mail_from[MSG_QUEUE_LEN];
    uint8_t  mail_head;
    uint8_t  mail_tail;
    uint8_t  mail_count;
    /* 阻塞 */
    uint64_t sleep_until;      /* 0 = 未睡眠；>0 = 绝对唤醒 tick */
    uint64_t exit_status;
};

static struct tcb tasks[MAX_TASKS];
static int current_task = 0;
static uint8_t stacks[MAX_TASKS][STACK_SIZE];
static uint64_t ticks = 0;

extern void switch_to(uint64_t *old_rsp, uint64_t new_rsp);

static void copy_msg(char *dst, const char *src) {
    for (int i = 0; i < MSG_SIZE; i++) {
        dst[i] = src[i];
        if (src[i] == 0) {
            for (i++; i < MSG_SIZE; i++) dst[i] = 0;
            return;
        }
    }
}

static void tcb_set_name(struct tcb *t, const char *name) {
    int j;
    for (j = 0; j < 15 && name[j]; j++) {
        t->name[j] = name[j];
    }
    t->name[j] = 0;
}

void scheduler_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].state = TASK_FREE;
        tasks[i].pid = (uint8_t)i;
    }
    current_task = 0;
    ticks = 0;
}

void scheduler_start(void) {
    tasks[0].state = TASK_RUNNING;
    tasks[0].pid = 0;
    tasks[0].priority = 7;
    tasks[0].policy = 0;
    tasks[0].slice = 0;
    tcb_set_name(&tasks[0], "idle");
    current_task = 0;
}

int task_create(void (*entry)(void), const char *name) {
    int i;
    for (i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_FREE) {
            break;
        }
    }
    if (i == MAX_TASKS) {
        return -1;
    }

    struct tcb *t = &tasks[i];
    t->entry = (uint64_t)entry;
    t->state = TASK_READY;
    t->pid = (uint8_t)i;
    t->priority = 4;
    t->policy = 0;
    t->slice = 50;
    t->mail_head = 0;
    t->mail_tail = 0;
    t->mail_count = 0;
    t->sleep_until = 0;
    t->exit_status = 0;
    tcb_set_name(t, name);

    uint64_t *sp = (uint64_t *)((uint8_t *)stacks[i] + STACK_SIZE);
    *--sp = (uint64_t)entry;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    t->rsp = (uint64_t)sp;

    return i;
}

int current_pid(void) {
    return current_task;
}

void schedule(void) {
    int old = current_task;
    if (tasks[old].state == TASK_RUNNING) {
        tasks[old].state = TASK_READY;
    }

    int next = -1;
    for (int i = 1; i <= MAX_TASKS; i++) {
        int idx = (old + i) % MAX_TASKS;
        if (tasks[idx].state == TASK_READY) {
            next = idx;
            break;
        }
    }
    if (next == -1) {
        return;
    }

    current_task = next;
    tasks[next].state = TASK_RUNNING;

    if (old == next) {
        return;
    }

    switch_to(&tasks[old].rsp, tasks[next].rsp);
}

void scheduler_tick(void) {
    ticks++;
    /* 唤醒到期的睡眠任务 */
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_SLEEP && tasks[i].sleep_until <= ticks) {
            tasks[i].state = TASK_READY;
            tasks[i].sleep_until = 0;
        }
    }
    schedule();
}

void task_exit(uint64_t status) {
    tasks[current_task].state = TASK_FREE;
    tasks[current_task].exit_status = status;
    schedule();
    __builtin_unreachable();
}

void task_sleep(uint64_t duration) {
    tasks[current_task].state = TASK_SLEEP;
    tasks[current_task].sleep_until = ticks + duration;
    schedule();
}

/* ---- IPC ---- */
int ipc_send(int dest, const char *msg) {
    if (dest < 0 || dest >= MAX_TASKS || tasks[dest].state == TASK_FREE) {
        return -1;
    }
    struct tcb *t = &tasks[dest];
    if (t->mail_count >= MSG_QUEUE_LEN) {
        return -1;
    }
    copy_msg(t->mailbox[t->mail_tail], msg);
    t->mail_from[t->mail_tail] = (uint8_t)current_task;
    t->mail_tail = (uint8_t)((t->mail_tail + 1) % MSG_QUEUE_LEN);
    t->mail_count++;
    if (t->state == TASK_RECV) {
        t->state = TASK_READY;   /* 唤醒接收者 */
    }
    return 0;
}

int ipc_recv(char *buf) {
    struct tcb *t = &tasks[current_task];
    for (;;) {
        if (t->mail_count > 0) {
            int sender = t->mail_from[t->mail_head];
            for (int i = 0; i < MSG_SIZE; i++) {
                buf[i] = t->mailbox[t->mail_head][i];
            }
            t->mail_head = (uint8_t)((t->mail_head + 1) % MSG_QUEUE_LEN);
            t->mail_count--;
            return sender;
        }
        /* 无消息，阻塞 */
        t->state = TASK_RECV;
        schedule();
    }
}
