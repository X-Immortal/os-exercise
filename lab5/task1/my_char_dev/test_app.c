#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>

#define DEVICE_PATH "/dev/xieyixuan"

int main() {
    int fd;
    char write_buf[] = "Hello, this is <谢易轩, 241250027>!";
    char read_buf[1024];

    // 1. 打开设备
    printf("[APP] 正在打开设备 %s ...\n", DEVICE_PATH);
    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("[APP] 打开设备失败");
        return -1;
    }

    // 2. 写入数据
    printf("[APP] 正在写入数据: \"%s\"\n", write_buf);
    int ret = write(fd, write_buf, strlen(write_buf));
    if (ret < 0) {
        perror("[APP] 写入失败");
        close(fd);
        return -1;
    }

    // 3. 读取数据
    // 注意：如果是真实的设备，通常需要重新定位文件指针到开头，
    // 但在我们的简单驱动中，read函数里处理了offset，或者我们可以重新open一次。
    // 这里我们尝试直接读（取决于驱动实现，如果驱动没有重置offset，可能读不到）
    // 为了演示清晰，我们这里使用 lseek 重置指针到头，或者关闭重开。
    // 由于我们的简单驱动没有实现 lseek，最简单的办法是关闭再打开，或者在驱动 read 里强制 offset=0 (不推荐)。
    // **修正**：在标准测试中，我们直接关闭再打开来验证数据的持久性（在内存中）。
    
    close(fd);
    fd = open(DEVICE_PATH, O_RDWR);

    printf("[APP] 正在从设备读取数据...\n");
    ret = read(fd, read_buf, sizeof(read_buf));
    if (ret < 0) {
        perror("[APP] 读取失败");
        close(fd);
        return -1;
    }
    
    printf("[APP] 收到内核数据: \"%s\"\n", read_buf);

    // 4. 关闭设备
    close(fd);
    return 0;
}