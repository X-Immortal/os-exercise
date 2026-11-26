/*
 * virt_block_dev.c
 *
 * 实验一：虚拟设备数据产生与阻塞读取
 *
 * 实验目标：
 * 1. 注册字符设备 /dev/virt_block_dev
 * 2. 由内核线程周期性产生数据
 * 3. 用户程序通过 read() 阻塞读取数据
 * 4. 当新数据到达时，驱动唤醒阻塞读进程
 *
 */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/slab.h>

#define DEVICE_NAME "virt_block_dev"
#define CLASS_NAME  "virt_block_class"
#define BUF_SIZE    256
struct virt_block_device {
    dev_t devno;
    struct cdev cdev;
    struct class *class;
    struct device *device;

    /* 软件缓冲区 */
    char data_buf[BUF_SIZE];
    size_t data_len;
    int data_ready;

    /* 同步机制 */
    spinlock_t lock;
    wait_queue_head_t read_queue;

    /*后台数据生产线程 */
    struct task_struct *producer_thread;

    /* 辅助字段 */
    unsigned int packet_count;
    unsigned int period_ms;
};

static struct virt_block_device g_dev;

/* =========================
 * 函数声明
 * ========================= */
static int virt_block_open(struct inode *inode, struct file *file);
static int virt_block_release(struct inode *inode, struct file *file);
static ssize_t virt_block_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
static int virt_block_producer(void *data);

/* file_operations
    沿用字符设备读接口框架
 */
static const struct file_operations virt_block_fops = {
    .owner   = THIS_MODULE,
    .open    = virt_block_open,
    .read    = virt_block_read,
    .release = virt_block_release,
};

/* =========================
 * open / release
 * ========================= */
static int virt_block_open(struct inode *inode, struct file *file)
{
    file->private_data = &g_dev;
    pr_info("【内核驱动】设备已打开：/dev/%s\n", DEVICE_NAME);
    return 0;
}

static int virt_block_release(struct inode *inode, struct file *file)
{
    pr_info("【内核驱动】设备已关闭：/dev/%s\n", DEVICE_NAME);
    return 0;
}

/* =========================
 * read
 * - wait_event_interruptible
 * - copy_to_user
 * - data_ready/data_len缓冲区读取
 * ========================= */
static ssize_t virt_block_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    struct virt_block_device *dev = (struct virt_block_device *)file->private_data;
    ssize_t ret;
    unsigned long flags;
    size_t copy_len;

     /*
     * 若当前没有数据，则阻塞等待
     */
    if (!dev->data_ready) {
        pr_info("【内核驱动】当前无数据，read() 进入阻塞等待...\n");
    }

    /* 若当前没有数据，则阻塞等待 */
    ret = wait_event_interruptible(dev->read_queue, dev->data_ready != 0);
    if (ret) {
        pr_info("read()被设备[%s]中断\n", DEVICE_NAME);
        return ret;
    }
    pr_info("【内核驱动】检测到数据就绪，read() 被唤醒并继续执行\n");
    spin_lock_irqsave(&dev->lock, flags);

    if (!dev->data_ready) {
        spin_unlock_irqrestore(&dev->lock, flags);
        return 0;
    }

    copy_len = (count < dev->data_len) ? count : dev->data_len;

    spin_unlock_irqrestore(&dev->lock, flags);

    if (copy_to_user(buf, dev->data_buf, copy_len)) {
        return -EFAULT;
    }

    spin_lock_irqsave(&dev->lock, flags);
    dev->data_ready = 0;
    dev->data_len = 0;
    memset(dev->data_buf, 0, sizeof(dev->data_buf));
    spin_unlock_irqrestore(&dev->lock, flags);

    return copy_len;
}

/* =========================

 * 后台生产线程
 *
 * 功能：
 * - 周期性生成数据
 * - 写入软件缓冲区
 * - 唤醒阻塞读进程
 *
 * 说明：
 * - 这里是实验一新增的“数据来源”
 * - 目的是先验证阻塞I/O机制
 * - 不强调中断含义
 * ========================= */
static int virt_block_producer(void *data)
{
    struct virt_block_device *dev = (struct virt_block_device *)data;
    unsigned long flags;

    while (!kthread_should_stop()) {
        msleep(dev->period_ms);

        spin_lock_irqsave(&dev->lock, flags);

        dev->packet_count++;

        dev->data_len = scnprintf(
            dev->data_buf,
            sizeof(dev->data_buf),
           "第 %u 个数据包（由内核线程产生）\n",
            dev->packet_count
        );

        dev->data_ready = 1;

        spin_unlock_irqrestore(&dev->lock, flags);

       pr_info("【内核驱动】产生数据：第 %u 个数据包，准备唤醒阻塞读进程\n",dev->packet_count);
        wake_up_interruptible(&dev->read_queue);
    }

    return 0;
}


/* =========================
 * 模块初始化
 *
 * 复用部分：
 * - 分配设备号
 * - cdev初始化
 * - 创建设备类和节点
 * - 初始化锁和等待队列
 *
 * 新增部分：
 * - 启动producer_thread
 * ========================= */
static int __init virt_block_init(void)
{
    int ret;

    memset(&g_dev, 0, sizeof(g_dev));
    /* 1. 初始化基础成员 */
    spin_lock_init(&g_dev.lock);
    init_waitqueue_head(&g_dev.read_queue);

    g_dev.packet_count = 0;
    g_dev.data_ready = 0;
    g_dev.data_len = 0;
    g_dev.period_ms = 1000;   /* 每1秒产生一条数据 */
    /* 2. 分配设备号 */
    ret = alloc_chrdev_region(&g_dev.devno, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("【内核驱动】alloc_chrdev_region failed\n");
        return ret;
    }
    /* 3. 初始化 cdev */
    cdev_init(&g_dev.cdev, &virt_block_fops);
    g_dev.cdev.owner = THIS_MODULE;

    ret = cdev_add(&g_dev.cdev, g_dev.devno, 1);
    if (ret < 0) {
        pr_err("【内核驱动】cdev_add failed\n");
        unregister_chrdev_region(g_dev.devno, 1);
        return ret;
    }
    /* 4. 创建设备类 */
    g_dev.class = class_create(CLASS_NAME);
    if (IS_ERR(g_dev.class)) {
        pr_err("【内核驱动】class_create failed\n");
        ret = PTR_ERR(g_dev.class);
        cdev_del(&g_dev.cdev);
        unregister_chrdev_region(g_dev.devno, 1);
        return ret;
    }
    /* 5. 创建设备节点 /dev/virt_block_dev */
    g_dev.device = device_create(g_dev.class, NULL, g_dev.devno, NULL, DEVICE_NAME);
    if (IS_ERR(g_dev.device)) {
        pr_err("【内核驱动】device_create failed\n");
        ret = PTR_ERR(g_dev.device);
        class_destroy(g_dev.class);
        cdev_del(&g_dev.cdev);
        unregister_chrdev_region(g_dev.devno, 1);
        return ret;
    }
    /* 6. 初始化 thread */
    g_dev.producer_thread = kthread_run(virt_block_producer, &g_dev, "virt_block_producer");
    if (IS_ERR(g_dev.producer_thread)) {
        pr_err("【内核驱动】kthread_run failed\n");
        ret = PTR_ERR(g_dev.producer_thread);
        device_destroy(g_dev.class, g_dev.devno);
        class_destroy(g_dev.class);
        cdev_del(&g_dev.cdev);
        unregister_chrdev_region(g_dev.devno, 1);
        return ret;
    }

    pr_info("【内核驱动】模块加载成功：major=%d minor=%d\n",
            MAJOR(g_dev.devno), MINOR(g_dev.devno));
    pr_info("【内核驱动】设备节点：/dev/%s\n", DEVICE_NAME);
    pr_info("【内核驱动】后台生产线程已启动，每 %u ms 产生一条数据\n", g_dev.period_ms);

    return 0;
}



/* =========================
 * 模块卸载
 *
 * - 删除设备节点和类
 * - 删除cdev
 * - 回收设备号
 * - 停止producer_thread
 * ========================= */
static void __exit virt_block_exit(void)
{
    if (g_dev.producer_thread) {
        kthread_stop(g_dev.producer_thread);
    }

    if (g_dev.device) {
        device_destroy(g_dev.class, g_dev.devno);
    }

    if (g_dev.class) {
        class_destroy(g_dev.class);
    }

    cdev_del(&g_dev.cdev);
    unregister_chrdev_region(g_dev.devno, 1);

    pr_info("[%s] module unloaded\n", DEVICE_NAME);
}

module_init(virt_block_init);
module_exit(virt_block_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("OpenAI");
MODULE_DESCRIPTION("Virtual blocking device experiment");
MODULE_VERSION("1.0");
