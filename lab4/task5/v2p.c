#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#define PAGE_SIZE 4096
int main(int argc, char **argv) {
if (argc != 3) {
printf("用法: sudo %s <PID> <虚拟地址(16进制)>\n", argv[0]);
return 1;
}
int pid = atoi(argv[1]);
uint64_t vaddr = strtoull(argv[2], NULL, 16);
// 计算虚拟页号和页内偏移
uint64_t vpn = vaddr / PAGE_SIZE;
uint64_t offset = vaddr % PAGE_SIZE;
char pagemap_file[64];
sprintf(pagemap_file, "/proc/%d/pagemap", pid);
int fd = open(pagemap_file, O_RDONLY);
if (fd < 0) {
perror("无法打开 pagemap (需要 sudo)");
return 1;
}
uint64_t pagemap_entry;
// 移动文件指针到对应的页表项 (每项 8 字节)
pread(fd, &pagemap_entry, 8, vpn * 8);
// 解析 pagemap entry
// Bit 63: 页面是否存在于 RAM 中
int present = (pagemap_entry >> 63) & 1;
// Bits 0-54: 物理页框号 (PFN)
uint64_t pfn = pagemap_entry & ((1ULL << 55) - 1);
if (present) {
uint64_t paddr = (pfn * PAGE_SIZE) + offset;
printf("--- 转换成功 ---\n");
printf("虚拟地址: 0x%lx\n", vaddr);
printf("物理页框号(PFN): 0x%lx\n", pfn);
printf("页内偏移量: 0x%lx\n", offset);
printf("物理地址: 0x%lx\n", paddr);
} else {
printf("该虚拟地址当前未映射到物理内存 (可能被 Swap 出去或尚未分配)。\n");
}
close(fd);
return 0;
}