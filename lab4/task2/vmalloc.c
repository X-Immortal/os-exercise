#include <linux/module.h>
#include <linux/vmalloc.h>
MODULE_LICENSE("GPL");
unsigned char *vmallocmem1;
unsigned char *vmallocmem2;
unsigned char *vmallocmem3;
static int __init mem_module_init(void)
{
printk("Start vmalloc!\n");
// 使用 vmalloc 分配 8KB 的内存
vmallocmem1 = vmalloc(8 * 1024);
if (vmallocmem1 != NULL){
printk("vmallocmem1 addr = %lx\n", (unsigned long)vmallocmem1);
}else{
printk("Failed to allocate vmallocmem1!\n");
}
// 使用 vmalloc 分配 1MB 的内存
vmallocmem2 = vmalloc(1 * 1024 * 1024);
if (vmallocmem2 != NULL){
printk("vmallocmem2 addr = %lx\n", (unsigned long)vmallocmem2);
}else{
printk("Failed to allocate vmallocmem2!\n");
}
// 使用 vmalloc 分配 64MB 的内存
vmallocmem3 = vmalloc(64 * 1024 * 1024);
if (vmallocmem3 != NULL){
printk("vmallocmem3 addr = %lx\n", (unsigned long)vmallocmem3);
}else{
printk("Failed to allocate vmallocmem3!\n");
}
return 0;
}
static void __exit mem_module_exit(void)
{
// 释放用 vmalloc 分配的内存
vfree(vmallocmem1);
vfree(vmallocmem2);
vfree(vmallocmem3);
printk("Exit vmalloc!\n");
}
module_init(mem_module_init);
module_exit(mem_module_exit);