#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

#define NUM_THREADS 4
#define NUM_ITER    4

static struct task_struct *threads[NUM_THREADS];
static int counter = 0;
static int lock = 0;   // 0: unlocked, 1: locked

// ★ Test-and-set 기반 간단 스핀락
static void tas_lock(int *l){
    while (__sync_lock_test_and_set(l, 1)) {
        cpu_relax();   // 바쁜 대기 스핀
    }
}

static void tas_unlock(int *l){
    __sync_lock_release(l);
}

static void tas_inc(int *ptr){
    tas_lock(&lock);
    (*ptr)++;
    tas_unlock(&lock);
}

static int test_and_set_function(void *data){
    long tid = (long)data;

    int i;
    for (i = 0; i < NUM_ITER && !kthread_should_stop(); i++) {
        tas_inc(&counter);
        printk(KERN_INFO "pid[%ld] test_and_set_function: counter: %d\n", tid, counter);
        msleep(10);
    }

    return 0;
}

static int __init test_and_set_module_init(void){
    int i;

    printk(KERN_INFO "test_and_set_module_init: Entering Test-and-set Module!\n");
    counter = 0;
    lock = 0;

    for (i = 0; i < NUM_THREADS; i++) {
        threads[i] = kthread_run(test_and_set_function,
                                 (void *)(long)i,
                                 "tas_thread_%d", i);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "failed to create thread %d\n", i);
            threads[i] = NULL;
        }
    }

    return 0;
}

static void __exit test_and_set_module_cleanup(void){
    printk(KERN_INFO "test_and_set_module_cleanup: Exiting Test-and-set Module!\n");
}

module_init(test_and_set_module_init);
module_exit(test_and_set_module_cleanup);

MODULE_LICENSE("GPL");


