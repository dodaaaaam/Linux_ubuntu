obj-m := spinlock_module.o

spinlock_module-objs := spinlock_main.o linked_list_impl_spinlock.o calclock.o

KDIR := /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(shell pwd) modules

clean:
	$(MAKE) -C $(KDIR) M=$(shell pwd) clean
