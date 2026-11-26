#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/timekeeping.h>
#include <linux/math64.h>
#include <linux/errno.h>

#define BUF_SIZE 1024
#define WRITE_TIMES 524288

MODULE_LICENSE("GPL");

static int __init write_disk_init(void)
{
	struct file *fp_write;
	char buf[BUF_SIZE];
	int i;
	loff_t pos = 0;
	u64 start_ns, end_ns, elapsed_us;
	u64 total_bytes = (u64)BUF_SIZE * WRITE_TIMES;
	ssize_t ret;

	pr_info("Start write_to_disk module...\n");

	for (i = 0; i < BUF_SIZE; i++)
		buf[i] = (char)('0' + (i % 10));

	fp_write = filp_open("/home/tmp_file", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (IS_ERR(fp_write)) {
		pr_err("Failed to open file\n");
		return PTR_ERR(fp_write);
	}

	start_ns = ktime_get_ns();

	for (i = 0; i < WRITE_TIMES; i++) {
		ret = kernel_write(fp_write, buf, BUF_SIZE, &pos);
		if (ret < 0) {
			pr_err("kernel_write failed at loop %d, ret=%zd\n", i, ret);
			filp_close(fp_write, NULL);
			return (int)ret;
		}
		if (ret != BUF_SIZE) {
			pr_err("short write at loop %d, ret=%zd\n", i, ret);
			filp_close(fp_write, NULL);
			return -EIO;
		}
	}

	end_ns = ktime_get_ns();
	filp_close(fp_write, NULL);

	elapsed_us = div_u64(end_ns - start_ns, 1000);
	pr_info("Writing to file costs %llu us\n", elapsed_us);

	if (elapsed_us)
		pr_info("Writing speed is %llu MB/s (decimal)\n",
			div_u64(total_bytes, elapsed_us));
	else
		pr_info("Elapsed time too small to calculate speed\n");

	return 0;
}

static void __exit write_disk_exit(void)
{
	pr_info("Exit write_to_disk module...\n");
}

module_init(write_disk_init);
module_exit(write_disk_exit);
