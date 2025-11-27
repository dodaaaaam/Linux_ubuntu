#include <linux/list.h>
#include <linux/rwsem.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/timekeeping.h>   // getrawmonotonic()
#include <linux/printk.h>
#include "calclock.h"

/* ====== calclock 결과를 누적할 전역 변수 (sema_main.c 에서 정의) ====== */
extern unsigned long long insert_time, search_time, delete_time;
extern unsigned long long insert_count, search_count, delete_count;

/* ====== 리스트 노드 구조체 ====== */
struct my_node {
    int value;
    struct list_head list;
};

/* ====== 전역 리스트 + 전역 RW semaphore ====== */
static LIST_HEAD(my_list);
static DECLARE_RWSEM(list_lock);
/*
 * RW semaphore 사용:
 *  - 읽기 전용(Search): down_read() / up_read()
 *  - 쓰기(Insert/Delete): down_write() / up_write()
 */

/* ---------------------------------------------------------------------- */
/*  Insert (Write Lock)                                                   */
/* ---------------------------------------------------------------------- */

void *add_to_list(int thread_id, int range_bound[])
{
    struct timespec localclock[2];
    int start = range_bound[0];
    int end   = range_bound[1];
    int i;
    struct my_node *first = NULL;
    struct my_node *node;

    printk(KERN_INFO "sema: thread #%d range: %d ~ %d\n",
           thread_id, start, end);

    /* === 시간 측정 시작 === */
    getrawmonotonic(&localclock[0]);

    /* === 크리티컬 섹션: 리스트에 노드 삽입 (write) === */
    down_write(&list_lock);

    for (i = start; i <= end; i++) {
        node = kmalloc(sizeof(*node), GFP_KERNEL);
        if (!node)
            break;

        node->value = i;
        INIT_LIST_HEAD(&node->list);
        list_add_tail(&node->list, &my_list);

        if (!first)
            first = node;
    }

    up_write(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &insert_time, &insert_count);

    return first;
}

/* ---------------------------------------------------------------------- */
/*  Search (Read Lock)                                                    */
/* ---------------------------------------------------------------------- */

int search_list(int thread_id, void *data, int range_bound[])
{
    struct timespec localclock[2];
    struct my_node *cur = (struct my_node *)data;
    int start = range_bound[0];
    int end   = range_bound[1];
    int found = 0;

    /* === 시간 측정 시작 === */
    getrawmonotonic(&localclock[0]);

    /* 여러 reader 동시 진입 허용 (read lock) */
    down_read(&list_lock);

    if (cur) {
        list_for_each_entry_from(cur, &my_list, list) {
            if (cur->value >= start && cur->value <= end)
                found++;
        }
    } else {
        list_for_each_entry(cur, &my_list, list) {
            if (cur->value >= start && cur->value <= end)
                found++;
        }
    }

    up_read(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &search_time, &search_count);

    printk(KERN_INFO "sema: thread #%d searched range: %d ~ %d, found=%d\n",
           thread_id, start, end, found);

    return found;
}

/* ---------------------------------------------------------------------- */
/*  Delete (Write Lock)                                                   */
/* ---------------------------------------------------------------------- */

int delete_from_list(int thread_id, int range_bound[])
{
    struct my_node *cur, *tmp;
    struct timespec localclock[2];
    int start = range_bound[0];
    int end   = range_bound[1];

    /* === 시간 측정 시작 === */
    getrawmonotonic(&localclock[0]);

    /* 삭제는 쓰기 연산 → write lock */
    down_write(&list_lock);

    list_for_each_entry_safe(cur, tmp, &my_list, list) {
        if (cur->value >= start && cur->value <= end) {
            list_del(&cur->list);
            kfree(cur);
        }
    }

    up_write(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &delete_time, &delete_count);

    printk(KERN_INFO "sema: thread #%d deleted range: %d ~ %d\n",
           thread_id, start, end);

    return 0;
}

