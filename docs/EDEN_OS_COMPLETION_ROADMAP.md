# Eden: hoja de ruta de finalización del sistema operativo

Este documento separa prototipos, código implementado, pruebas automatizadas, emulación y validación en hardware. Una interfaz web no equivale a un servicio nativo y una compilación correcta no demuestra que una función sea segura o funcione en dispositivos físicos.

## Orden de ingeniería y puertas de salida

### 1. Kernel y memoria
- Estabilizar ABI de syscalls y códigos de error.
- Completar aislamiento de procesos, copias seguras de memoria de usuario y recuperación de page faults.
- Definir propiedad y liberación de frames, pilas y espacios de direcciones.
- Probar planificación, cambio de contexto, salida y recolección de procesos.
- Añadir FPU/SIMD y SMP solo después de cerrar invariantes mononúcleo.
- Puerta: pruebas deterministas host/QEMU de creación, aislamiento, fallos, limpieza y estrés.

### 2. Almacenamiento
- Contrato de dispositivos de bloque y E/S.
- Lectura segura antes de habilitar escrituras.
- Integridad, journaling o copy-on-write, cuotas y recuperación ante apagados.
- Puerta: pruebas de corrupción, interrupción y recuperación sin pérdida silenciosa.

### 3. Drivers y hardware
- Modelo de drivers, PCI, interrupciones, DMA y estrategia IOMMU.
- Priorizar virtio-blk y virtio-net para pruebas reproducibles.
- Después: pantalla, entrada, audio y USB/xHCI.
- Puerta: ciclo de vida, límites, timeouts, errores y hardware compatible documentado. QEMU no certifica hardware físico.

### 4. Internet y Bluetooth
- Completar transmisión/recepción NIC y gestión DMA.
- DHCP, DNS, TCP, sockets y TLS mediante una API de red estable.
- USB host y transporte HCI Bluetooth.
- L2CAP, emparejamiento, bonding y perfiles seleccionados.
- Puerta: pruebas QEMU con peer controlado, HTTPS cifrado y pruebas de protocolo Bluetooth. Informar por separado el soporte físico.

### 5. Seguridad y Eden ID
- Usuarios, capacidades, permisos por objeto y mínimo privilegio.
- Sandboxing, validación de syscalls, almacenamiento de secretos y auditoría.
- Passkeys/WebAuthn usando bibliotecas mantenidas; no implementar criptografía propia.
- Verificación y recuperación de cuenta, límites distribuidos y revocación de dispositivos/sesiones.
- Puerta: pruebas negativas, recuperación, rotación de claves y revisión externa antes de cuentas reales.

### 6. Eden Cloud y sincronización
- Paginación completa, sincronización incremental, tombstones y snapshots consistentes.
- Resolución explícita de conflictos, reintentos idempotentes y restauración.
- E2EE con claves controladas por usuario/dispositivo y recuperación diseñada.
- Puerta: pruebas multi-dispositivo, desconexiones, concurrencia, pérdida de claves y backups.

### 7. Escritorio y servicios
- API estable de aplicaciones, ventanas, entrada, notificaciones y accesibilidad.
- Ajustes, Archivos, Fotos, Cámara y Calendario como apps integradas con servicios reales.
- Distinguir apps instaladas de accesos directos web.
- Actualizaciones firmadas, rollback y recuperación.
- Puerta: permisos, persistencia, reinicio y actualización probados.

### 8. Ecosistema Eden
- Eden ID multidispositivo y revocación.
- AirTrad: descubrimiento local y transferencia cifrada autenticada.
- e-Taber: paquetes firmados, procedencia, permisos y rollback.
- Ibi: APIs del sistema con permisos explícitos.
- Puerta: pruebas de integración y revisión de seguridad.

## Reglas de trabajo
- Trabajar en ramas y PRs; no modificar `main` ni fusionar sin autorización explícita.
- Cada cambio debe incluir pruebas de regresión cuando sea viable.
- Informar el commit exacto y distinguir pruebas ejecutadas, CI, QEMU y hardware real.
- No afirmar que una función está lista para producción solo porque compila.
- Las cuentas y datos reales permanecerán deshabilitados hasta superar las puertas de seguridad, despliegue y recuperación.
