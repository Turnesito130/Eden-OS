# MANUAL GENERAL DEL PROYECTO

> Documento obligatorio para cualquier persona o IA que trabaje en este repositorio. Leerlo antes de editar código. La prioridad es entregar un proyecto real, estable, comprensible y ejecutable en los dispositivos disponibles, no solo una demostración bonita.

## 1. Objetivo, identidad y alcance
- Respeta el nombre, propósito y decisiones ya establecidos del proyecto. No lo rebautices, mezcles con otro repositorio ni cambies su arquitectura por comodidad.
- La descripción específica de este repositorio aparece al final de este documento. Si el código contradice la descripción, inspecciona y documenta la diferencia; no inventes funciones.
- Antes de implementar, inspecciona el árbol de archivos, README, dependencias, historial y pruebas. Identifica qué funciona, qué está incompleto y qué está roto.
- Trabaja por hitos pequeños y completos. Cada hito debe aportar una mejora observable, pruebas y documentación.
- No reemplaces una aplicación existente por una maqueta, captura, página estática o prototipo reducido para aparentar progreso.

## 2. Dispositivo principal: Chromebook / ChromeOS
El objetivo predeterminado es que el usuario pueda probar el proyecto en su Chromebook sin Linux, sin terminal, sin extensiones, sin permisos de administrador y sin pagar.

### Entrega ZIP obligatoria cuando sea técnicamente posible
1. El repositorio debe incluir todos los archivos necesarios para la versión descargable.
2. En GitHub: abrir el repositorio → **Code → Download ZIP** (o usar el ZIP de la rama/versión indicada).
3. En ChromeOS: abrir la aplicación **Archivos** → **Descargas** → seleccionar el ZIP → **Extraer**. Mantener juntos los archivos extraídos y no mover archivos sueltos fuera de su carpeta.
4. Abrir la carpeta extraída y seguir el archivo de inicio indicado, normalmente `index.html`.
5. Si ChromeOS no permite abrir una función desde `file://` (por restricciones de módulos, CORS, workers, audio, almacenamiento o permisos), ofrecer una alternativa probada: GitHub Pages/HTTPS o un paquete estático que no requiera servidor local. No decir que abrir el HTML funciona hasta comprobarlo.
6. Incluir una sección «Problemas en Chromebook» con soluciones sencillas y señales para saber si el problema es del dispositivo, del navegador o del proyecto.

### Reglas de compatibilidad
- No exigir Linux/Crostini, Node, Python, npm, Docker, extensiones ni instalación local para la ruta Chromebook, salvo que se marque claramente como opción avanzada y exista otra ruta simple.
- Preferir HTML/CSS/JavaScript estático y APIs web estándar cuando sean adecuadas.
- Evitar dependencias remotas obligatorias. Si se usa CDN, explicar que necesita Internet y crear fallback o empaquetar la dependencia localmente cuando la licencia lo permita.
- Probar en Chrome/Chromium, resoluciones pequeñas y pantallas táctiles. Teclado y ratón no deben ser la única forma de manejar una app que se quiera usar en móvil/tablet.
- Si una función no es posible en ChromeOS (drivers, kernel nativo, acceso a hardware restringido, software Windows), decirlo claramente y dar el método alternativo más simple.
- Nunca afirmar «compatible con Chromebook» basándose solo en que el código es JavaScript o compila en CI. Debe existir una prueba real o quedar marcado como pendiente de probar.

## 3. Entornos alternativos y requisitos
Cada proyecto debe declarar por separado:
- **Chromebook:** qué se puede ejecutar, cómo y qué limitaciones tiene.
- **Windows:** si se necesita, versión/arquitectura, pasos y si requiere permisos.
- **Internet:** qué funciones funcionan offline y cuáles necesitan conexión.
- **Servicios externos:** nombre, finalidad, coste/cuotas, cuenta necesaria y alternativa.
- **Hardware:** requisitos mínimos, GPU/WebGL, micrófono, altavoces, almacenamiento, etc.
- **Compilación/desarrollo:** herramientas necesarias solo para contribuir; no confundirlas con los requisitos para usar el producto.

Si se requiere Windows/Linux/servidor para compilar, publicar o probar una parte, el usuario debe recibir un ZIP/artifact ya preparado siempre que sea legal y técnicamente posible. No trasladar la complejidad de desarrollo al usuario final.

## 4. Calidad y experiencia
- Interfaz terminada, coherente, responsive, legible y cuidada; nada de controles decorativos que no hacen nada.
- Rendimiento estable en hardware modesto. Evitar bloqueos, consumo excesivo, fugas de memoria y cargas innecesarias.
- Estados claros: inicio, carga, vacío, éxito, error, sin conexión y permisos denegados.
- Accesibilidad básica: contraste, foco visible, etiquetas, navegación por teclado y objetivos táctiles.
- Guardado fiable; indicar dónde se guardan los datos, cómo exportarlos/restaurarlos y qué ocurre al borrar datos del navegador.
- Sonidos/animaciones solo si mejoran la experiencia y tienen controles de volumen, silencio y reducción de movimiento cuando corresponda.
- Diseño original. Las referencias sirven para calidad, no para copiar marcas, código, modelos, música, personajes ni assets protegidos.

## 5. Seguridad, privacidad y costes
- No subir contraseñas, tokens, API keys, certificados, archivos privados ni datos personales a Git.
- Usar variables de entorno/secretos del proveedor para backend; incluir `.env.example` sin valores reales cuando proceda.
- No guardar claves sensibles en localStorage ni incrustarlas en JavaScript público.
- Pedir consentimiento explícito antes de usar cámara, micrófono, ubicación, archivos, cuentas o ejecutar acciones externas.
- Validar entradas, permisos, URLs, archivos y respuestas de servicios externos. Denegar por defecto permisos innecesarios.
- Explicar qué datos salen del dispositivo, a qué servicio, para qué y durante cuánto tiempo.
- Etiquetar cada función como gratuita, con límite gratuito, de pago o dependiente de cuenta. Nunca prometer gratuidad o disponibilidad ilimitada.
- Proporcionar una opción sin cuenta/sin coste cuando sea razonable. No realizar compras, publicar, enviar mensajes ni borrar datos sin autorización.

## 6. Código y arquitectura
- Mantener módulos pequeños, nombres claros, separación entre interfaz, lógica, datos y servicios.
- Evitar duplicación, dependencias abandonadas, código muerto y soluciones improvisadas que rompan otras plataformas.
- Fijar versiones de dependencias y documentar licencias. No añadir una librería pesada si una solución sencilla y mantenible sirve.
- No cambiar formatos de guardado/API sin migración compatible o aviso.
- Mantener configuración de desarrollo separada de producción. No exponer secretos en builds, logs o errores.
- Conservar la estructura y convenciones del repositorio. No borrar archivos, ramas ni funcionalidades existentes por limpieza sin justificarlo.

## 7. Pruebas obligatorias
Antes de considerar terminado un cambio:
1. Pruebas unitarias de la lógica nueva y de casos límite.
2. Pruebas de integración para conexiones, almacenamiento y comunicación entre módulos.
3. Build/lint/typecheck si el proyecto los usa.
4. Prueba de inicio y flujo principal de extremo a extremo.
5. Prueba de errores: sin Internet, datos inválidos, permiso denegado, archivo ausente y recarga.
6. Prueba de rendimiento/responsive en hardware modesto.
7. Prueba en Chromebook real cuando la compatibilidad Chromebook sea un requisito.

Registrar qué se ejecutó y el resultado. Diferenciar siempre:
- **Verificado:** prueba ejecutada y resultado observado.
- **CI/QEMU:** prueba automatizada o emulada; no demuestra funcionamiento en hardware real.
- **No probado:** no se ha ejecutado en ese entorno.
- **Pendiente:** falta una prueba o función.

No falsificar capturas, resultados, benchmarks, compatibilidad ni porcentajes de progreso.

## 8. Estructura mínima de documentación
Mantener actualizado:
- `README.md`: qué es, estado real, capturas si existen, requisitos y comienzo rápido.
- `INSTRUCCIONES_DEL_PROYECTO.md`: este manual y reglas específicas.
- `docs/ESTADO_DEL_PROYECTO.md`: hecho, en curso, bloqueado y siguiente hito.
- `docs/PRUEBAS.md`: pruebas, entorno, fecha y resultado.
- `CHANGELOG.md`: cambios visibles por versión.
- `.env.example`: solo si hay configuración de entorno, sin secretos.

No crear documentos vacíos para aparentar completitud. Si una sección no aplica, marcar «No aplica» y explicar brevemente.

## 9. Flujo de trabajo para cada cambio
1. Leer estas instrucciones y el README.
2. Revisar rama, estado actual, archivos afectados y pruebas existentes.
3. Explicar internamente el objetivo y el riesgo antes de tocar código.
4. Implementar la mejora más pequeña que complete el objetivo.
5. Ejecutar las pruebas relevantes; corregir fallos introducidos.
6. Actualizar documentación, instrucciones de ejecución y limitaciones.
7. Crear commits claros en una rama de trabajo. No sobrescribir trabajo ajeno.
8. No fusionar a `main`, borrar ramas ni publicar/desplegar sin autorización expresa.
9. Entregar resumen con enlaces, archivos cambiados, pruebas reales, pendientes y cómo probar el resultado.

## 10. Criterio de aceptación
Un proyecto no está «terminado» porque abre una pantalla o porque el código parece correcto. Se acepta un hito cuando:
- La función principal se puede usar de principio a fin.
- No rompe las funciones anteriores.
- Tiene controles funcionales, errores manejados y datos protegidos.
- Se puede instalar/abrir siguiendo pasos claros y reproducibles.
- Se ha probado en los entornos que se anuncian, o se declara sin ambigüedad qué falta.
- Otra persona puede descargar el ZIP y entender cómo empezar sin tener que preguntarle al desarrollador.

---

## INSTRUCCIONES ESPECÍFICAS DE ESTE REPOSITORIO

Eden: sistema operativo propio, no una maqueta web presentada como un SO. Objetivo de calidad alto y verificable. Prioridades: kernel real, aislamiento y multitarea Ring 3, memoria, syscalls, seguridad, Eden ID, drivers, sistema de archivos, navegador, servicios, interfaz, e-Taber, Eden Cloud e Ibi. Chromebook puede servir para leer código, editar archivos web y descargar artefactos; no asumir que puede compilar o arrancar el kernel nativo. Usar CI/QEMU para pruebas y distinguirlas de hardware físico. No tocar main ni fusionar PRs sin autorización explícita.

## Nota de mantenimiento
Actualizar esta sección cuando cambie el objetivo, el entorno de ejecución, los requisitos, el estado real o las limitaciones. El README y esta guía deben contar la misma verdad.
