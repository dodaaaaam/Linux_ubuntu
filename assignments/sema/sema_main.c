#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/printk.h>

/* linked_list_impl_sema.c 에서 제공하는 리스트 연산 함수들 */
void *add_to_list(int thread_id, int range_bound[]);
int   search_list(int thread_id, void *data, int range_bound[]);
int   delete_from_list(int thread_id, int range_bound[]);

/* 시간/카운트 전역 변수: calclock 에서 누적 */
unsigned long long insert_time  = 0;
unsigned long long search_time  = 0;
unsigned long long delete_time  = 0;
unsigned long long insert_count = 0;
unsigned long long search_count = 0;
unsigned long long delete_count = 0;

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

    printk(KERN_INFO "sema_module: thread #%d stopped!\n", thread_id);
    return 0;
}

/* ===== 모듈 초기화 ===== */
static int __init sema_module_init(void)
{
    int i;

    printk(KERN_INFO "sema_module_init: Entering RW Semaphore Module!\n");

    insert_time  = 0;
    search_time  = 0;
    delete_time  = 0;
    insert_count = 0;
    search_count = 0;
    delete_count = 0;

    for (i = 0; i < NUM_THREADS; i++) {
        threads[i] = kthread_run(work_fn, &thread_ids[i],
                                 "sema_worker/%d", thread_ids[i]);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "sema_module: failed to create thread #%d\n", thread_ids[i]);
            threads[i] = NULL;
        }
    }

    return 0;
}

/* ===== 모듈 정리 ===== */
static void __exit sema_module_cleanup(void)
{
    int i;

    for (i = 0; i < NUM_THREADS; i++) {
        if (threads[i])
            kthread_stop(threads[i]);
    }

    /* 누적된 시간 결과 출력 */
    printk(KERN_INFO
           "sema_module_cleanup: RW semaphore linked list insert time: %llu ns, count: %llu\n",
           insert_time, insert_count);
    printk(KERN_INFO
           "sema_module_cleanup: RW semaphore linked list search time: %llu ns, count: %llu\n",
           search_time, search_count);
    printk(KERN_INFO
           "sema_module_cleanup: RW semaphore linked list delete time: %llu ns, count: %llu\n",
           delete_time, delete_count);

    printk(KERN_INFO "sema_module_cleanup: Exiting RW Semaphore Module!\n");
}

module_init(sema_module_init);
module_exit(sema_module_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("dodam");
MODULE_DESCRIPTION("Linked list with synchronization - RW semaphore");

