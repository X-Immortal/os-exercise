#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#define MB (1024 * 1024)
int main() {
printf("PID: %d\n", getpid());
printf("阶段1: 准备申请 500MB 内存... (等待 20 秒)\n");
sleep(20);
char *ptr = (char *)malloc(500 * MB);
printf("阶段2: 已经 malloc 500MB 虚拟内存，但未写入... (等待 10 秒)\n");
sleep(10);
printf("阶段3: 开始每 100ms 写入 1MB 数据...\n");
for (int i = 0; i < 500; i++) {
memset(ptr + i * MB, 1, MB);
usleep(100000); // 100ms
}
printf("阶段4: 写入完成... (等待 10 秒)\n");
sleep(10);
free(ptr);
return 0;
}