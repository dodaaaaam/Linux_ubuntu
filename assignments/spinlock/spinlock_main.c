#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/time.h>

/* linked_list_impl_spinlock.c 의 리스트 연산 */
void *add_to_list(int thread_id, int range_bound[]);
int   search_list(int thread_id, void *data, int range_bound[]);
int   delete_from_list(int thread_id, int range_bound[]);

/* linked_list_impl_spinlock.c 의 calclock 결과 getter */
unsigned long long get_insert_time(void);
unsigned long long get_insert_count(void);
unsigned long long get_search_time(void);
unsigned long long get_search_count(void);
unsigned long long get_delete_time(void);
unsigned long long get_delete_count(void);

/* ===== 스레드 관련 상수 ===== */
#define NUM_THREADS        4
#define NODES_PER_THREAD   250000

static struct task_struct *threads[NUM_THREADS];
static int thread_ids[NUM_THREADS] = {1, 2, 3, 4};

/* 각 thread_id 에 대해 담당 범위 [start, end] 설정 */
static void set_iter_range(int thread_id, int range_bound[2])
{
    int idx = thread_id - 1;      // thread_id: 1~4 가정
    int start = idx * NODES_PER_THREAD;
    int end   = start + NODES_PER_THREAD - 1;

    range_bound[0] = start;
    range_bound[1] = end;
}

/* ===== 워커 스레드 함수 ===== */
static int work_fn(void *data)
{
    int range_bound[2];
    int thread_id = *(int *)data;
    void *ret;

    set_iter_range(thread_id, range_bound);

    /* Insert / Search / Delete 한 번씩 수행 */
    ret = add_to_list(thread_id, range_bound);
    search_list(thread_id, ret, range_bound);
    delete_from_list(thread_id, range_bound);

    /* kthread_stop() 호출될 때까지 sleep 반복 */
    while (!kthread_should_stop()) {
        msleep(500);
    }

    printk(KERN_INFO "thread #%d stopped!\n", thread_id);
    return 0;
}

/* ===== 모듈 초기화 ===== */
static int __init spinlock_module_init(void)
{
    int i;

    printk(KERN_INFO "spinlock_module_init: Entering Spinlock Module!\n");

    for (i = 0; i < NUM_THREADS; i++) {
        threads[i] = kthread_run(work_fn, &thread_ids[i],
                                 "spinlock_worker/%d", thread_ids[i]);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "failed to create thread #%d\n", thread_ids[i]);
            threads[i] = NULL;
        }
    }

    return 0;
}

/* ===== 모듈 정리 ===== */
static void __exit spinlock_module_cleanup(void)
{
    int i;

    for (i = 0; i < NUM_THREADS; i++) {
        if (threads[i])
            kthread_stop(threads[i]);
    }

    /* 누적된 시간 결과 */
    printk(KERN_INFO
           "spinlock_module_cleanup: Spinlock linked list insert time: %llu ns, count: %llu\n",
           get_insert_time(), get_insert_count());
    printk(KERN_INFO
           "spinlock_module_cleanup: Spinlock linked list search time: %llu ns, count: %llu\n",
           get_search_time(), get_search_count());
    printk(KERN_INFO
           "spinlock_module_cleanup: Spinlock linked list delete time: %llu ns, count: %llu\n",
           get_delete_time(), get_delete_count());

    printk(KERN_INFO "spinlock_module_cleanup: Exiting Spinlock Module!\n");
}

module_init(spinlock_module_init);
module_exit(spinlock_module_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("dodam");
MODULE_DESCRIPTION("Linked list with synchronization - spinlock");

