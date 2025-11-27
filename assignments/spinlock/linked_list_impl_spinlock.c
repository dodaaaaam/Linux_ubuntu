#include <linux/list.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/timekeeping.h>   // getrawmonotonic()
#include <linux/delay.h>
#include "calclock.h"

/* ====== calclock 결과를 누적할 전역 변수 (이 파일 안에서만 관리) ====== */
static unsigned long long insert_time  = 0;
static unsigned long long search_time  = 0;
static unsigned long long delete_time  = 0;
static unsigned long long insert_count = 0;
static unsigned long long search_count = 0;
static unsigned long long delete_count = 0;

/* spinlock_main.c 에서 읽어갈 수 있도록 getter 제공 */
unsigned long long get_insert_time(void)  { return insert_time; }
unsigned long long get_insert_count(void) { return insert_count; }
unsigned long long get_search_time(void)  { return search_time; }
unsigned long long get_search_count(void) { return search_count; }
unsigned long long get_delete_time(void)  { return delete_time; }
unsigned long long get_delete_count(void) { return delete_count; }

/* ====== 리스트 노드 구조체 ====== */
struct my_node {
    int value;
    struct list_head list;
};

/* ====== 전역 리스트 + 전역 spinlock ====== */
static LIST_HEAD(my_list);
static DEFINE_SPINLOCK(list_lock);

/* ---------------------------------------------------------------------- */
/*  Insert                                                                */
/* ---------------------------------------------------------------------- */

void *add_to_list(int thread_id, int range_bound[])
{
    struct timespec localclock[2];
    int start = range_bound[0];
    int end   = range_bound[1];
    int i;
    struct my_node *first = NULL;
    struct my_node *node;

    printk(KERN_INFO "thread #%d range: %d ~ %d\n",
           thread_id, start, end);

    /* === 시간 측정 시작 === */
    getrawmonotonic(&localclock[0]);

    /* === 크리티컬 섹션: 리스트에 노드 삽입 === */
    spin_lock(&list_lock);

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

    spin_unlock(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &insert_time, &insert_count);

    return first;
}

/* ---------------------------------------------------------------------- */
/*  Search                                                                */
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

    spin_lock(&list_lock);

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

    spin_unlock(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &search_time, &search_count);

    printk(KERN_INFO "thread #%d searched range: %d ~ %d\n",
           thread_id, start, end);

    return found;
}

/* ---------------------------------------------------------------------- */
/*  Delete                                                                */
/* ---------------------------------------------------------------------- */

int delete_from_list(int thread_id, int range_bound[])
{
    struct my_node *cur, *tmp;
    struct timespec localclock[2];
    int start = range_bound[0];
    int end   = range_bound[1];

    /* === 시간 측정 시작 === */
    getrawmonotonic(&localclock[0]);

    spin_lock(&list_lock);

    list_for_each_entry_safe(cur, tmp, &my_list, list) {
        if (cur->value >= start && cur->value <= end) {
            list_del(&cur->list);
            kfree(cur);
        }
    }

    spin_unlock(&list_lock);

    /* === 시간 측정 끝 + calclock === */
    getrawmonotonic(&localclock[1]);
    calclock(localclock, &delete_time, &delete_count);

    printk(KERN_INFO "thread #%d deleted range: %d ~ %d\n",
           thread_id, start, end);

    return 0;
}

