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

## What landed in this branch

- `kernel/include/process.h` and `kernel/src/process.c`: `edos_process_t` links a scheduler task id to an optional user paging space.
- `edos_process_reap` refuses to tear down a task that is still `RUNNING`. Otherwise it marks the task `EXITED` and, when `owns_user_space` is set, calls `edos_paging_release_user_tables`.
- `kernel/Makefile` links `process.o`.
- `kernel/tests/process_test.c` covers kernel-only create/reap and user-space table release.

## Local verification (not GitHub Actions)

Command:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/include \
  kernel/src/context.c kernel/src/context.S kernel/src/scheduler.c \
  kernel/src/paging.c kernel/src/process.c kernel/tests/process_test.c \
  -o /tmp/ed-os-process-test && /tmp/ed-os-process-test
```

Result: `PROCESS_TESTS_OK` (exit 0). This does not rerun the QEMU BIOS/UEFI smoke tests.

## Explicit limits (honest)

- The Ring 3 boot smoke test does not yet create an `edos_process_t`. The new API is not on the hot path.
- No concurrent multi-process isolation test (two user CR3s, one must not be able to read the other).
- No demand paging, no page-fault recovery, no FPU/SIMD context, no SMP.
- Scheduler preemption is still primarily ring-0 oriented.
- The kernel CI workflow only runs on `arquitectura/0.1`. This branch has not been proven by that workflow.

## Acceptance criteria

### Minimum

- [x] Clear documentation of the process lifecycle contract (this file).
- [x] A process structure that associates a scheduler task with an `edos_paging_space_t`.
- [x] On successful reap of a non-running user process, private page tables are released via `edos_paging_release_user_tables` (host test).
- [ ] Existing unit tests and QEMU smoke paths continue to pass on CI (not run on this branch).

### Stretch

- [x] Host isolation test: two independent user roots map the same virtual address to different physical pages; one root cannot read the other root's extra page, and a write in A leaves B unchanged.
- [ ] Wire the Ring 3 smoke path to `edos_process_create` / `edos_process_reap`.
- [ ] Updated score justification after CI evidence.

## Next concrete code step

1. Attach the process descriptor to the existing Ring 3 smoke path.
2. Add a QEMU test with two actual Ring 3 processes and verify that each runs under its own CR3.

**Kernel score remains about 4.5 / 10** until the isolation test and CI evidence exist. The new code is a foundation, not a finished process model.
