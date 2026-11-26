#include <linux/module.h> // 内核模块基础头文件（module_init等）
#include <linux/sched/signal.h> // for_each_process 宏定义所在头文件
#include <linux/sched.h> // task_struct 结构体定义
MODULE_LICENSE("GPL"); // 声明模块许可证（必须，否则内核会警告）
// 定义 task_struct 指针，用于遍历进程链表
struct task_struct *p;
/**
* 模块加载函数（类似 main 函数）
* __init 表示该函数只在初始化阶段使用，之后可释放内存
*/
static int __init process_info_init(void)
{
printk("Start process_info module\n"); // printk：内核态输出函数（类似printf）
/**
* for_each_process 是内核提供的宏
* 本质：遍历全局进程链表（双向链表）
* 每次循环 p 指向一个 task_struct（即一个进程）
*/
for_each_process(p)
{
unsigned int state = READ_ONCE(p->__state);
/**
* 新内核中 task_struct 使用 __state 字段保存进程状态
* TASK_RUNNING 表示可运行态，对应值通常为 0
*/
if (state == TASK_RUNNING)
{
/**
* p->comm：进程名（长度限制 TASK_COMM_LEN=16）
* p->pid：进程ID
* state：进程状态（unsigned int 类型）
*/
printk("Process Name: %s | PID: %d | State: %u\n",
p->comm,
p->pid,
state);
}
}
return 0;
}
/**
* 模块卸载函数
* __exit 表示仅在卸载时调用
*/
static void __exit process_info_exit(void)
{
printk("Exit process_info module\n");
}
/**
* 指定模块入口和出口函数
* 相当于告诉内核：加载/卸载时调用哪个函数
*/
module_init(process_info_init);
module_exit(process_info_exit);
