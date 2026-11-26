#include <linux/module.h> // 内核模块基础头文件
#include <linux/ktime.h> // 提供 ktime_get_ns 等时间接口
#include <linux/timekeeping.h> // 提供 timespec64 结构和相关函数
MODULE_LICENSE("GPL"); // 声明模块许可证，否则内核会警告
#define NUM 100000 // 定义求和上限
// 求和函数：计算 1 到 num 的和
static long sum(int num)
{
int i;
long total = 0;
for (i = 1; i <= num; i++)
total += i;
// printk 是内核中的输出函数（类似 printf，但运行在内核态）
printk("The sum of 1 to %d is: %ld\n", num, total);
return total;
}
// 模块加载时执行的函数（入口函数）
static int __init sum_init(void)
{
// u64 是无符号 64 位整数（用于存储纳秒时间戳）
u64 start, end;
printk("Start sum_time module...\n");
// 直接获取纳秒时间戳（单调时间，适合测耗时）
start = ktime_get_ns();
sum(NUM);
end = ktime_get_ns();
// 直接相减即可得到耗时（无需处理秒/纳秒）
printk("Cost time of sum 1..%d: %llu ns\n", NUM, end - start);
return 0;
}
// 模块卸载时执行
static void __exit sum_exit(void)
{
printk("Exit sum_time module...\n");
}
// 注册入口和出口函数
module_init(sum_init);
module_exit(sum_exit);