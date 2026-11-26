#include <linux/init.h> // 包含模块初始化和清理宏
#include <linux/module.h> // 包含加载模块所需的函数和符号定义
#include <linux/kernel.h> // 包含内核常用函数，如 printk
// 许可证声明，必须有，否则会报内核污染警告
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("A Simple Hello World Module");
// 模块加载函数
static int __init hello_init(void) {
 // printk 是内核态的打印函数，日志会输出到内核环形缓冲区
 printk(KERN_INFO "Hello Module: 模块已加载！\n");
 return 0; // 返回 0 表示加载成功
}
// 模块卸载函数
static void __exit hello_exit(void) {
 printk(KERN_INFO "Hello Module: 模块已卸载，再见！\n");
}
// 注册入口和出口
module_init(hello_init);
module_exit(hello_exit);