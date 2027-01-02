/* scheduler.h - 调度器 + IPC（C 化，0.4.7） */
#ifndef POWER_SCHEDULER_H
#define POWER_SCHEDULER_H

#include <stdint.h>

#define TASK_FREE    0
#define TASK_READY   1
#define TASK_RUNNING 2
#define TASK_RECV    3
#define TASK_SLEEP   4

#define MSG_SIZE      64
#define MSG_QUEUE_LEN 8

void scheduler_init(void);
void scheduler_start(void);                    /* 注册当前上下文为空闲任务 */
int  task_create(void (*entry)(void), const char *name);
void scheduler_tick(void);                     /* 定时器每 tick：唤醒睡眠 + 调度 */
void schedule(void);

int  current_pid(void);
void task_exit(uint64_t status);
void task_sleep(uint64_t ticks);
int  ipc_send(int dest, const char *msg);
int  ipc_recv(char *buf);                      /* 阻塞，返回发送者 pid */

/* 用户态 */
void usermode_init(void);                      /* 设置 TSS + ltr */
int  task_create_user(void (*entry)(void), const char *name);
int  fork_user(void (*child_entry)(void), const char *name);  /* fork 子进程 */
int  clone_user(void (*entry)(void), const char *name, uint64_t stack);  /* 线程 */

/* 调试/诊断 */
void task_dump(void);                          /* 打印任务列表（shell 用） */

#endif /* POWER_SCHEDULER_H */
