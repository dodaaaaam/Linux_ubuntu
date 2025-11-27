#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

#define NUM_THREADS 4
#define NUM_ITER    4

static struct task_struct *threads[NUM_THREADS];
static int counter = 0;

// ★ Fetch-and-add 기반 counter++
static void faa_inc(int *ptr)
{
    __sync_fetch_and_add(ptr, 1);
}

static int fetch_add_function(void *data)
{
    long tid = (long)data;

    int i;
    for (i = 0; i < NUM_ITER && !kthread_should_stop(); i++) {
        faa_inc(&counter);
        printk(KERN_INFO "pid[%ld] fetch_add_function: counter: %d\n", tid, counter);
        msleep(10);
    }

    return 0;
}

static int __init fetch_add_module_init(void)
{
    int i;

    printk(KERN_INFO "fetch_add_module_init: Entering Fetch-and-add Module!\n");
    counter = 0;

    for (i = 0; i < NUM_THREADS; i++) {
        threads[i] = kthread_run(fetch_add_function,
                                 (void *)(long)i,
                                 "faa_thread_%d", i);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "failed to create thread %d\n", i);
            threads[i] = NULL;
        }
    }

    return 0;
}

static void __exit fetch_add_module_cleanup(void)
{
    printk(KERN_INFO "fetch_add_module_cleanup: Exiting Fetch-and-add Module!\n");
}

module_init(fetch_add_module_init);
module_exit(fetch_add_module_cleanup);

MODULE_LICENSE("GPL");


