/* scheduler.h - 调度器（C 化，0.4.6） */
#ifndef POWER_SCHEDULER_H
#define POWER_SCHEDULER_H

#define TASK_FREE    0
#define TASK_READY   1
#define TASK_RUNNING 2

void scheduler_init(void);
void scheduler_start(void);                    /* 把当前 kmain 上下文注册为空闲任务 */
int  task_create(void (*entry)(void), const char *name);
void schedule(void);

#endif /* POWER_SCHEDULER_H */
