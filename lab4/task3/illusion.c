#include <stdio.h>
#include <unistd.h>
int main() {
int local_var = 0;
printf("进程PID: %d\n", getpid());
printf("变量 local_var 的虚拟地址: %p\n", (void*)&local_var);
while(1) {
local_var++;
printf("local_var 的值: %d\n", local_var);
sleep(2);
}
return 0;
}