#include "process.h"

void edos_process_table_init(edos_process_table_t *table) {
    if (!table) return;
    for (unsigned int i = 0; i < EDOS_PROCESS_MAX; ++i) {
        table->processes[i].task_id = 0;
        table->processes[i].user_space = (edos_paging_space_t *)0;
        table->processes[i].owns_user_space = 0;
        table->processes[i].active = 0;
    }
    table->initialized = 1;
}

int edos_process_create(edos_process_table_t *table,
                        ed_u64 task_id,
                        edos_paging_space_t *user_space,
                        int owns_user_space) {
    if (!table || !table->initialized || !task_id) return -1;
    if (owns_user_space && !user_space) return -1;
    if (user_space && !user_space->initialized) return -1;

    /* Reject duplicate task ids. */
    for (unsigned int i = 0; i < EDOS_PROCESS_MAX; ++i) {
        if (table->processes[i].active &&
            table->processes[i].task_id == task_id)
            return -1;
    }

    for (unsigned int i = 0; i < EDOS_PROCESS_MAX; ++i) {
        edos_process_t *p = &table->processes[i];
        if (!p->active) {
            p->task_id = task_id;
            p->user_space = user_space;
            p->owns_user_space = owns_user_space ? 1 : 0;
            p->active = 1;
            return (int)i;
        }
    }
    return -1;
}

edos_process_t *edos_process_find_by_task(edos_process_table_t *table,
                                          ed_u64 task_id) {
    if (!table || !table->initialized || !task_id) return (edos_process_t *)0;
    for (unsigned int i = 0; i < EDOS_PROCESS_MAX; ++i) {
        if (table->processes[i].active &&
            table->processes[i].task_id == task_id)
            return &table->processes[i];
    }
    return (edos_process_t *)0;
}

int edos_process_reap(edos_process_table_t *table,
                      edos_scheduler_t *scheduler,
                      ed_u64 task_id,
                      edos_paging_free_fn free_page,
                      void *opaque) {
    if (!table || !table->initialized || !task_id) return 0;

    edos_process_t *proc = edos_process_find_by_task(table, task_id);
    if (!proc) return 0;

    /* Prefer the task to be EXITED before we tear down its address space. */
    if (scheduler && scheduler->initialized) {
        edos_task_t *task = (edos_task_t *)0;
        for (unsigned int i = 0; i < EDOS_SCHEDULER_MAX_TASKS; ++i) {
            if (scheduler->tasks[i].id == task_id &&
                scheduler->tasks[i].state != EDOS_TASK_UNUSED) {
                task = &scheduler->tasks[i];
                break;
            }
        }
        if (task) {
            if (task->state == EDOS_TASK_RUNNING) return 0; /* still running */
            if (task->state != EDOS_TASK_EXITED) {
                /* Force EXITED so the slot can be reused by the scheduler. */
                if (!edos_task_set_state(scheduler, task_id, EDOS_TASK_EXITED))
                    return 0;
            }
            if (scheduler->current_id == task_id)
                scheduler->current_id = 0;
        }
    }

    if (proc->owns_user_space && proc->user_space) {
        if (!free_page) return 0;
        if (!edos_paging_release_user_tables(proc->user_space, free_page, opaque))
            return 0;
        proc->user_space = (edos_paging_space_t *)0;
        proc->owns_user_space = 0;
    }

    proc->task_id = 0;
    proc->user_space = (edos_paging_space_t *)0;
    proc->owns_user_space = 0;
    proc->active = 0;
    return 1;
}
