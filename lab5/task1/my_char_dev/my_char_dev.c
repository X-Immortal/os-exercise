#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h> // 包含 copy_to_user, copy_from_user

#define DEVICE_NAME "xieyixuan"
#define BUF_LEN 1024       // 内核缓冲区大小

MODULE_LICENSE("GPL");

// 全局变量
static int major_num;           // 主设备号
static char kernel_buffer[BUF_LEN]; // 内核空间的缓冲区
static int msg_size;            // 缓冲区中当前数据的长度

// --- 文件操作回调函数 ---

// 1. 打开设备
static int device_open(struct inode *inode, struct file *file) {
    printk(KERN_INFO "xieyixuan: 设备已打开\n");
    return 0;
}

// 2. 关闭设备
static int device_release(struct inode *inode, struct file *file) {
    printk(KERN_INFO "xieyixuan: 设备已关闭\n");
    return 0;
}

// 3. 读设备 (内核 -> 用户)
static ssize_t device_read(struct file *filp, char __user *buffer, size_t length, loff_t *offset) {
    int bytes_read = 0;

    // 如果偏移量已经超过了数据长度，说明读完了
    if (*offset >= msg_size) {
        return 0;
    }

    // 调整读取长度，防止越界
    if (length > msg_size - *offset) {
        length = msg_size - *offset;
    }

    // 关键：将数据从内核空间复制到用户空间
    // copy_to_user(用户态地址, 内核态地址, 长度)
    if (copy_to_user(buffer, kernel_buffer + *offset, length) != 0) {
        return -EFAULT;
    }

    // 更新偏移量和已读取字节数
    *offset += length;
    bytes_read = length;

    printk(KERN_INFO "xieyixuan: 读取了 %d 字节\n", bytes_read);
    return bytes_read;
}

// 4. 写设备 (用户 -> 内核)
static ssize_t device_write(struct file *filp, const char __user *buffer, size_t length, loff_t *offset) {
    // 防止缓冲区溢出
    if (length > BUF_LEN - 1) {
        length = BUF_LEN - 1;
    }

    // 关键：将数据从用户空间复制到内核空间
    // copy_from_user(内核态地址, 用户态地址, 长度)
    if (copy_from_user(kernel_buffer, buffer, length) != 0) {
        return -EFAULT;
    }

    kernel_buffer[length] = '\0'; // 确保字符串结束符
    msg_size = length;            // 记录数据长度
    
    printk(KERN_INFO "xieyixuan: 写入了 %zu 字节: %s\n", length, kernel_buffer);
    return length;
}

// 5. 定义文件操作结构体 (fops)
// 这是一个函数指针集合，告诉内核当用户执行 open/read/write 时调用哪些函数
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .release = device_release,
    .read = device_read,
    .write = device_write,
};

// --- 初始化与退出 ---

static int __init mydev_init(void) {
    // 注册字符设备，0 表示让系统自动分配主设备号
    major_num = register_chrdev(0, DEVICE_NAME, &fops);

    if (major_num < 0) {
        printk(KERN_ALERT "xieyixuan: 注册失败，错误码 %d\n", major_num);
        return major_num;
    }

    printk(KERN_INFO "xieyixuan: 注册成功，主设备号是 %d\n", major_num);
    printk(KERN_INFO "xieyixuan: 请运行命令创建节点: sudo mknod /dev/%s c %d 0\n", DEVICE_NAME, major_num);
    
    // 初始化缓冲区
    memset(kernel_buffer, 0, BUF_LEN);
    return 0;
}

static void __exit mydev_exit(void) {
    // 注销设备
    unregister_chrdev(major_num, DEVICE_NAME);
    printk(KERN_INFO "xieyixuan: 模块已卸载\n");
}

module_init(mydev_init);
module_exit(mydev_exit);