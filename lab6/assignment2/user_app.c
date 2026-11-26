/*
 * user_app.c
 *
 * Assignment2 用户态测试程序：
 * - 打开 /dev/virt_irq_dev
 * - 循环 read()
 * - 根据消息前缀区分中断源并打印具体内容
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

#define DEV_PATH "/dev/virt_irq_dev"
#define BUF_SIZE 256

static void print_current_time(void)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    printf("%02d:%02d:%02d",
           tm_info->tm_hour,
           tm_info->tm_min,
           tm_info->tm_sec);
}

static void print_packet(const char *packet)
{
    const char *payload = strchr(packet, '|');

    if (strncmp(packet, "SRC=A|", 6) == 0) {
        printf("【用户程序】数据来源：中断源 A\n");
    } else if (strncmp(packet, "SRC=B|", 6) == 0) {
        printf("【用户程序】数据来源：中断源 B\n");
    } else {
        printf("【用户程序】数据来源：未知\n");
    }

    if (payload != NULL) {
        printf("【用户程序】具体数据：%s", payload + 1);
    } else {
        printf("【用户程序】具体数据：%s", packet);
    }
}

int main(void)
{
    int fd;
    char buf[BUF_SIZE];
    ssize_t n;

    printf("====================================\n");
    printf("Assignment2：双中断源 + 双 tasklet 虚拟设备驱动实验\n");
    printf("姓名：谢易轩\n");
    printf("学号：241250027\n");
    printf("====================================\n\n");

    fd = open(DEV_PATH, O_RDONLY);
    if (fd < 0) {
        perror("打开设备失败");
        fprintf(stderr, "无法打开设备文件：%s\n", DEV_PATH);
        return 1;
    }

    printf("设备打开成功：%s\n", DEV_PATH);
    printf("说明：用户程序将循环调用 read()；若当前无数据，则会阻塞等待，直到中断下半部产生数据并将其唤醒。\n\n");

    while (1) {
        memset(buf, 0, sizeof(buf));

        print_current_time();
        printf(" 【用户程序】调用 read()，准备进入阻塞等待设备数据...\n");

        n = read(fd, buf, sizeof(buf) - 1);
        if (n < 0) {
            if (errno == EINTR) {
                print_current_time();
                printf(" 【用户程序】read() 被信号中断，继续等待...\n");
                continue;
            }
            perror("读取失败");
            break;
        }

        if (n == 0) {
            print_current_time();
            printf(" 【用户程序】read() 返回 0 字节\n");
            continue;
        }

        buf[n] = '\0';

        print_current_time();
        printf(" 【用户程序】read() 返回，成功从驱动读取到数据\n");
        print_packet(buf);
        fflush(stdout);
    }

    close(fd);
    return 0;
}
