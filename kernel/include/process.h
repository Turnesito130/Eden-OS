#ifndef EDOS_PROCESS_H
#define EDOS_PROCESS_H

#include "memory.h"
#include "paging.h"
#include "scheduler.h"

/*
 * Minimal process descriptor for Eden-OS.
 *
 * A process owns at most one user address space. Kernel-only tasks keep
 * user_space == NULL. When owns_user_space is set, edos_process_reap must
 * release the private page tables via edos_paging_release_user_tables.
 *
 * Leaf data frames mapped into the user space remain the caller's
 * responsibility (same contract as edos_paging_release_user_tables).
 */
typedef struct {
    ed_u64 task_id;                 /* scheduler task id, 0 = unused */
    edos_paging_space_t *user_space; /* NULL for kernel-only tasks */
    int owns_user_space;            /* 1 = must release tables on reap */
    int active;                     /* 1 = slot in use */
} edos_process_t;

#define EDOS_PROCESS_MAX 32U

typedef struct {
    edos_process_t processes[EDOS_PROCESS_MAX];
    int initialized;
} edos_process_table_t;

void edos_process_table_init(edos_process_table_t *table);

/*
 * Reserve a process slot and associate it with an existing scheduler task.
 * user_space may be NULL (kernel-only). If user_space is non-NULL and
 * owns_user_space is 1, the process table takes responsibility for releasing
 * the private page tables on reap.
 * Returns the process index (0 .. EDOS_PROCESS_MAX-1) or -1 on failure.
 */
int edos_process_create(edos_process_table_t *table,
                        ed_u64 task_id,
                        edos_paging_space_t *user_space,
                        int owns_user_space);

/*
 * Look up a process by scheduler task id.
 * Returns pointer to the process or NULL.
 */
edos_process_t *edos_process_find_by_task(edos_process_table_t *table,
                                          ed_u64 task_id);

/*
 * Reap a process that is already in EXITED state in the scheduler.
 * - Calls edos_task_reap (if the scheduler provides it) or clears the task
 *   association.
 * - If the process owns a user address space, releases private page tables.
 * - Marks the process slot unused.
 *
 * free_page / opaque are required only when the process owns user tables.
 * Returns 1 on success, 0 on failure (invalid state, release failure, etc.).
 */
int edos_process_reap(edos_process_table_t *table,
                      edos_scheduler_t *scheduler,
                      ed_u64 task_id,
                      edos_paging_free_fn free_page,
                      void *opaque);

#endif /* EDOS_PROCESS_H */
