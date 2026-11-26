ifneq ($(KERNELRELEASE),)
    obj-m := proc_mkdir.o
else
    # 自动检测内核源码路径
    KERNELDIR ?= $(shell \
        if [ -d /usr/src/kernels/$(shell uname -r) ]; then \
            echo /usr/src/kernels/$(shell uname -r); \
        elif [ -L /lib/modules/$(shell uname -r)/build ]; then \
            readlink -f /lib/modules/$(shell uname -r)/build; \
        elif [ -d /lib/modules/$(shell uname -r)/source ]; then \
            echo /lib/modules/$(shell uname -r)/source; \
        elif [ -d /usr/src/linux-headers-$(shell uname -r) ]; then \
            echo /usr/src/linux-headers-$(shell uname -r); \
        else \
            echo /root/raspberrypi-kernel; \
        fi)

    PWD := $(shell pwd)

default:
	@if [ ! -d "$(KERNELDIR)" ]; then \
		echo "错误: 内核头文件路径 $(KERNELDIR) 不存在"; \
		echo "请安装对应版本的内核开发包:"; \
		echo "  - EulerOS/openEuler: sudo yum install kernel-devel-$(shell uname -r)"; \
		echo "  - Ubuntu/Debian: sudo apt install linux-headers-$(shell uname -r)"; \
		echo "  - CentOS/RHEL: sudo yum install kernel-devel-$(shell uname -r)"; \
		echo "  - Raspberry Pi OS: sudo apt install raspberrypi-kernel-headers"; \
		exit 1; \
	fi
	$(MAKE) -C $(KERNELDIR) M=$(PWD) modules

clean:
	rm -f *.mod.c *.o *.order *.symvers *.ko *.mod
endif

.PHONY: clean default