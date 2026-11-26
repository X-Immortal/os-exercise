#include <linux/init.h>
#include <linux/io.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/types.h>

MODULE_LICENSE("GPL");

static unsigned long target_pfn;
static unsigned int target_offset;
static unsigned int expected_value;

module_param(target_pfn, ulong, 0444);
module_param(target_offset, uint, 0444);
module_param(expected_value, uint, 0444);

static int __init verify_pfn_value_init(void) {
	phys_addr_t phys;
	phys_addr_t page_base;
	void *mapped;
	u8 value;

	pr_info("开始加载 verify_pfn_value 模块!\n");
	pr_info("姓名 : Yixuan Xie\n");
	pr_info("学号 : 241250027\n");

	if (target_offset >= PAGE_SIZE) {
		pr_err("参数错误: target_offset = 0x%x 超出页大小 0x%lx\n",
		       target_offset, PAGE_SIZE);
		return -EINVAL;
	}

	if (!pfn_valid(target_pfn)) {
		pr_err("参数错误: target_pfn = 0x%lx 不是有效 PFN\n", target_pfn);
		return -EINVAL;
	}

	phys = ((phys_addr_t)target_pfn << PAGE_SHIFT) + target_offset;
	page_base = (phys_addr_t)target_pfn << PAGE_SHIFT;

	pr_info("目标 PFN = 0x%lx\n", target_pfn);
	pr_info("页内偏移 = 0x%x\n", target_offset);
	pr_info("对应物理地址 = 0x%lx\n", (unsigned long)phys);

	mapped = memremap(page_base, PAGE_SIZE, MEMREMAP_WB);
	if (!mapped) {
		pr_err("memremap 失败: 无法映射物理页 0x%llx\n",
		       (unsigned long long)page_base);
		return -ENOMEM;
	}

	value = *((u8 *)mapped + target_offset);
	pr_info("读取到的字节值 = %u\n", value);

	if (value == (u8)expected_value)
		pr_info("验证成功: 该位置的值等于 %u\n", expected_value);
	else
		pr_err("验证失败: 期望值 = %u, 实际值 = %u\n",
		       expected_value, value);

	memunmap(mapped);
	return 0;
}

static void __exit verify_pfn_value_exit(void)
{
	pr_info("verify_pfn_value 模块已卸载!\n");
}

module_init(verify_pfn_value_init);
module_exit(verify_pfn_value_exit);
