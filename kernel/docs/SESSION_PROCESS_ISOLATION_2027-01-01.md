# Eden-OS Kernel — Work Session: Process Isolation

**Date:** 2027-01-01  
**Branch:** `kernel/process-isolation-session-2027-01-01`  
**Base:** `kernel/address-space-isolation-v2`  
**Engineer:** Grok  
**Architect review:** pending (ChatGPT)  
**Owner approval:** pending (Pablo)

## Goal of this session

Raise the kernel score by completing a real, testable process lifecycle that correctly ties together:

1. Scheduler task states (READY / RUNNING / BLOCKED / EXITED)
2. Per-process address space (`edos_paging_space_t`)
3. Safe entry/exit from Ring 3
4. Automatic release of private page tables on reap
5. A concrete isolation test between two user processes

We do **not** claim a full multi-process OS. We claim measurable progress on the foundation required by the master specification.

## Current verified capabilities (inherited from base branch)

- `edos_paging_create_user_space` — independent PML4, private lower half, shared kernel upper half (USER bit cleared).
- `edos_paging_copy_from_user` / `edos_paging_copy_to_user` — full walk with PRESENT + USER (+ WRITE) checks; rejects kernel addresses and non-user pages.
- `edos_paging_release_user_tables` — frees only private page-table pages; leaf frames remain caller-owned (documented).
- Syscall path (`int 0x80`) with range validation and chunked safe copy for `WRITE`.
- Smoke test that enters Ring 3, performs `GETPID` + `WRITE` + `EXIT`, and releases user tables.
- Scheduler with create / set-state / pick / switch / block / wake / interrupt-frame preparation.

## Explicit limits (honest)

- No first-class `edos_process_t` structure yet that owns both a task and a paging space.
- `edos_task_reap` does not yet know about or free a process address space.
- No concurrent multi-process isolation test (two user CR3s, one must not be able to read the other).
- No demand paging, no page-fault recovery, no FPU/SIMD context, no SMP.
- Scheduler preemption is still primarily ring-0 oriented.

## Acceptance criteria for this session

### Minimum (must have)

- [ ] Clear documentation of the process lifecycle contract (this file + updates to kernel/README.md).
- [ ] A process structure (or equivalent) that associates a scheduler task with an `edos_paging_space_t`.
- [ ] On successful `reap` of an exited user process, private page tables are released via `edos_paging_release_user_tables`.
- [ ] Existing unit tests and QEMU smoke paths continue to pass (no regression).

### Stretch

- [ ] Simple isolation test: two user processes, process A cannot successfully `copy_from_user` from process B’s private pages.
- [ ] Updated score justification (kernel from ~4.5 toward 5.5+ with evidence).

## Files expected to change

- `kernel/include/` — possible new `process.h` or extensions to `scheduler.h` / `paging.h`
- `kernel/src/` — lifecycle integration, possible small helpers
- `kernel/tests/` — new or extended tests
- `kernel/README.md` — honest status update
- `kernel/docs/` — this session note + any design notes

## Rules for this branch

- No changes to `main`.
- No destructive rewrites of working scheduler or paging code.
- Every functional change must be accompanied by a test or an explicit justification why a test is not yet possible.
- ChatGPT reviews architecture and test design; Grok implements and reports results.

## Next concrete code step

1. Introduce a minimal process descriptor that links task ID + paging space.
2. Extend reap path to release user tables when the process owns one.
3. Keep the existing smoke test green.

---

**Status at creation of this file:** analysis complete, branch created, documentation of current reality written. Implementation of the process descriptor begins next.
