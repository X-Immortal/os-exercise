ifneq ($(KERNELRELEASE),)
obj-m := register_newfs.o
else
# 自动检测内核源码路径
KERNELDIR ?= $(shell \
	if [ -d /usr/src/kernels/$(shell uname -r) ]; then \
		echo /usr/src/kernels/$(shell uname -r); \
	elif [ -L /lib/modules/$(shell uname -r)/build ]; then \
		readlink -f /lib/modules/$(shell uname -r)/build; \
	else \
		echo /usr/src/kernels/$(shell uname -r); \
	fi)

PWD := $(shell pwd)

default:
	@if [ ! -d "$(KERNELDIR)" ]; then \
		echo "错误: 内核头文件路径 $(KERNELDIR) 不存在"; \
		echo "请安装 kernel-devel 包: sudo yum install kernel-devel-$(shell uname -r)"; \
		exit 1; \
	fi
	$(MAKE) -C $(KERNELDIR) M=$(PWD) modules

clean:
	rm -f *.mod.c *.o *.order *.symvers *.ko *.mod
endif

.PHONY: clean default