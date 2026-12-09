# SPECS — Codexion (EN v1.5)

**Estado:** especificación de requisitos accionable.
**Fuente de verdad:** `docs/Codexion-Subject-v1.5-EN.md` (transcripción de `en.subject.pdf`, Version 1.5).
**Referencia histórica:** `docs/Codexion-Subjct-12-26.md` (ES v1.0, superseded).
**Fecha:** 2026-12-04.

Este documento traduce el subject v1.5 en requisitos verificables y fija las decisiones de implementación acordadas. Si hay conflicto entre este documento y el subject, **manda el subject v1.5**.

---

## 1. Alcance

Un único programa en C llamado `codexion` que simula coders (hilos POSIX) compitiendo por dongles USB limitados, con arbitraje FIFO/EDF, cooldown y detección de burnout.

---

## 2. Entrega y layout

| Requisito | Valor |
|---|---|
| Programa | `codexion` |
| `Makefile` | En la **raíz** del repo |
| Fuentes `*.c` / `*.h` | En `coders/` (**plano**, decisión propia; v1.5 permite "folder of your choice") |
| Bonus | `*_bonus.{c,h}` si aplica, evaluados aparte |
| Libft | **No autorizada** |
| README | `README.md` en la raíz, **en inglés** |
| Norma | Todo archivo/función propio debe pasar Norma; un error = 0 |

**Funciones auxiliares propias:** permitidas si son C propio, cumplen Norma y solo usan funciones autorizadas. Convención de nombres para auxiliares: prefijo **`aux_`** (ej. `aux_parse_int`, `aux_now_ms`, `aux_sleep_until`). Los módulos de dominio usan sus prefijos (`sim_`, `dongle_`, `sched_`, `coder_`, `monitor_`, `log_`).

---

## 3. Interfaz del programa

Uso:

```
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argumento | Tipo | Regla |
|---|---|---|
| `number_of_coders` | entero | ≥ 1; también es el número de dongles |
| `time_to_burnout` | entero ms | ≥ 0 |
| `time_to_compile` | entero ms | ≥ 0 |
| `time_to_debug` | entero ms | ≥ 0 |
| `time_to_refactor` | entero ms | ≥ 0 |
| `number_of_compiles_required` | entero | ≥ 0 (objetivo global; 0 válido según 0.3) |
| `dongle_cooldown` | entero ms | ≥ 0 |
| `scheduler` | string | exactamente `fifo` o `edf` |

**Validación obligatoria:** rechazar negativos, no enteros, overflow y cualquier scheduler distinto de `fifo`/`edf`. No confiar en `atoi` para validar; usar un parser estricto (`aux_parse_int`).

**Asientos:** coder `1` junto a coder `number_of_coders`; el coder `N` entre `N-1` y `N+1` (circular). Con `number_of_coders == 1`, hay **un solo** dongle.

---

## 4. Tiempo y logging

- Timestamps en **milisegundos**.
- Fuentes permitidas: `gettimeofday` **y** `clock_gettime`. Decisión: usar **`clock_gettime(CLOCK_REALTIME)`** como base única. Motivo: `pthread_condattr_setclock` **no** está autorizado, así que `pthread_cond_timedwait` usa `CLOCK_REALTIME`; usar monotonic obligaría a convertir cada deadline a realtime antes de esperar. Alternativa documentada: monotonic + conversión explícita.
- Formato exacto de estados:
  - `timestamp_in_ms X has taken a dongle`
  - `timestamp_in_ms X is compiling`
  - `timestamp_in_ms X is debugging`
  - `timestamp_in_ms X is refactoring`
  - `timestamp_in_ms X burned out`
- **Serialización:** un mutex protege la salida; dos mensajes nunca se mezclan en una línea.
- **Precisión de burnout:** el log debe salir dentro de **10 ms** del burnout real.

---

## 5. Modelo de concurrencia

- Un **hilo por coder** (`pthread_create`).
- Un dongle entre cada par de coders → `N` dongles.
- Estado de cada dongle protegido por `pthread_mutex_t`; colas de espera con `pthread_cond_t` (permitido).
- **Hilo monitor separado** que detecta burnout y detiene la simulación.
- **Variables globales prohibidas**: el estado se pasa por puntero (ej. `t_sim *`).
- Primitivas de sincronización: `pthread_mutex_t`, `pthread_cond_t` y, si hace falta, un evento propio (*custom event implementation*) documentado en el README.

---

## 6. Adquisición de dongles

- Para compilar, el coder necesita **dos dongles simultáneamente** (izquierdo y derecho).
- **Cooldown obligatorio:** tras liberar un dongle, no puede volver a tomarse hasta que pasen `dongle_cooldown` ms.
- **Arbitraje justo obligatorio** según `scheduler`:
  - `fifo`: se atiende en orden de llegada.
  - `edf`: se atiende el `deadline` de burnout más próximo, `deadline = last_compile_start + time_to_burnout`.
- **Tie-breaker EDF (decisión propia, obligatorio por v1.5):**
  1. Menor `deadline` primero.
  2. Si empatan: `coder_id` ascendente (determinismo total).
  - Claves **inmutables** durante la vida del elemento en el heap (`deadline` snapshot + `coder_id`); no usar contadores mutables como `compiles_done` en el comparador.
- **Heap propio obligatorio** para FIFO/EDF (sin priority queue de librería estándar). El comparador debe implementar el tie-breaker completo.
- **Liveness:** bajo `edf`, ningún coder debe sufrir starvation ni burnout si los parámetros son viables.

---

## 7. Máquina de estados y parada

- Ciclo por coder: `compilar → depurar → refactorizar → (re-adquirir dongles inmediatamente)`.
- La simulación termina cuando:
  - un coder se agota (burnout), **o**
  - todos compilaron al menos `number_of_compiles_required` veces.
- El monitor es quien señala la parada global; todos los hilos convergen a un mismo shutdown.

---

## 8. Memoria

- Sin fugas: toda memoria del heap se libera correctamente.
- Recomendado (arena degenerada): preasignar en `init` bloques de tamaño exacto y liberar en un único `cleanup` tras `pthread_join`:
  - `coders[N]`, `dongles[N]`, heap de scheduling acotado por `O(N)` (cota conservadora: un coder puede esperar por dos dongles).
- Sin `realloc` en caliente ni cursor compartido entre hilos.
- Si se usan arenas de scratch, deben ser **por hilo** y reseteadas por operación; nunca liberar la estructura de un coder antes del shutdown global.

---

## 9. Build

- Compilador: `cc`.
- Flags: `-Wall -Wextra -Werror -pthread`.
- Reglas del Makefile: `$(NAME)`, `all`, `clean`, `fclean`, `re`.
- Sin relinking innecesario.
- El `Makefile` (raíz) compila `coders/*.c`.

---

## 10. README (inglés, raíz)

Primera línea, en cursiva y exacta:

> *This project has been created as part of the 42 curriculum by `<login1>`[, `<login2>`[, `<login3>`[...]]].*

Secciones mínimas:

- **Description**: objetivo y panorama.
- **Instructions**: build/instalación/ejecución con argumentos.
- **Resources**: referencias clásicas + uso de IA (para qué tareas y en qué partes).
- **Blocking cases handled**: deadlock y condiciones de Coffman, starvation, **cooldown**, detección precisa de burnout, serialización del log y **tie-breaker EDF**.
- **Thread synchronization mechanisms**: `pthread_mutex_t`, `pthread_cond_t`, custom event; cómo coordinan dongles/log/monitor; ejemplos de prevención de carreras y comunicación thread-safe coder↔monitor.

---

## 11. Norma y funciones autorizadas

Lista exacta permitida (v1.5):

```
pthread_create, pthread_join, pthread_mutex_init, pthread_mutex_lock,
pthread_mutex_unlock, pthread_mutex_destroy, pthread_cond_init,
pthread_cond_wait, pthread_cond_timedwait, pthread_cond_signal,
pthread_cond_broadcast, pthread_cond_destroy, gettimeofday, clock_gettime,
usleep, write, malloc, free, printf, fprintf, strcmp, strlen, atoi, memset
```

- `libft`: **No**.
- No usar `pthread_cond_signal` sin garantizar que el despertado es el correcto; si hay riesgo, preferir `pthread_cond_broadcast`.

---

## 12. Criterios de aceptación

- [ ] `./codexion` rechaza args inválidos (negativos, no enteros, overflow, scheduler inválido).
- [ ] `N` hilos coder + 1 hilo monitor.
- [ ] `N` dongles (1 si `N == 1`); dos dongles simultáneos para compilar.
- [ ] Cooldown respetado por dongle.
- [ ] FIFO: orden de llegada.
- [ ] EDF: menor deadline; empate por `coder_id` ascendente.
- [ ] Log serializado, formato exacto, burnout dentro de 10 ms.
- [ ] Parada por burnout o por objetivo de compilaciones.
- [ ] Sin variables globales.
- [ ] Sin leaks (valgrind limpio).
- [ ] Compila con `-Wall -Wextra -Werror -pthread`, sin relink.
- [ ] Pasa Norma.
- [ ] README en inglés con todas las secciones.

---

## 13. Mapa de cambios ES v1.0 → EN v1.5

| Tema | ES v1.0 (histórico) | EN v1.5 (vigente) |
|---|---|---|
| Versión | 1.0 | **1.5** |
| Layout | `Makefile`, `*.c`, `*.h` en `coders/` | `Makefile` en raíz; fuentes en carpeta a elección (elegimos `coders/` plano) |
| README | inglés recomendado | **inglés obligatorio** |
| Funciones | sin `pthread_cond_signal` / `clock_gettime` | **incluye ambas** |
| EDF | sin desempate | **tie-breaker obligatorio** |
| Args / cooldown / scheduler / heap / monitor / log serializado / no leaks | ya presentes | sin cambios de fondo |

---

## 14. Supuestos y decisiones cerradas

- `coders/` plano, auxiliares con prefijo `aux_` (confirmado).
- Tie-breaker EDF: `deadline` ↑ → `coder_id` ↑ (confirmado).
- Fuente de tiempo: `CLOCK_REALTIME` (decisión de diseño; `gettimeofday` sigue permitido). Motivo: `pthread_condattr_setclock` no está autorizado (§4).
- `pthread_cond_signal` habilitado, pero la convención de seguridad es `broadcast` salvo prueba de corrección.
- 0.1 `N == 1`: toma el único dongle, bloquea en el segundo inexistente y se agota → `exit 0`.
- 0.2 Parsing: acepta un `+` inicial y whitespace inicial tipo `atoi`; overflow-safe; rechaza `+`, `-5`, `42x`, `42 `.
- 0.3 `compiles_required == 0`: válido; objetivo en `t = 0` → salida vacía y `exit 0`.
- 0.4 Monitor: `timedwait` + fallback `usleep(1000)`; base `CLOCK_REALTIME` con guardas.
- Detalle ampliado en `docs/ARCHITECTURE.md` §17.
