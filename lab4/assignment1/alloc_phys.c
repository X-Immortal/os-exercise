#include <linux/module.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mm.h>
#include <linux/io.h>

MODULE_LICENSE("GPL");

unsigned char *kmallocmem1;
unsigned char *kmallocmem2;
unsigned char *kmallocmem3;

unsigned char *vmallocmem1;
unsigned char *vmallocmem2;
unsigned char *vmallocmem3;

static int __init mem_module_init(void) {
  printk("开始加载 alloc_phys 模块!\n");
  printk("姓名 : Yixuan Xie\n");
  printk("学号 : 241250027\n");

  // 使用 kmalloc 分配 1KB 的内存
  kmallocmem1 = kmalloc(1024, GFP_KERNEL);
  if (kmallocmem1 != NULL) {
    phys_addr_t pa = virt_to_phys(kmallocmem1);
    printk(KERN_ALERT "kmalloc 1KB 分配成功 : 虚拟地址 = %lx, 物理地址 : 0x%016lx\n",
       (unsigned long)kmallocmem1, (unsigned long)pa);
  } else {
    printk("Failed to allocate kmallocmem1!\n");
  }

  // 使用 kmalloc 分配 8KB 的内存
  kmallocmem2 = kmalloc(8 * 1024, GFP_KERNEL);
  if (kmallocmem2 != NULL) {
    phys_addr_t pa = virt_to_phys(kmallocmem2);
    printk(KERN_ALERT "kmalloc 8KB 分配成功 : 虚拟地址 = %lx, 物理地址 : 0x%016lx\n",
       (unsigned long)kmallocmem2, (unsigned long)pa);
  } else {
    printk("Failed to allocate kmallocmem2!\n");
  }

  // 使用 kmalloc 分配 64KB 的内存
  kmallocmem3 = kmalloc(64 * 1024, GFP_KERNEL);
  if (kmallocmem3 != NULL) {
    phys_addr_t pa = virt_to_phys(kmallocmem3);
    printk(KERN_ALERT "kmalloc 64KB 分配成功 : 虚拟地址 = %lx, 物理地址 : 0x%016lx\n",
       (unsigned long)kmallocmem3, (unsigned long)pa);
  } else {
    printk("Failed to allocate kmallocmem3!\n");
  }

  // 使用 vmalloc 分配 8KB 的内存
  vmallocmem1 = vmalloc(8 * 1024);
  if (vmallocmem1 != NULL){
    phys_addr_t pa = (phys_addr_t)vmalloc_to_pfn(vmallocmem1) << PAGE_SHIFT;
    printk("vmalloc 8KB 分配成功 : 虚拟地址 = %lx, 起始页物理地址 = 0x%016lx\n",
       (unsigned long)vmallocmem1, (unsigned long)pa);
  }else{
    printk("Failed to allocate vmallocmem1!\n");
  }

  // 使用 vmalloc 分配 64KB 的内存
  vmallocmem2 = vmalloc(64 * 1024);
  if (vmallocmem2 != NULL){
    phys_addr_t pa = (phys_addr_t)vmalloc_to_pfn(vmallocmem2) << PAGE_SHIFT;
    printk("vmalloc 64KB 分配成功 : 虚拟地址 = %lx, 起始页物理地址 = 0x%016lx\n",
       (unsigned long)vmallocmem2, (unsigned long)pa);
  }else{
    printk("Failed to allocate vmallocmem2!\n");
  }
  // 使用 vmalloc 分配 1MB 的内存
  vmallocmem3 = vmalloc(1 * 1024 * 1024);
  if (vmallocmem3 != NULL){
    phys_addr_t pa = (phys_addr_t)vmalloc_to_pfn(vmallocmem3) << PAGE_SHIFT;
    printk("vmalloc 1MB 分配成功 : 虚拟地址 = %lx, 起始页物理地址 = 0x%016lx\n",
       (unsigned long)vmallocmem3, (unsigned long)pa);
  }else{
    printk("Failed to allocate vmallocmem3!\n");
  }

  return 0;
}

static void __exit mem_module_exit(void) {
  // 释放用 kmalloc 分配的内存
  kfree(kmallocmem1);
  kfree(kmallocmem2);
  kfree(kmallocmem3);

  // 释放用 vmalloc 分配的内存
  vfree(vmallocmem1);
  vfree(vmallocmem2);
  vfree(vmallocmem3);

  printk("alloc_phys 模块已卸载!\n");
}

module_init(mem_module_init);
module_exit(mem_module_exit);