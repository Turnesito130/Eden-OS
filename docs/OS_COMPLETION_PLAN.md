# Eden-OS: roadmap to a usable operating system

This document is the engineering plan for turning the current kernel and service prototypes into a coherent OS. It deliberately distinguishes implemented foundations from hardware-backed, production-ready functionality.

## Current verified project boundaries (2026-12-07)

- Kernel PR #3: user address-space isolation and checked user-memory copies. The PR description explicitly lists scheduler/process lifecycle, stable syscall ABI, page-fault recovery, frame ownership, FPU/SIMD, SMP, stress testing and hardware validation as remaining work.
- Kernel PR #6: Ethernet/ARP/IPv4/UDP parsing and Bluetooth HCI packet/event foundations. It explicitly does **not** yet provide a NIC driver, DMA, DHCP, DNS, TCP, sockets, HTTP, USB/xHCI, L2CAP, pairing or Bluetooth profiles. Therefore it is not yet real Internet or Bluetooth connectivity.
- Eden ID PR #4: account/session and pairing hardening, with production blockers still including passkeys/device-bound credentials, email verification, end-to-end encryption, external security review, TLS deployment, backups and broader rate limiting.
- A web UI or simulator must never be described as native hardware integration.

## Engineering order and completion gates

### 1. Kernel execution and memory safety
1. Stabilize syscall ABI and error conventions.
2. Add page-fault-safe user-copy recovery and guard-page tests.
3. Define physical-frame ownership and reclamation.
4. Implement scheduler, task states, context switching, timers and process exit/reaping.
5. Add FPU/SIMD context management, then SMP only after single-core invariants are tested.
**Exit gate:** deterministic QEMU tests for process creation, scheduling, isolation, faults, cleanup and stress; no unexplained CI failures.

### 2. Storage and filesystem
1. Define block-device interface and asynchronous I/O contract.
2. Implement a read-only filesystem path first, then safe writes.
3. Add journaling or copy-on-write metadata, checksums and mount-time consistency checks.
4. Add quotas, permissions, crash-recovery and power-loss fault injection.
**Exit gate:** corruption/fault-injection tests, clean recovery after simulated interruption, and no data-loss claims without evidence.

### 3. Drivers and device model
1. Formalize driver model, PCI discovery, interrupts, DMA mapping and IOMMU strategy.
2. Prioritize virtio block and virtio-net for reproducible QEMU testing.
3. Add framebuffer/display and input abstractions; then audio.
4. Add USB host controller support before USB Bluetooth transport; camera and other sensors come after stable USB/device permissions.
**Exit gate:** each driver has lifecycle, bounds checking, timeout/error handling, tests and documented supported hardware. QEMU success is not physical-device certification.

### 4. Network and Bluetooth
1. Finish virtio-net/e1000 transmit/receive and DMA-safe ring management.
2. Add DHCP, DNS, TCP, sockets and TLS through a documented network API.
3. Add USB host controller and Bluetooth HCI transport.
4. Add L2CAP, pairing, bonding, security policy and selected profiles.
**Exit gate:** QEMU network tests against a controlled peer, encrypted HTTPS test, and Bluetooth protocol tests. Physical hardware support is reported separately.

### 5. Security model
1. Define users, capabilities, object permissions and least-privilege defaults.
2. Add process isolation, syscall validation, secure boot/update design and secret storage.
3. Add app sandboxing, permission prompts, audit trail and revocation.
4. Complete Eden ID integration only over TLS, with verified recovery and device-bound authentication.
5. Commission independent security review before production claims.
**Exit gate:** threat model, negative tests, key lifecycle and recovery tests; no claim of end-to-end encryption until implemented and independently tested.

### 6. Power and reliability
1. Add monotonic timers, idle accounting and CPU idle states where supported.
2. Add battery/charging interfaces and device power-management hooks.
3. Add suspend/resume only after drivers can quiesce and restore state safely.
4. Measure idle, active and suspend power on real supported hardware.
**Exit gate:** repeatable battery/power measurements and resume stress tests. Emulation cannot validate battery life.

### 7. User experience and system services
1. Define stable app/runtime APIs, windowing/compositor, input, notifications and accessibility.
2. Build Settings, Files, Photos, Camera and Clock as real apps against those APIs.
3. Integrate genuine third-party apps only through supported installation/runtime mechanisms; website shortcuts are labelled as shortcuts, not installed apps.
4. Add update manager, rollback and recovery environment.
**Exit gate:** apps use system services, preserve state, handle permission denial and survive restart/update tests.

### 8. Eden ecosystem
1. Eden ID device enrollment and revocation.
2. Eden Cloud sync protocol with versioning, conflict resolution, offline queue and explicit backup/restore.
3. End-to-end encryption with audited key management.
4. AirTrad local discovery and authenticated encrypted transfer.
5. e-Taber package repository, signing, provenance, sandbox permissions and rollback.
6. Ibi integration through explicit permission-scoped system APIs.
**Exit gate:** multi-device integration tests, account recovery, key-loss scenarios, sync conflict tests and security review.

## Rules for reporting progress

- Keep work on feature branches and open draft PRs; do not merge to `main` without explicit authorization.
- Report exact commit, branch, tests actually run and their result.
- Separate code implemented, CI passed, QEMU-tested and physical-hardware-tested.
- Never award a 10/10 while a gate above is open.
- "Complete" means the relevant exit gate passes, not merely that a module compiles.


## Estado de integración actualizado — 2027-01-01

Este apartado complementa el inventario anterior. Las ramas son propuestas separadas; su existencia no significa que estén integradas en `arquitectura/0.1` ni en `main`.

### Cambios recientes y propuestas abiertas

- **PR #3 — aislamiento de memoria de usuario:** base de la línea Ring 3. La documentación de la rama `kernel/process-isolation-session-2027-01-01` registra una prueba de humo `int 0x80` en QEMU BIOS/UEFI con copia validada de memoria de usuario. Sigue siendo una prueba de humo, no un scheduler de múltiples procesos Ring 3.
- **PR #11 — ciclo de vida de procesos:** rama `kernel/process-isolation-session-2027-01-01`, apilada sobre `kernel/address-space-isolation-v2`. Añade tabla de procesos, reaping condicionado a EXITED, liberación de tablas privadas y pruebas host de aislamiento entre dos espacios. Se ha endurecido EXITED como estado terminal. PR en borrador; CI de los últimos cambios todavía debe terminar.
- **PR #8 — ciclo de vida de tareas:** rama anterior `kernel/process-lifecycle-v1`; revisar solapamientos con PR #11 antes de integrar. No fusionar ambas propuestas a ciegas.
- **PR #6 — conectividad:** rama `kernel/connectivity-foundation`; base de protocolos Ethernet/ARP/IPv4/UDP y fundamentos HCI Bluetooth, no un driver de red ni Internet funcional. Debe integrarse después de estabilizar el árbol base del kernel y continuar con NIC/DMA/DHCP/DNS/TCP/TLS.
- **PR #10 — Eden ID y seguridad:** rama `security/defense-in-depth-v1`. Endurecimiento de URL/orígenes, OIDC y navegador integrado experimental. Los workflows de frontend, backend y host Windows finalizaron correctamente para el commit `51ef9620`; esto no sustituye despliegue TLS, revisión independiente ni prueba manual del host.
- **PR #4 — sincronización y seguridad de cuenta:** revisar junto con PR #10 para evitar dos implementaciones incompatibles de sesiones, recuperación y dispositivos.
- **PR #7 — plan de arquitectura:** conservar como referencia de alcance, pero actualizar sus dependencias cuando se integren los bloques.

### Próximas puertas de aceptación obligatorias

1. Unificar las ramas de kernel en un árbol de integración y ejecutar todo el workflow desde ese único commit.
2. Conectar la tabla de procesos con tareas reales y conmutación de CR3; probar dos tareas Ring 3 concurrentes en QEMU BIOS y UEFI.
3. Definir propiedad de marcos de datos, guard pages, recuperación de page faults en usercopy y ABI de syscalls versionado.
4. Añadir almacenamiento con journal o copy-on-write y pruebas de interrupción/corrupción.
5. Implementar drivers virtio-net y virtio-blk con DMA seguro; después DHCP, DNS, TCP, sockets y TLS.
6. Diseñar modelo de capacidades y sandbox antes de habilitar aplicaciones externas.
7. Desplegar Eden ID solo con TLS, recuperación verificada, MFA/passkeys y gestión de claves probada.
8. Validar en equipos físicos compatibles; QEMU y la compilación Windows no demuestran compatibilidad con Chromebook ni hardware real.

### Regla de integración

No fusionar automáticamente PR #3, #6, #8, #10 u #11. Primero actualizar cada rama sobre una base común, resolver conflictos, ejecutar los workflows completos y revisar el diff combinado. Mantener `main` sin cambios hasta autorización explícita.


### Incrementos implementados después del inventario anterior — 2027-01-01

En la rama `kernel/process-isolation-session-2027-01-01` se han añadido, además del trabajo de aislamiento ya descrito:

- El estado `EXITED` es terminal; el scheduler rechaza intentos de volver a READY, RUNNING o BLOCKED.
- Pruebas host verifican que el scheduler no reutiliza IDs activos cuando el contador de 64 bits desborda.
- El montaje EDFS rechaza nombres de archivo corruptos con separadores de ruta, bytes de control, nombres sin terminador, duplicados o tamaños fuera de límite.
- Se añadió `EDOS_SYSCALL_GET_VERSION` para consultar la versión experimental 1 del ABI.
- La CI del endurecimiento EDFS/VFS y los arranques BIOS/UEFI en QEMU finalizó correctamente: runs 53171712153 y 53171717657.
- Las validaciones del ID wraparound y de la nueva consulta de versión siguen pendientes de finalización en GitHub Actions.

Estos incrementos no cierran las puertas de aceptación principales: no hay aún multitarea real de varios procesos Ring 3, journaling EDFS, SMP, drivers de red/USB, ni pruebas en hardware físico.
