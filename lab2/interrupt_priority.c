#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

// 低优先级中断处理函数 (ISR - Low)
void low_priority_isr(int signum)
{
  printf("\n[⬇️ 低优先级中断 (SIGUSR1)] 触发！开始处理...\n");
  // 模拟一段耗时的中断处理过程
  for (int i = 1; i <= 5; i++)
  {
    printf(" [低优先级] 处理中... 进度 %d/5\n", i);
    sleep(5);
  }
  printf("[⬇️ 低优先级中断 (SIGUSR1)] 处理完毕！返回主程序。\n\n");
}
// 高优先级中断处理函数 (ISR - High)
void high_priority_isr(int signum)
{
  printf("\n[⬆️ 高优先级中断 (SIGUSR2)] 🚀 触发！开始处理...\n");
  // 模拟一段耗时的中断处理过程
  for (int i = 1; i <= 5; i++)
  {
    printf(" [高优先级] 🚀 处理中... 进度 %d/5\n", i);
    sleep(5);
  }
  printf("[⬆️ 高优先级中断 (SIGUSR2)] 🚀 处理完毕！\n\n");
}
// 中优先级中断处理函数 (ISR - Middle)
void middle_priority_isr(int signum)
{
  printf("\n[️==>中优先级中断 (SIGUSR3) ] 🚀 触发！开始处理...\n");
  // 模拟一段耗时的中断处理过程
  for (int i = 1; i <= 5; i++)
  {
    printf(" [中优先级] 🚀 处理中... 进度 %d/5\n", i);
    printf("Name: Yixuan Xie\n");
    printf("  ID: 241250027\n");
    sleep(5);
  }
  printf("[️==>中优先级中断 (SIGUSR3)] 🚀 处理完毕！\n\n");
}
int main()
{
  printf("=== 操作系统中断优先级与嵌套实验 ===\n");
  printf("当前进程 PID: %d\n", getpid());
  printf("请在另一个终端使用 kill 命令向本进程发送信号进行测试。\n\n");
  struct sigaction sa_low, sa_high, sa_middle;
  // ---------------------------------------------------
  // 1. 配置低优先级中断 (SIGUSR1)
  // ---------------------------------------------------
  sa_low.sa_handler = low_priority_isr;
  sa_low.sa_flags = 0;
  // 【关键点】低优先级执行时，掩码为空，意味着它不屏蔽任何其他信号，可以被抢占！
  sigemptyset(&sa_low.sa_mask);
  sigaction(SIGUSR1, &sa_low, NULL);
  // ---------------------------------------------------
  // 2. 配置高优先级中断 (SIGUSR2)
  // ---------------------------------------------------
  sa_high.sa_handler = high_priority_isr;
  sa_high.sa_flags = 0;
  sigemptyset(&sa_high.sa_mask);
  // 【关键点】高优先级执行时，将其掩码加入 SIGUSR1。
  // 意味着它在执行期间，如果来了低优先级中断，OS 会将其挂起(阻塞)，直到高优先级执行完毕！
  sigaddset(&sa_high.sa_mask, SIGUSR1);
  sigaddset(&sa_high.sa_mask, SIGRTMIN);
  sigaction(SIGUSR2, &sa_high, NULL);
  // ---------------------------------------------------
  // 3. 配置中优先级中断 (SIGUSR3)
  // ---------------------------------------------------
  sa_middle.sa_handler = middle_priority_isr;
  sa_high.sa_flags = 0;
  sigemptyset(&sa_middle.sa_mask);
  sigaddset(&sa_middle.sa_mask, SIGUSR1);
  sigaction(SIGRTMIN, &sa_middle, NULL);
  printf("等待中断发生 (无任何输出表示主程序正在空闲运行)...\n");
  // 主程序死循环，模拟 CPU 正在执行普通的用户任务
  while (1)
  {
    // 使用 pause() 让进程挂起等待信号，避免死循环 100% 占用 CPU
    pause();
  }
  return 0;
}