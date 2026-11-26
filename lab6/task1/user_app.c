/*
 * user_app.c
 *
 * - 用户态 open / read / printf 框架
 */

/*
 * user_app.c
 *
 * 实验一：用户态测试程序（增强版）
 *
 * 功能：
 * 1. 打印实验名称、姓名、学号
 * 2. 在每次调用 read() 前打印“即将进入阻塞”
 * 3. 在 read() 返回后打印“实际等待时长”
 * 4. 直观体现阻塞式读取机制
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

#define DEV_PATH "/dev/virt_block_dev"
#define BUF_SIZE 256

/* 打印当前时间（时:分:秒） */
static void print_current_time(void)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    printf("%02d:%02d:%02d",
           tm_info->tm_hour,
           tm_info->tm_min,
           tm_info->tm_sec);
}

int main(void)
{
    int fd;
    char buf[BUF_SIZE];
    ssize_t n;
    time_t start_time, end_time;

    printf("====================================\n");
    printf("实验一：虚拟设备数据产生与阻塞读取实验\n");
    printf("姓名：谢易轩\n");
    printf("学号：241250027\n");
    printf("====================================\n\n");

    fd = open(DEV_PATH, O_RDONLY);
    if (fd < 0) {
        perror("设备打开失败");
        fprintf(stderr, "无法打开设备：%s\n", DEV_PATH);
        return 1;
    }

    printf("设备打开成功，开始循环读取数据。\n");
    printf("说明：若当前无数据，read() 将进入阻塞等待，直到内核驱动产生新数据。\n\n");

    while (1) {
        memset(buf, 0, sizeof(buf));

        print_current_time();
        printf(" 【用户程序】调用 read()，若无数据将进入阻塞等待...\n");

        start_time = time(NULL);

        n = read(fd, buf, sizeof(buf) - 1);

        end_time = time(NULL);

        if (n < 0) {
            if (errno == EINTR) {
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
        printf(" 【用户程序】read() 返回，阻塞等待了 %ld 秒\n", end_time - start_time);

        printf("【用户程序】接收到设备数据：%s\n", buf);
        fflush(stdout);
    }

    close(fd);
    return 0;
}