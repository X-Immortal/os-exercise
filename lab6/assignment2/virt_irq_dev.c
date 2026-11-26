/*
 * virt_irq_dev.c
 *
 * 实验目标：
 * 1. 使用两个定时器模拟两个不同中断源
 * 2. 两个中断源分别调度独立 tasklet
 * 3. tasklet 生成带来源标记的数据
 * 4. 用户程序通过 read() 阻塞读取并区分数据来源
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
#include <linux/slab.h>

#define DEVICE_NAME "virt_irq_dev"
#define CLASS_NAME  "virt_irq_class"
#define BUF_SIZE    256
#define QUEUE_SIZE  16

struct irq_packet {
    char data[BUF_SIZE];
    size_t len;
};

/* =========================
 * 全局设备结构
 * ========================= */
struct virt_irq_device {
    dev_t devno;
    struct cdev cdev;
    struct class *class;
    struct device *device;

    /* 软件缓冲区队列 */
    struct irq_packet queue[QUEUE_SIZE];
    unsigned int queue_head;
    unsigned int queue_tail;
    unsigned int queue_count;

    /* 同步机制 */
    spinlock_t lock;
    wait_queue_head_t read_queue;

    /* 两个独立下半部 */
    struct tasklet_struct tasklet_a;
    struct tasklet_struct tasklet_b;

    /* 两个定时器：模拟两个不同中断源 */
    struct timer_list timer_a;
    struct timer_list timer_b;

    /* 实验辅助字段 */
    unsigned long period_a_jiffies;
    unsigned long period_b_jiffies;
    unsigned int packet_count_a;
    unsigned int packet_count_b;
};

static struct virt_irq_device g_dev;

/* =========================
 * 函数声明
 * ========================= */
static int virt_irq_open(struct inode *inode, struct file *file);
static int virt_irq_release(struct inode *inode, struct file *file);
static ssize_t virt_irq_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);

static void virt_irq_timer_a_handler(struct timer_list *t);
static void virt_irq_timer_b_handler(struct timer_list *t);
static void virt_irq_tasklet_a_handler(unsigned long data);
static void virt_irq_tasklet_b_handler(unsigned long data);
static void virt_irq_enqueue_packet(struct virt_irq_device *dev,
                                    const char *source_name,
                                    unsigned int packet_count);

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
 * - 一次读取后从队列取走一条数据
 * ========================= */
static ssize_t virt_irq_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    struct virt_irq_device *dev = (struct virt_irq_device *)file->private_data;
    ssize_t ret;
    unsigned long flags;
    size_t copy_len;
    char kernel_buf[BUF_SIZE];

    /*
     * 若当前没有数据，则阻塞等待。
     * 等待条件：队列中存在可读数据
     */
    if (dev->queue_count == 0) {
        pr_info("【内核驱动】当前缓冲区无数据，用户进程在 read() 处进入阻塞等待\n");
    }

    ret = wait_event_interruptible(dev->read_queue, dev->queue_count != 0);
    if (ret) {
        pr_info("【内核驱动】read() 等待过程中被信号中断\n");
        return ret;
    }

    pr_info("【内核驱动】检测到数据已就绪，阻塞的 read() 被唤醒\n");

    spin_lock_irqsave(&dev->lock, flags);

    if (dev->queue_count == 0) {
        /* 理论上 wait 返回后应有数据，这里只是防御性检查 */
        spin_unlock_irqrestore(&dev->lock, flags);
        return 0;
    }

    copy_len = (count < dev->queue[dev->queue_head].len) ?
               count : dev->queue[dev->queue_head].len;
    memcpy(kernel_buf, dev->queue[dev->queue_head].data, copy_len);
    memset(&dev->queue[dev->queue_head], 0, sizeof(dev->queue[dev->queue_head]));
    dev->queue_head = (dev->queue_head + 1) % QUEUE_SIZE;
    dev->queue_count--;

    spin_unlock_irqrestore(&dev->lock, flags);

    if (copy_to_user(buf, kernel_buf, copy_len)) {
        pr_err("【内核驱动】copy_to_user 失败\n");
        return -EFAULT;
    }

    pr_info("【内核驱动】本次数据已复制到用户空间，队列剩余 %u 条数据\n",
            dev->queue_count);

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
static void virt_irq_timer_a_handler(struct timer_list *t)
{
    struct virt_irq_device *dev = from_timer(dev, t, timer_a);

    pr_info("【内核驱动-上半部-A】定时器到期，模拟一次中断源 A 到来\n");

    /* 调度下半部 */
    tasklet_schedule(&dev->tasklet_a);

    pr_info("【内核驱动-上半部-A】已完成快速响应，准备调度 tasklet A\n");

    /* 重新启动定时器，形成周期性事件 */
    mod_timer(&dev->timer_a, jiffies + dev->period_a_jiffies);
}

static void virt_irq_timer_b_handler(struct timer_list *t)
{
    struct virt_irq_device *dev = from_timer(dev, t, timer_b);

    pr_info("【内核驱动-上半部-B】定时器到期，模拟一次中断源 B 到来\n");

    tasklet_schedule(&dev->tasklet_b);

    pr_info("【内核驱动-上半部-B】已完成快速响应，准备调度 tasklet B\n");

    mod_timer(&dev->timer_b, jiffies + dev->period_b_jiffies);
}

static void virt_irq_enqueue_packet(struct virt_irq_device *dev,
                                    const char *source_name,
                                    unsigned int packet_count)
{
    unsigned long flags;
    struct irq_packet *packet;

    spin_lock_irqsave(&dev->lock, flags);

    if (dev->queue_count == QUEUE_SIZE) {
        spin_unlock_irqrestore(&dev->lock, flags);
        pr_warn("【内核驱动-%s】队列已满，丢弃数据包 #%u\n",
                source_name, packet_count);
        return;
    }

    packet = &dev->queue[dev->queue_tail];
    packet->len = scnprintf(packet->data, sizeof(packet->data),
                            "SRC=%s|第 %u 个来自中断源 %s 的数据包，产生时刻 jiffies=%lu\n",
                            source_name, packet_count, source_name, jiffies);
    dev->queue_tail = (dev->queue_tail + 1) % QUEUE_SIZE;
    dev->queue_count++;

    spin_unlock_irqrestore(&dev->lock, flags);

    wake_up_interruptible(&dev->read_queue);
}

/* =========================
 * 下半部：两个独立 tasklet
 * ========================= */
static void virt_irq_tasklet_a_handler(unsigned long data)
{
    struct virt_irq_device *dev = (struct virt_irq_device *)data;

    dev->packet_count_a++;
    virt_irq_enqueue_packet(dev, "A", dev->packet_count_a);

    pr_info("【内核驱动-下半部-A】tasklet A 已执行，生成来自中断源 A 的数据包 #%u\n",
            dev->packet_count_a);
}

static void virt_irq_tasklet_b_handler(unsigned long data)
{
    struct virt_irq_device *dev = (struct virt_irq_device *)data;

    dev->packet_count_b++;
    virt_irq_enqueue_packet(dev, "B", dev->packet_count_b);

    pr_info("【内核驱动-下半部-B】tasklet B 已执行，生成来自中断源 B 的数据包 #%u\n",
            dev->packet_count_b);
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

    g_dev.period_a_jiffies = msecs_to_jiffies(1000);
    g_dev.period_b_jiffies = msecs_to_jiffies(1500);
    g_dev.packet_count_a = 0;
    g_dev.packet_count_b = 0;
    g_dev.queue_head = 0;
    g_dev.queue_tail = 0;
    g_dev.queue_count = 0;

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

    /* 6. 初始化两个 tasklet */
    tasklet_init(&g_dev.tasklet_a, virt_irq_tasklet_a_handler, (unsigned long)&g_dev);
    tasklet_init(&g_dev.tasklet_b, virt_irq_tasklet_b_handler, (unsigned long)&g_dev);

    /* 7. 初始化并启动两个定时器 */
    timer_setup(&g_dev.timer_a, virt_irq_timer_a_handler, 0);
    timer_setup(&g_dev.timer_b, virt_irq_timer_b_handler, 0);
    mod_timer(&g_dev.timer_a, jiffies + g_dev.period_a_jiffies);
    mod_timer(&g_dev.timer_b, jiffies + g_dev.period_b_jiffies);

    pr_info("【内核驱动】模块加载成功：major=%d minor=%d\n",
            MAJOR(g_dev.devno), MINOR(g_dev.devno));
    pr_info("【内核驱动】设备节点：/dev/%s\n", DEVICE_NAME);
    pr_info("【内核驱动】定时器 A 已启动，每隔 1 秒模拟一次中断源 A\n");
    pr_info("【内核驱动】定时器 B 已启动，每隔 1.5 秒模拟一次中断源 B\n");

    return 0;
}

/* =========================
 * 模块卸载
 * ========================= */
static void __exit virt_irq_exit(void)
{
    /* 先停定时器，避免继续调度 */
    del_timer_sync(&g_dev.timer_a);
    del_timer_sync(&g_dev.timer_b);

    /* 再杀掉 tasklet */
    tasklet_kill(&g_dev.tasklet_a);
    tasklet_kill(&g_dev.tasklet_b);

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
