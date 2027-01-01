#include <assert.h>
#include <stdio.h>
#include "process.h"

#define TEST_PAGES 16U
static ed_u64 pages[TEST_PAGES][512];
static unsigned int allocated;
static unsigned int freed_pages;

static void dummy_task(void) {}

static ed_u64 alloc_page(void *opaque) {
    (void)opaque;
    if (allocated >= TEST_PAGES) return EDOS_PAGING_INVALID;
    return (ed_u64)(allocated++) * 4096ULL;
}

static int free_page(ed_u64 physical, void *opaque) {
    (void)opaque;
    if ((physical & 4095ULL) || physical / 4096ULL >= TEST_PAGES) return 0;
    ++freed_pages;
    return 1;
}

static ed_u64 *phys_to_virt(ed_u64 physical, void *opaque) {
    (void)opaque;
    if ((physical & 4095ULL) || physical / 4096ULL >= TEST_PAGES) return 0;
    return pages[physical / 4096ULL];
}

int main(void) {
    edos_scheduler_t scheduler;
    edos_process_table_t table;
    edos_scheduler_init(&scheduler);
    edos_process_table_init(&table);

    ed_u64 kernel_task = edos_task_create(&scheduler, dummy_task, (void *)1);
    assert(kernel_task);
    int kernel_slot = edos_process_create(&table, kernel_task, 0, 0);
    assert(kernel_slot == 0);
    assert(edos_process_create(&table, kernel_task, 0, 0) < 0);
    assert(edos_process_find_by_task(&table, kernel_task)->task_id == kernel_task);
    assert(!edos_process_find_by_task(&table, kernel_task)->owns_user_space);
    /* READY/BLOCKED are not exits and must not be reaped. */
    assert(!edos_process_reap(&table, &scheduler, kernel_task, 0, 0));
    assert(edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_BLOCKED));
    assert(!edos_process_reap(&table, &scheduler, kernel_task, 0, 0));
    assert(edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_EXITED));
    assert(edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_EXITED));
    /* EXITED tasks cannot be resurrected into runnable or blocked states. */
    assert(!edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_READY));
    assert(!edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_RUNNING));
    assert(!edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_BLOCKED));
    assert(edos_process_reap(&table, &scheduler, kernel_task, 0, 0));
    assert(!edos_process_find_by_task(&table, kernel_task));
    assert(!edos_task_set_state(&scheduler, kernel_task, EDOS_TASK_READY));
    assert(!edos_process_reap(&table, &scheduler, kernel_task, 0, 0));

    edos_paging_space_t kernel_space, user_space;
    assert(edos_paging_init(&kernel_space, alloc_page, phys_to_virt, 0));
    assert(edos_paging_create_user_space(&user_space, &kernel_space));
    unsigned int allocated_before_map = allocated;
    const ed_u64 user_va = 0x0000000040000000ULL;
    assert(edos_paging_map_4k(&user_space, user_va, 0xb000,
                              EDOS_PAGE_PRESENT | EDOS_PAGE_USER | EDOS_PAGE_WRITE));
    assert(allocated > allocated_before_map);

    /* Two user roots may map the same VA to different private physical pages. */
    edos_paging_space_t other_space;
    assert(edos_paging_create_user_space(&other_space, &kernel_space));
    const ed_u64 other_va = user_va + 4096ULL;
    assert(edos_paging_map_4k(&other_space, user_va, 0xc000,
                              EDOS_PAGE_PRESENT | EDOS_PAGE_USER | EDOS_PAGE_WRITE));
    assert(edos_paging_map_4k(&other_space, other_va, 0xd000,
                              EDOS_PAGE_PRESENT | EDOS_PAGE_USER | EDOS_PAGE_WRITE));
    pages[11][0] = 0x41U;
    pages[12][0] = 0x42U;
    pages[13][0] = 0x43U;
    unsigned char value_a = 0, value_b = 0;
    assert(edos_paging_copy_from_user(&user_space, &value_a, user_va, 1));
    assert(edos_paging_copy_from_user(&other_space, &value_b, user_va, 1));
    assert(value_a == 0x41U && value_b == 0x42U);
    /* A must not read B's second private page, even though B mapped it. */
    assert(!edos_paging_copy_from_user(&user_space, &value_a, other_va, 1));
    /* A write to A's mapping must not alter B's frame at the same virtual address. */
    value_a = 0x55U;
    assert(edos_paging_copy_to_user(&user_space, user_va, &value_a, 1));
    assert(pages[11][0] == 0x55U && pages[12][0] == 0x42U);
    assert(edos_paging_copy_from_user(&other_space, &value_b, user_va, 1));
    assert(value_b == 0x42U);

    ed_u64 user_task = edos_task_create(&scheduler, dummy_task, (void *)2);
    assert(user_task && user_task != kernel_task);
    assert(edos_process_create(&table, user_task, &user_space, 1) == 0);
    assert(edos_process_create(&table, user_task, &user_space, 0) < 0);
    /* A running task must not be torn down. */
    assert(edos_task_set_state(&scheduler, user_task, EDOS_TASK_RUNNING));
    assert(!edos_process_reap(&table, &scheduler, user_task, free_page, 0));
    assert(edos_process_find_by_task(&table, user_task));
    assert(user_space.initialized);
    assert(edos_task_set_state(&scheduler, user_task, EDOS_TASK_READY));
    assert(!edos_process_reap(&table, &scheduler, user_task, free_page, 0));
    assert(user_space.initialized && edos_process_find_by_task(&table, user_task));
    assert(edos_task_set_state(&scheduler, user_task, EDOS_TASK_BLOCKED));
    assert(!edos_process_reap(&table, &scheduler, user_task, free_page, 0));
    assert(user_space.initialized);
    assert(edos_task_set_state(&scheduler, user_task, EDOS_TASK_EXITED));
    assert(!edos_task_set_state(&scheduler, user_task, EDOS_TASK_READY));
    assert(!edos_task_set_state(&scheduler, user_task, EDOS_TASK_RUNNING));

    freed_pages = 0;
    assert(edos_process_reap(&table, &scheduler, user_task, free_page, 0));
    assert(freed_pages >= 4U);
    assert(!user_space.initialized);
    assert(!edos_process_find_by_task(&table, user_task));
    assert(!edos_task_set_state(&scheduler, user_task, EDOS_TASK_READY));
    assert(edos_paging_release_user_tables(&other_space, free_page, 0));
    assert(!other_space.initialized);
    ed_u64 recycled_task = edos_task_create(&scheduler, dummy_task, (void *)3);
    assert(recycled_task && recycled_task != user_task);
    assert(edos_scheduler_validate(&scheduler));

    puts("PROCESS_TESTS_OK");
    return 0;
}
