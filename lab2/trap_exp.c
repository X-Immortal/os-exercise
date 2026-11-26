#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>
void segv_handler(int signum) {
printf("\n[�� 保护性异常触发] 收到信号 %d (SIGSEGV)\n", signum);
printf("原因：进程访问了被禁止访问的内存页。\n");
printf("操作系统处理：向当前进程发送异常信号，阻止非法访存继续发生。\n");
exit(1);
}
int main() {
// 还记得吗，这个是注册信号处理函数，接收到SIGSEGV信号时，调用对应handler处理
signal(SIGSEGV, segv_handler);
//sysconf 函数：用于获取系统配置参数的函数。sysconf(_SC_PAGESIZE) 则是一个用于获取系统页面大小的系统调用。
long pagesize = sysconf(_SC_PAGESIZE);
// 申请一页内存；疑问：mmap这个系统调用是什么含义？每一个参数是什么意思？
char *p = mmap(NULL, pagesize,
PROT_READ | PROT_WRITE,
MAP_PRIVATE | MAP_ANONYMOUS,
-1, 0);
if (p == MAP_FAILED) {
perror("mmap failed");
return 1;
}
// 先正常写入，证明这页原本可访问
p[0] = 'A';
printf("程序正在运行，先正常访问内存：p[0] = %c\n", p[0]);
// 把这页改成完全不可访问
if (mprotect(p, pagesize, PROT_NONE) != 0) {
perror("mprotect failed");
return 1;
}
printf("准备执行危险操作：访问一页被 PROT_NONE 保护的内存\n");
// 这一步会自然触发异常
volatile char x = p[0];
// 一般不会执行到这里
printf("读到的值是: %c\n", x);
return 0;
}
