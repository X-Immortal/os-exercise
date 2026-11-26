#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <sys/time.h>
// 使用 volatile 关键字，防止编译器优化掉这个循环累加的变量
volatile unsigned long long counter = 0;
// 模拟中断服务程序 (Interrupt Service Routine, ISR)
void timer_isr(int signum) {
// 当时钟中断发生时，操作系统会强制暂停 main 函数中的死循环，跳到这里执行
printf("\n[⚠️ 中断发生!] 操作系统捕获到时钟中断 (信号 %d)。\n", signum);
printf("CPU 暂时放下主程序，当前主程序的计算进度 counter = %llu\n", counter);
printf("中断处理完毕，即将恢复主程序的上下文...\n\n");
}
int main() {
printf("=== 操作系统时钟中断机制体验 ===\n");
// 1. 注册“中断处理函数”：告诉OS，收到 SIGALRM 信号时执行 timer_isr
signal(SIGALRM, timer_isr);
// 2. 配置硬件定时器：设置每隔 2 秒钟触发一次时钟中断
struct itimerval timer;
timer.it_value.tv_sec = 2; // 首次触发时间（秒）
timer.it_value.tv_usec = 0; // 首次触发时间（微秒）
timer.it_interval.tv_sec = 2; // 之后每次触发的间隔时间（秒）
timer.it_interval.tv_usec = 0; // 之后每次触发的间隔时间（微秒）
setitimer(ITIMER_REAL, &timer, NULL); // 启动定时器
printf("主程序开始进入死循环进行纯数学计算，没有 printf 语句...\n");
// 3. 模拟一个正在运行的用户进程
while(1) {
counter++; // 不断累加
// 注意：这里完全没有打印语句，也没有 sleep。
// 如果没有中断机制，屏幕上将永远不会有任何输出，程序会死死占用 CPU。
}
return 0;
}
