#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>    // fork(), sleep(), read()
#include <sys/types.h> // pid_t 类型定义
#include <sys/wait.h>  // waitpid()
#include <time.h>

int main() {
  // 定义多个子进程的 PID（进程标识符）
  pid_t pid_cpu, pid_sleep, pid_io, pid_zombie;
  printf("=== 操作系统进程状态转换实验 ===\n");
  // 获取当前进程（父进程）的 PID
  pid_t parent_pid = getpid(); // 系统调用：获取进程ID
  printf("父进程 PID: %d\n\n", parent_pid);
  // ===============================
  // 1. CPU 密集型进程
  // ===============================
  if ((pid_cpu = fork()) == 0) // 系统调用：创建子进程
  {
    // fork 返回 0 表示当前在子进程中执行
    double x = 1.0;
    // 无限循环，占用 CPU
    while (1)
    {
      x = x * 1.000001; // 持续计算 → 始终处于 R 状态
    }
  }
  // ===============================
  // 2. Sleep 进程
  // ===============================
  if ((pid_sleep = fork()) == 0)
  {
    while (1)
    {
      sleep(1); // 系统调用：进入睡眠 → S 状态（等待定时器）
    }
  }
  // ===============================
  // 3. I/O 阻塞进程
  // ===============================
  if ((pid_io = fork()) == 0)
  {
    char buf[10];
    // 系统调用：从标准输入读取数据
    // 如果没有输入 → 阻塞 → S 状态
    read(STDIN_FILENO, buf, 10);
    // 一旦读取成功，进程会继续执行然后退出

    time_t start = time(NULL);
    while (time(NULL) - start < 5); // R 状态，持续占用 CPU 10 秒
    exit(0);
  }
  // ===============================
  // 4. 僵尸进程
  // ===============================
  if ((pid_zombie = fork()) == 0) {
    exit(0); // 系统调用：子进程立即退出
             // 父进程没有调用 wait() → 形成僵尸进程（Z 状态）
  }
  // 父进程打印所有子进程 PID
  printf("CPU进程 PID: %d\n", pid_cpu);
  printf("Sleep进程 PID: %d\n", pid_sleep);
  printf("IO进程 PID: %d\n", pid_io);
  printf("Zombie进程 PID: %d\n\n", pid_zombie);
  printf("请在另一个终端执行：\n");
  // 提示用户使用 watch + ps 观察进程状态
  printf("watch -n 1 \"ps -o pid,ppid,stat,comm -p %d,%d,%d,%d,%d\"\n",
         parent_pid, pid_cpu, pid_sleep, pid_io, pid_zombie);

  // sleep(15);

  // int status;
  // while (waitpid(pid_io, &status, WNOHANG) != pid_io);
  // while (waitpid(pid_zombie, &status, WNOHANG) != pid_zombie);

  // 父进程保持运行（否则子进程会被 init 收养）
  while (1) {
    sleep(10); // 系统调用：降低 CPU 占用
  }
  
  return 0;
}