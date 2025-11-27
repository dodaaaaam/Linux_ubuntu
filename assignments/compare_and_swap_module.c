#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

#define NUM_THREADS 4
#define NUM_ITER    4   

static struct task_struct *threads[NUM_THREADS];
static int counter = 0;

// CAS 기반 counter++
static void cas_inc(int *ptr)
{
    int old, new;

    do {
        old = *ptr;
        new = old + 1;
    } while (!__sync_bool_compare_and_swap(ptr, old, new));
}

// 스레드 함수
static int compare_and_swap_function(void *data)
{
    long tid = (long)data;
  
    int i;
    for (i = 0; i < NUM_ITER && !kthread_should_stop(); i++) {
        cas_inc(&counter);
        printk(KERN_INFO "pid[%ld]  compare_and_swap_function: counter: %d\n", tid, counter);
        msleep(10);
    }

    return 0;
}

// 모듈 init
static int __init compare_and_swap_module_init(void)
{
    int i;

    printk(KERN_INFO "compare_and_swap_module_init: Entering Compare and swap Module!\n");

    counter = 0;

    for (i = 0; i < NUM_THREADS; i++) {
        threads[i] = kthread_run(compare_and_swap_function,
                                 (void *)(long)i,
                                 "cas_thread_%d", i);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "failed to create thread %d\n", i);
            threads[i] = NULL;
        }
    }

    return 0;
}

// 모듈 cleanup
static void __exit compare_and_swap_module_cleanup(void)
{
    printk(KERN_INFO "compare_and_swap_module_cleanup: Exiting Compare and Swap Module!\n");
}

module_init(compare_and_swap_module_init);
module_exit(compare_and_swap_module_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("your_name");
MODULE_DESCRIPTION("Compare-and-Swap atomic example");


