obj-m := sema_module.o

sema_module-objs := sema_main.o linked_list_impl_sema.o calclock.o

KDIR := /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(shell pwd) modules

clean:
	$(MAKE) -C $(KDIR) M=$(shell pwd) clean

