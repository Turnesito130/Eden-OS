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

    freed_pages = 0;
    assert(edos_process_reap(&table, &scheduler, user_task, free_page, 0));
    assert(freed_pages >= 4U);
    assert(!user_space.initialized);
    assert(!edos_process_find_by_task(&table, user_task));
    assert(!edos_task_set_state(&scheduler, user_task, EDOS_TASK_READY));
    ed_u64 recycled_task = edos_task_create(&scheduler, dummy_task, (void *)3);
    assert(recycled_task && recycled_task != user_task);
    assert(edos_scheduler_validate(&scheduler));

    puts("PROCESS_TESTS_OK");
    return 0;
}
