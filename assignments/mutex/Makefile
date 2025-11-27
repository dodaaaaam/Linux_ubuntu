obj-m := mutex_module.o

mutex_module-objs := mutex_main.o linked_list_impl_mutex.o calclock.o

KDIR := /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(shell pwd) modules

clean:
	$(MAKE) -C $(KDIR) M=$(shell pwd) clean

