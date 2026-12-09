# PLAN DE IMPLEMENTACIÓN — Codexion (EN v1.5)

**Estado:** plan previo a codificar.
**Diseño:** `docs/ARCHITECTURE.md`.
**Requisitos:** `docs/SPECS.md`.
**Fuente de verdad:** `docs/Codexion-Subject-v1.5-EN.md`.
**Fecha:** 2026-12-04.

> Este plan es incremental: cada fase deja el repo compilando (cuando aplica) y con un commit
> conventional. No se escribe todo de una y se reza.

---

## Fase 0 — Compuerta de decisiones y andamiaje

Antes de escribir lógica hay 4 decisiones abiertas (ver `ARCHITECTURE.md` §17). Se resuelven
**con el usuario** y se registran en `SPECS.md`.

| # | Decisión | Resultado final |
|---|---|---|
| 0.1 | `N == 1` | Toma el único dongle, bloquea en el segundo inexistente y se agota → `exit 0` |
| 0.2 | Parsing `+5` / espacios | Acepta un `+` inicial y whitespace inicial tipo `atoi`; overflow-safe |
| 0.3 | `compiles_required == 0` | Válido; objetivo en `t = 0` → salida vacía y `exit 0` |
| 0.4 | Monitor | `timedwait` + fallback `usleep(1000)`; base `CLOCK_REALTIME` con guardas |

Pasos:

- [x] 0.1–0.4: confirmar y fijar en `SPECS.md`.
- [x] Crear `Makefile` en la raíz: `NAME=codexion`, `CFLAGS=-Wall -Wextra -Werror -pthread`,
      `SRCS=coders/*.c`, `make`, `make clean`, `make re`.
- [x] Crear esqueleto de headers con include guards y el header 42.
- [x] Crear `coders/` (plano) y verificar que `make` corre vacío sin romper.

**Salida:** repo compila un `main` mínimo; decisiones registradas.

---

## Fase 1 — Base: tiempo, formato y log

Dependencias: ninguna.

- [x] `aux_time.c/.h`: `aux_now_ms()` con `clock_gettime(CLOCK_REALTIME)`,
      `aux_ms_to_ts(ms)` → `struct timespec` (clamp negativos), `aux_sleep_until(ms)` en chunks de 50 ms.
- [x] `aux_fmt.c/.h`: `aux_fmt_ll/int/str` en buffer sin `snprintf`.
- [x] `log.c/.h`: `log_state(sim, coder_id, t_logevent)` bajo `log_mutex`, buffer de stack +
      `write(1, ...)` con helper `put_all` (maneja `__wur` y escrituras parciales), timestamp relativo.
- [x] Test manual: las 5 frases con formato `<ts> <id> <frase>` verificadas.
- [x] `sim.h`: modelo de datos completo (enums, waiter, heap, dongle, coder, args, sim).

**Salida:** logs correctos y serializados; sin buffering.

---

## Fase 2 — Parsing y validación

Dependencias: Fase 1 (para mensajes de error).

- [x] `aux_parse.c/.h`: `aux_parse_int(s, &out)` (acepta un `+` inicial y whitespace inicial tipo `atoi`; resto estricto; overflow con `INT_MAX`).
- [x] `parse.c/.h`: exactamente 8 argumentos + programa.
  Orden: `n_coders`, `t_burnout`, `t_compile`, `t_debug`, `t_refactor`,
  `compiles_required`, `cooldown`, `scheduler` (`fifo|edf`).
- [x] Validaciones: `n_coders >= 1`, tiempos `>= 0`, `compiles_required >= 0`
      (0.3: 0 válido), `cooldown >= 0`, scheduler exacto.
- [x] Mensajes de error a `stderr` vía `write(2, ...)`; `parse_args` retorna 0/-1 (el `exit` se hace en `main`, Fase 7).
- [x] Test manual: 11 casos (válidos, `+200`, " 200", `42x`, `+`, `-5`, n=0, cupo 0, scheduler inválido, argc) verificados.

**Salida:** `./codexion` con args inválidos falla limpio; con válidos llena `t_args`.

---

## Fase 3 — Scheduler (heap)

Dependencias: Fase 1.

- [x] `scheduler.c/.h` (API push/pop/peek) + `sched_heap.c/.h` (up/down, comparador): heap binario mínimo.
      Nota: el header se llama `scheduler.h` para no colisionar con el `<sched.h>` del sistema que incluye `pthread.h`.
- [x] Comparador `sched_less` con FIFO (`seq`) y EDF (`deadline` → `coder_id`).
- [x] Test aislado: empujar waiters con deadlines desordenados y verificar orden de salida
      para `fifo` y `edf`, incluidos empates.

**Salida:** heap correcto y determinista; claves inmutables.

---

## Fase 4 — Dongles: estado, cola, acquire/release

Dependencias: Fase 3.

- [x] `dongle.c/.h`: init/destroy de mutex y cond por dongle.
- [x] `dongle_acquire`: encolar (una sola vez), loop con `stop`, cabeza + `available` +
      `cooldown_until`, `timedwait` para cooldown, `wait` si no es cabeza.
- [x] `dongle_release`: `available=1`, `holder=-1`, `cooldown_until=now+cooldown`,
      `broadcast`.
- [x] `acquire_pair` con orden total (menor índice primero) y rollback si stop.
- [x] Caso `N == 1` según decisión 0.1.

**Salida:** adquisición justa y sin deadlock; cooldown respetado.

---

## Fase 5 — Coder

Dependencias: Fases 1, 2, 4.

- [ ] `coder.c/.h`: `coder_routine(void *arg)`.
- [ ] Ciclo: acquire → log take (x2) → `COMPILING` + `last_compile_start` + `signal` →
      log compiling → sleep compile → release → `compiles_done++` → log debugging →
      sleep debug → log refactoring → sleep refactor → repetir.
- [ ] Condición de objetivo: al llegar todos a `compiles_required`, setear `stop`.
- [ ] Chequeo de `stop` al inicio de cada vuelta y en los waits.

**Salida:** N coders compilan, loguean y respetan el cupo.

---

## Fase 6 — Monitor, burnout y stop

Dependencias: Fases 1, 5.

- [ ] `monitor.c/.h`: `monitor_routine`.
- [ ] Calcular deadline mínimo; `pthread_cond_timedwait` sobre `state_cond`.
- [ ] Al despertar: por cada coder no terminado con `now >= deadline` → log `burned out`,
      setear `stop`, soltar `state_mutex`, `broadcast` de `state_cond` y dongles.
- [ ] Coder: `signal/broadcast` en `state_cond` al empezar/terminar compile.
- [ ] Protocolo de stop completo (join de todos, sin cuelgues).

**Salida:** burnout detectado dentro de 10 ms; simulación termina limpia por objetivo o burnout.

---

## Fase 7 — Integración, memoria y shutdown

Dependencias: todas.

- [ ] `sim.c/.h`: `sim_init` (mallocs exactos + `N*N` con chequeo de overflow),
      `sim_destroy` (tolera init parcial).
- [ ] `main.c`: parse → init → create monitor → create coders → join → destroy,
      con un único `cleanup:`.
- [ ] Error path de `pthread_create` a mitad: stop + broadcast + join de creados + destroy.
- [ ] `make` limpio con `-Wall -Wextra -Werror`.
- [ ] `valgrind --leak-check=full` sin leaks ni errores.

**Salida:** binario `codexion` en la raíz; sin leaks.

---

## Fase 8 — Pruebas

### Matriz funcional
| Escenario | Comando (ejemplo) | Esperado |
|---|---|---|
| Caso base EDF | `./codexion 5 800 200 200 200 10 5 edf` | 5 coders, cupo 10, orden EDF |
| Caso base FIFO | `./codexion 5 800 200 200 200 10 5 fifo` | orden FIFO |
| `N=1` | `./codexion 1 800 200 200 200 3 5 edf` | según decisión 0.1 |
| Cooldown 0 | `... 0 edf` | toma inmediata tras release |
| Tiempos 0 | `./codexion 3 0 0 0 0 2 0 edf` | fases instantáneas, sin crash |
| Cupo 0 | `./codexion 3 800 200 200 200 0 5 edf` | aceptado; objetivo en t=0, salida vacía, exit 0 (0.3) |
| Args inválidos | `./codexion 3 x ...` | error y exit ≠ 0 |
| `N` grande | `./codexion 50 2000 100 100 100 100 10 edf` | sin deadlock ni leaks |

### Pruebas de concurrencia
- [ ] Estrés: repetir 100 veces el caso base, buscar cuelgues.
- [ ] Interleaving de logs: nunca dos líneas mezcladas por `write` concurrente.
- [ ] Burnout: `t_burnout < t_compile` → todos se agotan, sin deadlock.
- [ ] Burnout simultáneo: `t_burnout` chico con `N` grande.
- [ ] Stop con waiters en cola: nadie queda bloqueado.

### Norma
- [ ] Límite de líneas por archivo/función, parámetros, sin `for`/`do-while` si aplica,
      header 42, include guards.
- [ ] Archivos bonus (si hay) también pasan Norma.

**Salida:** tabla de pruebas verde + `valgrind` limpio + Norma OK.

---

## Fase 9 — README y cierre

- [ ] `README.md` en **inglés** (mandatorio en v1.5): descripción, build (`make`),
      uso, argumentos, scheduler, ejemplo.
- [ ] Revisar que `docs/` no se toque desde el Makefile (es submódulo).
- [ ] Commit final conventional.

**Salida:** repo entregable.

---

## Orden de commits sugerido (conventional)

1. `chore: add Makefile and project skeleton`
2. `feat: add time, format and logging helpers`
3. `feat: parse and validate arguments`
4. `feat: implement FIFO/EDF scheduler heap`
5. `feat: implement dongle acquire/release with cooldown`
6. `feat: implement coder lifecycle`
7. `feat: implement burnout monitor and stop protocol`
8. `feat: wire simulation init/destroy and main`
9. `test: add functional and stress test matrix`
10. `docs: add English README`

---

## Riesgos del plan

| Riesgo | Mitigación |
|---|---|
| Liveness con hold-and-wait | estrés 100x; fallback a árbitro central |
| Precisión de burnout | test con tolerancia 10 ms; plan B `usleep(1000)` |
| Norma al final | chequear por archivo en cada fase |
| Decisiones 0.x sin cerrar | bloquean Fase 0; no arrancar Fases 4–6 sin ellas |
