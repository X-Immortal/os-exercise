#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
int main() {
// 获取系统页大小，通常为 4096 字节
size_t ps = sysconf(_SC_PAGESIZE);
// 申请一页匿名私有映射内存
// NULL: 让内核自动选择映射地址
// ps: 映射长度为一页
// PROT_READ | PROT_WRITE: 可读可写
// MAP_PRIVATE | MAP_ANONYMOUS: 私有匿名映射，不对应任何文件
char *data = mmap(NULL, ps, PROT_READ | PROT_WRITE,
MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
if (data == MAP_FAILED) {
perror("mmap");
return 1;
}
printf("PID: %d\n", getpid());
printf("变量虚拟地址: %p\n", (void *)data);
printf("先去另一个终端查一次 pagemap，然后按回车...\n");
getchar();
// 对这页内存执行一次写操作，触发实际页分配/建立映射
*(volatile char *)data = 1;
// 写入后再次检查 pagemap，观察映射变化
printf("现在再去查一次 pagemap，然后按回车结束...\n");
getchar();
// 释放之前用 mmap 申请的一页内存
munmap(data, ps);
return 0;
}