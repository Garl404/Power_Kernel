# 变更日志

本文件记录 Power Kernel 的所有重要变更。

格式遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，
本项目遵循[语义化版本](https://semver.org/lang/zh-CN/)。

## [0.5.2] - 2027-01-02

性能优化：**MLFQ 调度器**（优先级 + 时间片 + 升降级）。

### 新增

- 优先级调度：8 级（0 最高），`find_next` 按优先级选最高、同级轮转
- 时间片：随优先级降低而增大（`(优先级+1)×10` tick），到期降级
- MLFQ 升降级：CPU 密集任务（用完时间片）降级，阻塞任务（recv/sleep）升级
- `tasks` 命令显示优先级；`spin` 命令创建忙等任务（降级演示）

### 修复

- `switch_to` 缺 `sti`（上一轮调试时移除未加回），纯忙等任务关中断饿死全系统

### 变更

- 版本号 0.5.1 → 0.5.2

## [0.5.1] - 2027-01-02

性能优化：**slab 内核堆**。

### 新增

- slab 分配器（`src/c/slab.c` / `slab.h`）：8 个对象缓存（16..2048 字节），
  小对象 O(1) 分配/释放
- 替换原来的首次适配自由链表（O(n) 扫描）

### 变更

- `kmalloc` / `kfree` 委托给 slab
- 版本号 0.5.0 → 0.5.1

## [0.5.0] - 2027-01-02

开始性能优化：**buddy 物理页分配器**。

### 新增

- buddy 分配器（`src/c/buddy.c` / `buddy.h`）：阶 0-11，分裂/合并，
  O(1)/O(log n) 页分配
- 替换原来的位图 PMM（每次分配都线性扫描全部页）

### 变更

- `pmm_alloc` / `pmm_free` / `pmm_free_count` 委托给 buddy
- 版本号 0.4.11 → 0.5.0

## [0.4.11] - 2027-01-02

C 内核补齐 **线程（clone）+ ELF（exec）**，阶段 12「移植到 C」核心完成。

### 新增

- `clone`（`SYS_CLONE` + `clone_user`）：创建共享地址空间的线程（独立栈）
- `exec`（`SYS_EXEC` + `elf_exec`）：解析 ELF64 头、加载 PT_LOAD 段、在入口创建用户任务
- 内嵌最小 ELF64 可执行文件（`src/c/elf.asm`，打印 "elf"）

### 修复

- `scheduler_start` 没给空闲任务（task 0）设置 `cr3`，导致切回空闲任务时
  `vmm_switch(0)` 把 CR3 设成 0、页表失效、三重故障

### 变更

- 版本号 0.4.10 → 0.4.11

## [0.4.10] - 2027-01-02

C 内核接入**进程模型（fork）+ 每进程地址空间**。

### 新增

- 最小 VMM（`src/c/vmm.c` / `vmm.h`）：`vmm_new_space`（新建 PML4，复制内核映射）、
  `vmm_switch`（切 CR3）
- 每任务 CR3（TCB 新增 `cr3` 字段），调度时切换地址空间
- `fork`（`SYS_FORK` + `fork_user`）：创建独立地址空间的子进程（独立用户栈）
- 用户态 fork 演示：父进程打印 `parent`、子进程打印 `child`

### 修复

- TSS 的 RSP0 在任务创建时就被设置成新任务的栈，导致父进程后续系统调用
  用错内核栈、子进程崩溃；改为在 `schedule()` 切换任务时更新 RSP0

### 变更

- 版本号 0.4.9 → 0.4.10

## [0.4.9] - 2027-01-02

C 内核接入交互式 **shell**。

### 新增

- C 版 shell（`src/c/shell.c`）：键盘收命令、执行 help / about / version /
  clear / echo / tasks
- 键盘改为行缓冲（`interrupt.c`）：回车时整行经 IPC 发给 shell，支持退格
- `task_dump`（`scheduler.c`）：打印任务列表（pid / 状态 / 名称）

### 修复

- `SERVER_PID` / `CLIENT_PID` 常量与新的任务顺序不符（client 把消息发给了 shell）
- 移除定时器每秒打点（干扰 shell 显示）

### 变更

- 版本号 0.4.8 → 0.4.9

## [0.4.8] - 2027-01-02

C 内核接入**用户态（ring 3）**：第一次在 ring 3 跑代码并走系统调用。

### 新增

- GDT 新增用户代码/数据段（DPL3）与 TSS 描述符
- 64 位 TSS（RSP0）+ `ltr`；`task_create_user` 构造 iretq 帧切换到 ring 3
- `enter_user` iretq 蹦床（`switch.asm`）
- 用户态代码 `src/c/user.asm`（`.user` 段，链接到低地址）：SYS_WRITE + SYS_EXIT

### 修复

- 恒等映射的下级页表（pdpt_low / pd_low）缺用户位，导致 ring 3 无法访问
  用户代码/栈（补上 user 位）

### 变更

- 版本号 0.4.7 → 0.4.8

## [0.4.7] - 2027-01-02

C 内核接入 **IPC（消息传递）+ 系统调用（int 0x80）**。

### 新增

- **IPC**（在 `scheduler.c` 中）：每任务邮箱（8 × 64 字节），`ipc_send`（唤醒阻塞
  接收者）/ `ipc_recv`（无消息时阻塞）
- **系统调用**（`src/c/syscall.c` + `syscall.asm`）：`int 0x80` 门（DPL3），
  支持 exit / write / send / recv / getpid / sleep / yield
- 任务阻塞态：`TASK_RECV`、`TASK_SLEEP`；`task_exit` / `task_sleep`
- 定时器 `scheduler_tick`：唤醒到期睡眠任务 + 调度

### 修复

- `SYS_RECV` 处理器读错寄存器（缓冲区在 rdi，却读了 rsi）

### 变更

- 版本号 0.4.6 → 0.4.7

## [0.4.6] - 2027-01-02

C 内核接入调度器：**任务 + 轮转调度**。

### 新增

- C 版调度器（`src/c/scheduler.c` / `scheduler.h`）：TCB、`task_create`、
  `schedule`（轮转）、空闲任务注册
- 汇编上下文切换（`src/c/switch.asm`）：`switch_to` 保存/恢复 rbx/rbp/r12-r15
- 定时器每次 tick 调用 `schedule()` 抢占，3 任务 A/B/C 轮转打印

### 修复

- `switch_to` 缺 `sti`：新任务首次进入时 IF=0（关中断），定时器无法抢占、
  单任务独占 CPU
- 任务创建在 `scheduler_start` 之前，导致任务 A 占了空闲槽位被覆盖

### 变更

- 版本号 0.4.5 → 0.4.6

## [0.4.5] - 2027-01-02

C 内核接入内存管理：**PMM（物理页）+ 内核堆**。

### 新增

- C 版内存管理（`src/c/memory.c` / `memory.h`）：
  - **PMM**：位图物理页分配器，解析 Multiboot 内存映射（mmap）找可用区域，
    钳到内核之上避免分配出内核本身
  - **内核堆**：固定区域上的首次适配自由链表（`kmalloc` / `kfree`）
- `boot.asm` 保存 Multiboot magic + info 指针，供内存管理器使用

### 修复

- 页表清零用了 7 张表的大小（7168 dword），但只有 5 张表，多清零的 8 KiB
  把 `mb_magic` / `mb_info` 覆盖成 0，导致 `memory_init` 读无效指针崩溃

### 变更

- 版本号 0.4.4 → 0.4.5

## [0.4.4] - 2027-01-02

C 内核接入中断：**IDT / PIC / PIT**。

### 新增

- C 版中断驱动（`src/c/interrupt.c` / `interrupt.h`）：IDT 256 项、PIC 重映射到
  32-47、PIT 100Hz
- 汇编中断桩（`src/c/int.asm`）：IRQ 桩保存寄存器 → 调 C `c_isr_handler` → 恢复 → iretq
- 定时器中断（每秒打点）+ 键盘中断（scancode→ASCII 回显）

### 变更

- 版本号 0.4.3 → 0.4.4

## [0.4.3] - 2027-01-01

第一个用 C 重写的子系统：**VGA + 串口驱动**。

### 新增

- C 版 VGA 文本模式驱动（`src/c/vga.c` / `vga.h`）：清屏、滚动、换行/退格、
  颜色、`vga_puts` 字符串输出
- C 版串口驱动（`src/c/serial.c` / `serial.h`）：COM1（0x3F8）初始化 + 轮询输出
- 构建脚本支持多 .c 文件编译（`-Isrc/c` 头文件路径）

### 变更

- 版本号 0.4.2 → 0.4.3

## [0.4.2] - 2027-01-01

C 内核升级为**高半区**，与现有 kernel.asm 架构对齐。

### 新增

- C 内核（`src/c/`）跑在高半区：虚拟 `0xFFFFFFFF80000000`、物理 `0x200000`，
  boot 段（`0x100000`）用 4 级分页做恒等映射 + 高半区映射后跳入 C
- 链接方式改为 ELF + `llvm-objcopy -O binary`（VMA 高半区 / LMA 物理），
  解决 lld 二进制输出对高半区 VMA 的支持问题

### 变更

- 版本号 0.4.1 → 0.4.2

## [0.4.1] - 2027-01-01

开始**阶段 12「移植到 C」**：搭通了 NASM + clang + ld 的 C 化编译管线。

### 新增

- 最小 C 内核（`src/c/`）：`boot.asm`（Multiboot + 长模式 + 恒等分页）+ `kmain.c`
  （freestanding C 入口，写 VGA）+ `linker.ld`（扁平二进制链接脚本）
- 用 a.out kludge 输出扁平二进制，QEMU `-kernel` 直接启动，C 代码在长模式下跑通
- 构建脚本：`build_c.bat` / `build_c.sh`（`nasm -f elf64` + `clang -ffreestanding`
  + `ld.lld`）

### 变更

- 版本号 0.4.0 → 0.4.1

## [0.4.0] - 2026-11-15

阶段 4「调度器」完成：调度器从最初的固定轮转，升级为「优先级 + 时间片 + 多级反馈
队列（MLFQ）+ 实时策略（RR/FIFO）」的完整调度器。

### 新增

- **优先级调度**：8 级优先级（0 最高），`find_next` 按优先级从高到低扫描，同一优先级
  内轮转
- **时间片**：每任务独立 quantum（`TCB_SLICE` = `(优先级+1)×10` tick），到期让出 CPU
- **多级反馈队列（MLFQ）**：
  - 用完时间片的 CPU 密集任务降级（优先级 +1）
  - 阻塞（recv / sleep / wait / yield）的 I/O 密集任务升级（优先级 -1）
- **实时策略**：
  - `FIFO`：固定优先级，不降级、不让出（运行至阻塞或被更高优先级任务抢占）
  - `RR`：固定优先级，不降级、同级轮转
  - 实时任务不参与 MLFQ 升降级
- 新系统调用：`SYS_NICE`（12，设置优先级）、`SYS_SCHED`（13，设置调度策略）
- 精确睡眠：睡眠改为**绝对唤醒时间**（`tick_count + 时长`），不再每 tick 递减计数，
  消除累积漂移
- 新增 shell 命令：`nice <0-7>`、`policy <0-2>`、`sched`、`spin`、`fifo`、`sleeptest`
- `tasks` 命令新增优先级列与策略列（`N` = normal / `F` = fifo / `R` = rr）

### 变更

- TCB 结构扩展：新增 `TCB_PRIORITY`、`TCB_POLICY`、`TCB_SLICE` 字段，
  `TCB_SIZE` 592 → 608
- `init`（空闲任务，hlt 循环）固定为最低优先级 7，避免饿死低优先级任务
- `fork` / `clone` 的子任务继承父任务的优先级与调度策略

### 修复

- `switch_to` 缺少 `sti`：纯忙等任务（通过 `ret` 直接进入入口、不经中断帧）会带着
  关中断运行，导致定时器不再触发、饿死所有其它任务；已在 `ret` 前补 `sti`

## [0.3.1] - 2026-11-15

### 变更

- 开机自检从 6 行测试信息合并为 1 行摘要（`[ok] self-tests passed`）

### 移除

- 本地 wiki 页面（`wiki/`）与 wiki 预览服务器（`wiki_server.py`）

## [0.3.0] - 2026-10-18

阶段 3「用户态与进程」完成。

### 新增

- 用户态（ring 3）任务：64 位 TSS（含 RSP0）、用户代码/数据段 GDT 描述符
- ring 3 → ring 0 → ring 3 的特权级切换（DPL-3 的 `int 0x80` 门）
- 进程模型：`fork` / `exit` / `wait`，含父子关系跟踪、退出状态、僵尸回收
- 每进程独立地址空间：各自独立的 PML4 与 CR3；`fork` 复制用户页、共享内核映射
- `exec`：替换进程镜像（新地址空间 + 新用户栈 + 跳转入口）
- ELF64 加载器：解析 ELF 头并加载 PT_LOAD 段到新地址空间
- `clone`：创建共享地址空间的线程，在新用户栈上运行 ring-3 入口
- 孤儿收养：退出进程的用户页被回收；孤儿子进程归 init 收养
- 新增 shell 命令：`uptime`、`cpu`、`reboot`、`cls`

### 修复

- `kprint_hex` 打印非零值总是输出 0（循环移位用的 `rdx` 被 `kputc` 破坏）
- 用户页表项是 supervisor-only，导致 ring-3 无法访问（现在中间页表也设用户位）
- 每任务内核栈（RSP0）：fork 出的子进程系统调用不再破坏父进程的保存上下文

## [0.2.0] - 2026-10-18

阶段 2「虚拟内存」完成。

### 新增

- 高半区内核（虚拟地址 -2 GiB，物理加载 2 MiB）
- 4 级页表（PML4/PDPT/PD/PT），2 MiB 大页
- 物理内存直接映射（1 GiB → 0xFFFF800000000000）
- 虚拟内存管理器：map / unmap / 新建地址空间 / CR3 切换
- 按需分页（页错误处理器中的惰性分配）
- 写时复制（CR0.WP + 页复制 + 重映射，带 TLB 失效）
- buddy 物理页分配器（阶 0-12，分裂/合并）
- slab 内核堆（8 个对象大小缓存的 kmalloc/kfree）
- mmap / munmap / mprotect

### 变更

- banner 简化为 `Power Kernel <版本>` + `x86_64 microkernel`
- 版本号采用 `0.x`（beta），直到 API 稳定
- `help` 变为带说明的逐条命令列表
- `tasks` 显示可读的状态名
- VGA 硬件光标跟随软件光标

### 修复

- `pmm_free_pages` 返回错误的空闲页计数
- VMM 路径中缺失 CR0.WP、缺失 invlpg、寄存器破坏等 bug
- VGA 颜色字节未初始化（黑底黑字）
- `vga_set_cursor` 破坏 `al`，导致键盘输入损坏
- 移除自动 ping 的客户端任务（开机不再刷屏）

## [0.1.0] - 2026-10-18

阶段 0「基础内核」完成。

### 新增

- Multiboot1 引导入口，32 位到 64 位长模式切换
- 64 位 GDT、256 项 IDT、PIC 重映射、PIT 定时器（100 Hz）
- 恒等映射的 1 GiB 地址空间（2 MiB 页）
- 物理内存管理器（位图，基于 Multiboot 内存映射）
- 内核堆（bump 分配器）
- 抢占式轮转调度器
- 消息传递 IPC（send / recv / reply），每任务邮箱
- 系统调用接口（`int 0x80`）
- VGA 与串口（COM1）控制台
- PS/2 键盘驱动与交互式 shell
- 构建系统：Makefile、build.sh、build.bat、GRUB ISO 支持

[0.1.0]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.1.0
[0.2.0]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.2.0
[0.3.0]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.3.0
[0.3.1]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.3.1
[0.4.0]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.0
[0.4.1]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.1
[0.4.2]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.2
[0.4.3]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.3
[0.4.4]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.4
[0.4.5]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.5
[0.4.6]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.6
[0.4.7]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.7
[0.4.8]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.8
[0.4.9]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.9
[0.4.10]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.10
[0.4.11]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.4.11
[0.5.0]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.5.0
[0.5.1]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.5.1
[0.5.2]: https://github.com/Garl404/Power_Kernel/releases/tag/v0.5.2
