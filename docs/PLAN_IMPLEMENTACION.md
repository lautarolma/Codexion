# PLAN DE IMPLEMENTACIÓN — Codexion (EN v1.5)

**Estado:** plan previo a codificar.
**Diseño:** `docs/ARCHITECTURE.md`.
**Requisitos:** `docs/SPECS.md`.
**Fuente de verdad:** `docs/Codexion-Subject-v1.5-EN.md`.
**Fecha:** 2026-12-04.

> Este plan es incremental: cada fase deja el repo compilando (cuando aplica) y con un commit
> conventional. No se escribe todo de una y se reza.

## Convención de retorno (módulos)

- **Predicado / acción sí-no** ("¿pude?", "¿es válido?", "¿hay elemento?") → tipo `bool` (`true` = éxito/sí, `false` = fallo/no).
- **Operación / status** (estilo comando/syscall, orquesta pasos o reporta error) → `int` (`0` = éxito, `-1` = error).
- En fronteras con pthread (devuelve `0` en éxito), traducir a la convención del módulo y dejar comentario corto en el header.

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

- [x] `coder.c/.h` (+ `coder_state.c`, `coder_sleep.c`): `coder_routine(void *arg)`.
- [x] Ciclo: acquire → log take (x2) → `COMPILING` + `last_compile_start` + `signal` →
      log compiling → sleep compile → release → `compiles_done++` → log debugging →
      sleep debug → log refactoring → sleep refactor → repetir.
- [x] Condición de objetivo: al llegar todos a `compiles_required`, setear `stop`.
- [x] Chequeo de `stop` al inicio de cada vuelta y en los waits.

**Salida:** N coders compilan, loguean y respetan el cupo.

---

## Fase 6 — Monitor, burnout y stop

Dependencias: Fases 1, 5.

- [x] `monitor.c/.h`, `monitor_utils.c`: `monitor_routine` + helpers.
- [x] Calcular deadline minimo (`last_compile_start + t_burnout`, fallback `start_ms`); `pthread_cond_timedwait` sobre `state_cond`.
- [x] Al despertar: por cada coder no terminado con `now >= deadline` -> log `burned out`, setear `stop`, soltar `state_mutex`, `broadcast` de `state_cond` y dongles.
- [x] Coder: `broadcast` en `state_cond` al empezar/terminar compile (ya estaba desde F5).
- [ ] Verificar carrera stop-vs-adquisicion/compile (F4/F5): guards en `take_dongle`, `run_compile` y `coder_begin_compile`. La mutacion de estado suelta `state_mutex` antes del log; el log revalida `stop` internamente. Pendiente de validacion end-to-end en F7.
- [ ] Protocolo de stop completo (join de todos, sin cuelgues): depende de F7 (`sim_init/sim_destroy`, wiring de `main.c`).
- [x] Validar retorno de `pthread_cond_timedwait` (error -> stop = 1 evita loop ocupado).
- [ ] Riesgo documentado: `state_mutex` se sostiene durante `write()` en `log_state`/`log_burned` (~40 bytes a stdout local). El bloqueo del monitor es minimo en practica pero no esta acotado formalmente. Aceptado como tradeoff; revalidar con estres en F8.

**Salida:** burnout detectado dentro de 10 ms (por validar en F7/F8); simulacion termina limpia por objetivo o burnout.

## Fase 7 — Integracion, memoria y shutdown

Dependencias: todas.

- [x] `sim.c`: `sim_init` (mallocs exactos + `N*N` con chequeo de overflow),
      `sim_destroy` (tolera init parcial: si `init_dongles` falla libera su propio array y marca NULL).
- [x] `main.c`: parse -> init -> create monitor -> create coders -> join -> destroy,
      con un unico cleanup por camino (exito o fallo de `pthread_create`).
- [x] Error path de `pthread_create` a mitad: stop + broadcast + wake_dongles + join de creados + destroy.
- [ ] Confirmar integracion del protocolo de stop end-to-end (incluye carrera stop-vs-adquisicion/compile senialada en F6): ningun hilo queda colgado y no hay logs de estado despues de `burned out`. Pendiente de build y test en F8.
- [ ] `make` limpio con `-Wall -Wextra -Werror`: pendiente de compilacion (prohibida por regla del repo).
- [ ] `valgrind --leak-check=full` sin leaks ni errores: pendiente de build y test en F8.

**Salida:** binario `codexion` en la raiz (a verificar); sin leaks (pendiente valgrind).

## Fase 8 — Pruebas

> Nota (2026-12-09): se incorporaron 4 checks rescatados de la guía externa
> (`/home/laviles/External_sources/codexion`, auditada en
> `docs/EXTERNAL_SOURCE_AUDIT.md` y `docs/EXTERNAL_SOURCE_FORENSICS.md`) como
> checklist de pruebas, filtrados por la spec EN v1.5 (fuente de verdad). Se
> descartan por diseño: snippets con bug (F-01, cooldown con `now` indefinido),
> tests opinionados de parsing que chocan con 0.2 (decisión de parsing ya fijada)
> (F-06), remoción/lazy-invalidation en heap innecesaria por invariantes de F3/F4
> (fase 3 scheduler / fase 4 dongles), y cualquier regla basada en v1.2 que no
> cubre tie-breaker EDF ni funciones v1.5 (F-09/F-10).

### Matriz funcional
| Escenario | Comando (ejemplo) | Esperado |
|---|---|---|
| Caso base EDF | `./codexion 5 800 200 200 200 10 5 edf` | 5 coders, cupo 10, orden EDF |
| Caso base FIFO | `./codexion 5 800 200 200 200 10 5 fifo` | orden FIFO |
| `N=1` (determinista) | `./codexion 1 400 200 200 100 3 0 fifo` | según 0.1: toma 1 dongle, bloquea en el 2º, `burned out` ~400 ms (dentro de 10 ms), `exit 0` |
| Cooldown 0 | `... 0 edf` | toma inmediata tras release |
| Tiempos 0 | `./codexion 3 0 0 0 0 2 0 edf` | fases instantáneas, sin crash |
| Cupo 0 | `./codexion 3 800 200 200 200 0 5 edf` | aceptado; objetivo en t=0, salida vacía, `exit 0` (0.3) |
| Args inválidos | `./codexion 3 x ...` | error y `exit != 0` |
| `N` grande | `./codexion 50 2000 100 100 100 100 10 edf` | sin deadlock ni leaks |
| FIFO vs EDF (mismo escenario) | mismo comando/params en `fifo` y en `edf` (calibrar en F8 y guardar el comando) | escenario donde FIFO deja agotar a un coder y EDF permite completar a todos (viable) |

### Pruebas de concurrencia
- [ ] Estrés: repetir 100 veces el caso base, buscar cuelgues.
- [ ] Oráculo de logs (a): nunca dos líneas mezcladas por `write` concurrente.
- [ ] Oráculo de logs (b): por cada `is compiling` hubo exactamente 2 `has taken a dongle` del mismo coder.
- [ ] Oráculo de logs (c): ninguna línea de estado después de `burned out`.
- [ ] Burnout: `t_burnout < t_compile` → todos se agotan, sin deadlock.
- [ ] Burnout simultáneo: `t_burnout` chico con `N` grande.
- [ ] Stop con waiters en cola: nadie queda bloqueado.
- [ ] Cooldown no busy-wait: run con `dongle_cooldown` grande no clava un core al 100% (caza `timedwait` absoluto mal armado).

### Norma
- [ ] Límite de líneas por archivo/función, parámetros, sin `for`/`do-while` si aplica,
      header 42, include guards.
- [ ] Archivos bonus (si hay) también pasan Norma.

**Salida:** tabla de pruebas verde + `valgrind` limpio + Norma OK.

---

## Fase 9 — README y cierre

- [ ] `README.md` en **inglés** (mandatorio en v1.5): descripción, build (`make`),
      uso, argumentos, scheduler, ejemplo. Revalidar contenido contra comportamiento real final (monitor/stop, parsing, etc.).
- [ ] Revisar material visual de arquitectura (`docs/Codexion_Concurrency_and_Memory_Architecture.pdf`, 12 páginas gráficas, foco heap/scheduler/memoria): confirmar que cubre lo esperado para defensa y evaluar compatibilidad de incrustar PNG en README (README puede quedar desbalanceado si se embeben 12 imágenes muy densas; alternativa: 1 imagen resumen + link al PDF).
- [ ] Revisar estructura de `docs/`: decidir si se mantiene en el repo principal o sale como submódulo (nota: el plan lo asumía como submódulo, pero hoy no hay `.gitmodules`; confirmar antes de actuar).
- [ ] Revisar que `docs/` no se toque desde el Makefile.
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
