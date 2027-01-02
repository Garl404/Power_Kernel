/* scheduler.c - 调度器实现（0.4.6）：轮转 + 优先级 + 时间片 */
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
};

static struct tcb tasks[MAX_TASKS];
static int current_task = 0;
static uint8_t stacks[MAX_TASKS][STACK_SIZE];

extern void switch_to(uint64_t *old_rsp, uint64_t new_rsp);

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
}

void scheduler_start(void) {
    /* 把当前（kmain）上下文注册为任务 0 = 空闲任务 */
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
    tcb_set_name(t, name);

    /* 布置内核栈：顶部依次是 entry + 6 个被调用者保存寄存器 */
    uint64_t *sp = (uint64_t *)((uint8_t *)stacks[i] + STACK_SIZE);
    *--sp = (uint64_t)entry;   /* 返回地址 */
    *--sp = 0;                 /* rbx */
    *--sp = 0;                 /* rbp */
    *--sp = 0;                 /* r12 */
    *--sp = 0;                 /* r13 */
    *--sp = 0;                 /* r14 */
    *--sp = 0;                 /* r15 */
    t->rsp = (uint64_t)sp;

    return i;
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
