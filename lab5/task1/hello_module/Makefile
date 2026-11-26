# obj-m 指定要编译成模块的目标文件
obj-m += hello_module.o

# 获取当前运行内核的构建目录
KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
# -C 切换到内核源码目录，M=$(PWD) 回到当前目录编译
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean