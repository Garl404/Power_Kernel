/* scheduler.c - 调度器 + IPC 实现（0.4.7）：轮转 + 邮箱消息 + 阻塞/睡眠 */
#include <stdint.h>
#include "scheduler.h"
#include "vga.h"
#include "serial.h"
#include "vmm.h"

#define MAX_TASKS   32
#define STACK_SIZE  4096

#define MAX_PRIO     8      /* 优先级级数（0 最高） */
#define DEFAULT_PRIO 4
#define BASE_SLICE   10     /* 最高优先级的时间片（tick） */

#define SCHED_NORMAL 0
#define SCHED_FIFO   1
#define SCHED_RR     2

struct tcb {
    uint64_t rsp;
    uint64_t entry;
    char     name[16];
    uint8_t  state;
    uint8_t  pid;
    uint8_t  priority;
    uint8_t  policy;
    uint64_t slice;
    uint64_t cr3;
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

struct tss {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist[7];
    uint32_t reserved2;
    uint32_t reserved3;
    uint16_t reserved4;
    uint16_t iomap_base;
} __attribute__((packed));

static struct tss tss;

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
    tasks[0].cr3 = vmm_current();   /* 空闲任务用当前（内核）地址空间 */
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
    t->cr3 = vmm_current();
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

static int find_next(int old) {
    for (int prio = 0; prio < MAX_PRIO; prio++) {
        for (int i = 1; i <= MAX_TASKS; i++) {
            int idx = (old + i) % MAX_TASKS;
            if (tasks[idx].state == TASK_READY && tasks[idx].priority == prio) {
                return idx;
            }
        }
    }
    return -1;
}

static int has_higher_ready(void) {
    int prio = tasks[current_task].priority;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_READY && tasks[i].priority < prio) {
            return 1;
        }
    }
    return 0;
}

static void sched_demote(void) {
    struct tcb *t = &tasks[current_task];
    if (t->policy == SCHED_NORMAL && t->priority < MAX_PRIO - 1) {
        t->priority++;
    }
    t->slice = (uint64_t)(t->priority + 1) * BASE_SLICE;
}

static void sched_promote(void) {
    struct tcb *t = &tasks[current_task];
    if (t->policy == SCHED_NORMAL && t->priority > 0) {
        t->priority--;
    }
    t->slice = (uint64_t)(t->priority + 1) * BASE_SLICE;
}

void schedule(void) {
    int old = current_task;
    if (tasks[old].state == TASK_RUNNING) {
        tasks[old].state = TASK_READY;
    }

    int next = find_next(old);
    if (next == -1) {
        return;
    }

    current_task = next;
    tasks[next].state = TASK_RUNNING;
    tss.rsp0 = (uint64_t)((uint8_t *)stacks[next] + STACK_SIZE);

    if (old == next) {
        return;
    }

    if (tasks[old].cr3 != tasks[next].cr3) {
        vmm_switch(tasks[next].cr3);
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
    /* 时间片递减；到期降级（CPU 密集） */
    struct tcb *t = &tasks[current_task];
    if (t->slice > 0) {
        t->slice--;
    }
    if (t->slice == 0) {
        sched_demote();
        schedule();
    } else if (has_higher_ready()) {
        schedule();
    }
}

void task_exit(uint64_t status) {
    tasks[current_task].state = TASK_FREE;
    tasks[current_task].exit_status = status;
    schedule();
    __builtin_unreachable();
}

void task_sleep(uint64_t duration) {
    sched_promote();                       /* 阻塞 → 升级（I/O 密集） */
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
        sched_promote();                 /* 阻塞 → 升级（I/O 密集） */
        t->state = TASK_RECV;
        schedule();
    }
}

/* ---- 用户态（ring 3）---- */
#define TSS_SEL        0x28
#define USER_DATA_SEL  0x18
#define USER_CODE_SEL  0x20
#define USER_STACK_TOP 0xE00000    /* 用户栈（在恒等映射 [0,16MiB) 内，用户可访问） */
#define CHILD_STACK_TOP 0xF00000   /* fork 子进程的用户栈 */

extern uint8_t  tss_desc[];
extern void     enter_user(void);

void usermode_init(void) {
    uint8_t *d = (uint8_t *)tss_desc;
    uint64_t base = (uint64_t)&tss;
    d[2] = (uint8_t)(base & 0xFF);
    d[3] = (uint8_t)((base >> 8) & 0xFF);
    d[4] = (uint8_t)((base >> 16) & 0xFF);
    d[7] = (uint8_t)((base >> 24) & 0xFF);
    *(uint32_t *)(d + 8) = (uint32_t)(base >> 32);
    __asm__ volatile ("ltr %w0" : : "r"((uint16_t)TSS_SEL) : "memory");
}

static int create_user_task(void (*entry)(void), const char *name, uint64_t cr3, uint64_t user_stack) {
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
    t->cr3 = cr3;
    t->mail_head = 0;
    t->mail_tail = 0;
    t->mail_count = 0;
    t->sleep_until = 0;
    t->exit_status = 0;
    tcb_set_name(t, name);

    uint64_t *sp = (uint64_t *)((uint8_t *)stacks[i] + STACK_SIZE);
    *--sp = (uint64_t)(USER_DATA_SEL | 3);
    *--sp = user_stack;
    *--sp = 0x202;
    *--sp = (uint64_t)(USER_CODE_SEL | 3);
    *--sp = (uint64_t)entry;
    *--sp = (uint64_t)enter_user;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    *--sp = 0;
    t->rsp = (uint64_t)sp;

    return i;
}

int task_create_user(void (*entry)(void), const char *name) {
    return create_user_task(entry, name, vmm_current(), USER_STACK_TOP);
}

int fork_user(void (*child_entry)(void), const char *name) {
    uint64_t new_cr3 = vmm_new_space();
    if (new_cr3 == 0) {
        return -1;
    }
    return create_user_task(child_entry, name, new_cr3, CHILD_STACK_TOP);
}

int clone_user(void (*entry)(void), const char *name, uint64_t stack) {
    return create_user_task(entry, name, vmm_current(), stack);
}

static void put_dec(uint64_t v) {
    char buf[20];
    int i = 19;
    buf[i--] = 0;
    if (v == 0) {
        buf[i--] = '0';
    }
    while (v > 0) {
        buf[i--] = (char)('0' + (v % 10));
        v /= 10;
    }
    vga_puts(&buf[i + 1]);
    serial_puts(&buf[i + 1]);
}

void task_dump(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_FREE) {
            continue;
        }
        const char *st;
        switch (tasks[i].state) {
        case TASK_READY:   st = "ready";   break;
        case TASK_RUNNING: st = "run";     break;
        case TASK_RECV:    st = "recv";    break;
        case TASK_SLEEP:   st = "sleep";   break;
        default:           st = "?";       break;
        }
        put_dec(tasks[i].pid);
        vga_puts(" "); serial_puts(" ");
        vga_puts(st); serial_puts(st);
        vga_puts(" "); serial_puts(" ");
        put_dec(tasks[i].priority);
        vga_puts(" "); serial_puts(" ");
        vga_puts(tasks[i].name); serial_puts(tasks[i].name);
        vga_puts("\n"); serial_puts("\n");
    }
}
