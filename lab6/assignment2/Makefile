obj-m += virt_irq_dev.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

CC := gcc
CFLAGS := -Wall -O2

all: kernel_module user_app

kernel_module:
	$(MAKE) -C $(KDIR) M=$(PWD) CC=gcc-12 modules

user_app: user_app.c
	$(CC) $(CFLAGS) -o user_app user_app.c

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f user_app
