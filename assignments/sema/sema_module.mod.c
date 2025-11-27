#include <linux/build-salt.h>
#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(.gnu.linkonce.this_module) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used __section(__versions) = {
	{ 0x4142e96d, "module_layout" },
	{ 0xe7d7e16f, "kmalloc_caches" },
	{ 0xf9a482f9, "msleep" },
	{ 0x53b954a2, "up_read" },
	{ 0x6ed14904, "kthread_create_on_node" },
	{ 0x668b19a1, "down_read" },
	{ 0xc5850110, "printk" },
	{ 0x82f23847, "kthread_stop" },
	{ 0x1edb69d6, "ktime_get_raw_ts64" },
	{ 0xce807a25, "up_write" },
	{ 0x57bc19d2, "down_write" },
	{ 0xdecd0b29, "__stack_chk_fail" },
	{ 0x31bd6524, "wake_up_process" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0xacdaef45, "kmem_cache_alloc_trace" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0x37a0cba, "kfree" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "00B8ADC0DEC4021BFE1FA04");
