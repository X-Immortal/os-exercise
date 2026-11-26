/*
 * virt_irq_dev.c
 *
 * 实验目标：
 * 1. 虚拟设备周期性产生数据
 * 2. 设备事件触发“中断响应流程”
 * 3. 驱动程序注册中断处理函数
 * 4. 驱动中实现“上半部 + 下半部”，下半部使用 tasklet
 * 5. 用户程序通过 read() 阻塞读取数据并持续打印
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
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/slab.h>

#define DEVICE_NAME "virt_irq_dev"
#define CLASS_NAME  "virt_irq_class"
#define BUF_SIZE    256

/* =========================
 * 全局设备结构
 * ========================= */
struct virt_irq_device {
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

    /* 下半部 */
    struct tasklet_struct tasklet;

    /* 定时器：模拟设备事件 */
    struct timer_list timer;

    /* 实验辅助字段 */
    unsigned long period_jiffies;   // 定时触发周期
    unsigned int packet_count;      // 已生成的数据包计数
};

static struct virt_irq_device g_dev;

/* =========================
 * 函数声明
 * ========================= */
static int virt_irq_open(struct inode *inode, struct file *file);
static int virt_irq_release(struct inode *inode, struct file *file);
static ssize_t virt_irq_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);

static void virt_irq_timer_handler(struct timer_list *t);
static void virt_irq_tasklet_handler(unsigned long data);

/* file_operations */
static const struct file_operations virt_irq_fops = {
    .owner   = THIS_MODULE,
    .open    = virt_irq_open,
    .read    = virt_irq_read,
    .release = virt_irq_release,
};

/* =========================
 * open / release
 * ========================= */
static int virt_irq_open(struct inode *inode, struct file *file)
{
    file->private_data = &g_dev;
    pr_info("【内核驱动】设备已打开：/dev/%s\n", DEVICE_NAME);
    return 0;
}

static int virt_irq_release(struct inode *inode, struct file *file)
{
    pr_info("【内核驱动】设备已关闭：/dev/%s\n", DEVICE_NAME);
    return 0;
}

/* =========================
 * read
 *
 * - 若无数据，则阻塞等待
 * - 若有数据，则拷贝到用户空间
 * - 一次读取后清空“就绪标志”
 * ========================= */
static ssize_t virt_irq_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    struct virt_irq_device *dev = (struct virt_irq_device *)file->private_data;
    ssize_t ret;
    unsigned long flags;
    size_t copy_len;

    /*
     * 若当前没有数据，则阻塞等待。
     * 等待条件：data_ready != 0
     */
    if (!dev->data_ready) {
        pr_info("【内核驱动】当前缓冲区无数据，用户进程在 read() 处进入阻塞等待\n");
    }

    ret = wait_event_interruptible(dev->read_queue, dev->data_ready != 0);
    if (ret) {
        pr_info("【内核驱动】read() 等待过程中被信号中断\n");
        return ret;
    }

    pr_info("【内核驱动】检测到数据已就绪，阻塞的 read() 被唤醒\n");

    spin_lock_irqsave(&dev->lock, flags);

    if (!dev->data_ready) {
        /* 理论上 wait 返回后应有数据，这里只是防御性检查 */
        spin_unlock_irqrestore(&dev->lock, flags);
        return 0;
    }

    copy_len = (count < dev->data_len) ? count : dev->data_len;

    spin_unlock_irqrestore(&dev->lock, flags);

    if (copy_to_user(buf, dev->data_buf, copy_len)) {
        pr_err("【内核驱动】copy_to_user 失败\n");
        return -EFAULT;
    }

    spin_lock_irqsave(&dev->lock, flags);
    dev->data_ready = 0;
    dev->data_len = 0;
    memset(dev->data_buf, 0, sizeof(dev->data_buf));
    spin_unlock_irqrestore(&dev->lock, flags);

    pr_info("【内核驱动】本次数据已复制到用户空间，缓冲区状态已清空\n");

    return copy_len;
}

/* =========================
 * 上半部：定时器回调
 *
 * 注意：
 * - 这里只做“快速响应”
 * - 不做复杂数据处理
 * - 不直接给用户态拷贝数据
 * - 只负责调度 tasklet
 * ========================= */
static void virt_irq_timer_handler(struct timer_list *t)
{
    struct virt_irq_device *dev = from_timer(dev, t, timer);

    pr_info("【内核驱动-上半部】定时器到期，模拟一次设备中断到来\n");

    /* 调度下半部 */
    tasklet_schedule(&dev->tasklet);

    pr_info("【内核驱动-上半部】已完成快速响应，准备调度 tasklet 下半部\n");

    /* 重新启动定时器，形成周期性事件 */
    mod_timer(&dev->timer, jiffies + dev->period_jiffies);
}

/* =========================
 * 下半部：tasklet
 *
 * 注意：
 * - tasklet 不能睡眠
 * - 这里只做适中的处理：
 *   生成一条字符串，写入软件缓冲区
 * - 唤醒阻塞在 read() 的进程
 * ========================= */
static void virt_irq_tasklet_handler(unsigned long data)
{
    struct virt_irq_device *dev = (struct virt_irq_device *)data;
    unsigned long flags;

    pr_info("【内核驱动-下半部】即将在 tasklet 中调用 msleep(100)，用于观察错误运行效果\n");
    msleep(100);
    pr_info("【内核驱动-下半部】tasklet 中的 msleep(100) 已返回\n");

    spin_lock_irqsave(&dev->lock, flags);

    dev->packet_count++;

    dev->data_len = scnprintf(
        dev->data_buf,
        sizeof(dev->data_buf),
        "第 %u 个数据包，产生时刻 jiffies=%lu\n",
        dev->packet_count,
        jiffies
    );

    dev->data_ready = 1;

    spin_unlock_irqrestore(&dev->lock, flags);

    pr_info("【内核驱动-下半部】tasklet 已执行，生成数据包 #%u\n",
            dev->packet_count);

    pr_info("【内核驱动-下半部】数据已写入缓冲区，准备唤醒阻塞的用户进程\n");

    wake_up_interruptible(&dev->read_queue);
}

/* =========================
 * 模块初始化
 * ========================= */
static int __init virt_irq_init(void)
{
    int ret;

    memset(&g_dev, 0, sizeof(g_dev));

    /* 1. 初始化基础成员 */
    spin_lock_init(&g_dev.lock);
    init_waitqueue_head(&g_dev.read_queue);

    g_dev.period_jiffies = msecs_to_jiffies(1000); // 默认 1 秒一次
    g_dev.packet_count = 0;
    g_dev.data_ready = 0;
    g_dev.data_len = 0;

    /* 2. 分配设备号 */
    ret = alloc_chrdev_region(&g_dev.devno, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("【内核驱动】alloc_chrdev_region failed\n");
        return ret;
    }

    /* 3. 初始化 cdev */
    cdev_init(&g_dev.cdev, &virt_irq_fops);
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

    /* 5. 创建设备节点 /dev/virt_irq_dev */
    g_dev.device = device_create(g_dev.class, NULL, g_dev.devno, NULL, DEVICE_NAME);
    if (IS_ERR(g_dev.device)) {
        pr_err("【内核驱动】device_create failed\n");
        ret = PTR_ERR(g_dev.device);
        class_destroy(g_dev.class);
        cdev_del(&g_dev.cdev);
        unregister_chrdev_region(g_dev.devno, 1);
        return ret;
    }

    /* 6. 初始化 tasklet */
    tasklet_init(&g_dev.tasklet, virt_irq_tasklet_handler, (unsigned long)&g_dev);

    /* 7. 初始化并启动定时器 */
    timer_setup(&g_dev.timer, virt_irq_timer_handler, 0);
    mod_timer(&g_dev.timer, jiffies + g_dev.period_jiffies);

    pr_info("【内核驱动】模块加载成功：major=%d minor=%d\n",
            MAJOR(g_dev.devno), MINOR(g_dev.devno));
    pr_info("【内核驱动】设备节点：/dev/%s\n", DEVICE_NAME);
    pr_info("【内核驱动】定时器已启动，每隔 1 秒模拟一次设备中断事件\n");

    return 0;
}

/* =========================
 * 模块卸载
 * ========================= */
static void __exit virt_irq_exit(void)
{
    /* 先停定时器，避免继续调度 */
    del_timer_sync(&g_dev.timer);

    /* 再杀掉 tasklet */
    tasklet_kill(&g_dev.tasklet);

    /* 删除设备节点和类 */
    if (g_dev.device) {
        device_destroy(g_dev.class, g_dev.devno);
    }

    if (g_dev.class) {
        class_destroy(g_dev.class);
    }

    /* 删除字符设备 */
    cdev_del(&g_dev.cdev);

    /* 回收设备号 */
    unregister_chrdev_region(g_dev.devno, 1);

    pr_info("【内核驱动】模块已卸载\n");
}

module_init(virt_irq_init);
module_exit(virt_irq_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("OpenAI");
MODULE_DESCRIPTION("Virtual IRQ device experiment framework");
MODULE_VERSION("1.0");
