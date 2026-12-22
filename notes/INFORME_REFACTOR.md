# INFORME DE REFACTORIZACIÓN — Codexion

**Estado del documento:** informe de ejecución y guía de defensa.  
**Fecha:** 2026-12-18.  
**Fuente de verdad:** `docs/Codexion-Subject-v1.5-EN.md` (subject v1.5).  
**Criterio de evaluación:** `Intra Projects Codexion Edit.pdf` (planilla 42, raíz del repo; texto extraído con `pdftotext`).  
**Índice de IDs:** `notes/REFERENCIAS.md` (local, gitignored).  
**Diseño original:** `notes/PLAN_REFACTOR.md` (quedó como borrador; este informe actualiza su estado).

> Convención de IDs usada en este documento: RF1 (fase 1 del refactor: modelo de datos), RF2 (fase 2 del refactor: dispatcher), RF3 (fase 3 del refactor: flujo del coder), RF4 (fase 4 del refactor: cooldown limpio), RF5 (fase 5 del refactor: monitor y logging), RF6 (fase 6 del refactor: revalidación integral), F8 (fase 8 del plan de implementación: pruebas).

---

## 1. Resumen ejecutivo

Se reemplazó el modelo original de **adquisición secuencial de dongles** (hold-and-wait / squatting) por un modelo de **concesión atómica del par** gestionado por un dispatcher thread. El heap de espera dejó de estar por dongle y pasó a ser un heap global de requests de par, con una única clave de prioridad por request: `seq` para FIFO y `deadline` para EDF.

Resultado observable:

- Ya no existe el estado “tomé 1 dongle, espero el 2do”.
- El cooldown solo se aplica después de un release real post-compile.
- El orden de preferencia del heap se respeta grant-a-grant en los cuatro casos benchmark de la planilla.
- Medium 400 (`5 3000 200 200 200 10 400 fifo|edf`) completa sin burnout.
- Medium 800 (`5 3000 200 200 200 10 800 fifo|edf`) **`no` es un caso de no-burnout**: la planilla solo pide comparar el orden de grants.
- Suite F8: **27 pass, 0 fail**. Build limpio con `-Wall -Wextra -Werror -pthread`.
- `helgrind` en caso chico: 0 errores. Faltan `drd`, `tsan`, `valgrind --leak-check` y stress 100/200 para cerrar RF6 del todo.

### 1.1 Corrección importante al plan original

`notes/PLAN_REFACTOR.md:30-31` afirmaba:

> “El caso definitorio es Medium con cooldown 800 ... La planilla dice explícitamente que debe completarse sin burnout ("time_to_burnout (3000) is generous").”

Eso es incorrecto. La frase de las líneas 278-279 pertenece al **caso 400**. El caso 800 (líneas 281-284) no exige terminación sin burnout. Ver §7.

---

## 2. Antes vs después

### 2.1 Sistema anterior (diagnóstico)

| Aspecto | Comportamiento viejo |
|---|---|
| Unidad de espera | Un heap por dongle (`t_dongle.waiters`). |
| Adquisición | `dongle_acquire_pair()` tomaba el dongle de menor índice y luego esperaba el otro. |
| Retención | El primer dongle quedaba `available=0` mientras se esperaba el segundo. |
| Cooldown | Se disparaba también en tomas fallidas (`release` del primer dongle). |
| EDF | Solo ordenaba a quienes ya estaban en la cola; el squatter había salido del heap. |
| Logging | `log_state()` mantenía `state_mutex` durante el `write()` a stdout. |

Consecuencias verificadas: bajo cooldown, cada dongle queda inutilizable `cooldown + time_to_compile` ms; la cadena de squatters serializa la ejecución y agota el presupuesto de burnout de un coder que no estaba compilando.

### 2.2 Sistema actual

| Aspecto | Comportamiento nuevo |
|---|---|
| Unidad de espera | Heap global de `t_request { coder_id, seq, deadline }` (`coders/sim.h:32-37`). |
| Adquisición | `dispatch_grants()` concede **ambos** dongles o ninguno (`coders/dispatcher.c:119-142`). |
| Retención | Ninguna. El coder espera en `grant_cond` sin recursos en la mano. |
| Cooldown | Solo en `dongle_release_pair(..., apply_cooldown=true)` post-compile (`coders/dongle.c:54-72`). |
| EDF | Ordena todas las requests vivas en el heap global, con clave `deadline`. |
| Logging | Formateo efímero, `write()` bajo `log_mutex` y fuera de `state_mutex` (`coders/log.c:82-106`). |

Archivos eliminados: `coders/dongle_acquire.c`, `coders/dongle_pair.c`.  
Archivos nuevos: `coders/dispatcher.c`, `coders/dispatcher.h`.

---

## 3. Cambios por fase

### RF1 (fase 1 del refactor: modelo de datos)

- `t_request` en `coders/sim.h:32-37`: `coder_id`, `deadline`, `seq`.
- `t_dongle` gana `reserved` (`coders/sim.h:46-54`), inicializado en `coders/dongle.c:17-27`.
- `t_coder` gana `grant` y `grant_cond` (`coders/sim.h:56-68`).
- `t_sim` gana `requests`, `deferred`, `request_pool`, `grant`-related conds, `next_seq`, `log_closed` (`coders/sim.h:82-104`).
- Se eliminan los heaps por dongle. `coders/scheduler.c` y `coders/sched_heap.c` pasan a operar sobre `t_request`.

Comparador (`coders/sched_heap.c:25-32`):

```c
static bool	sched_less(t_sim *sim, t_request *a, t_request *b)
{
	if (sim->args.scheduler == FIFO)
		return (a->seq < b->seq);
	if (a->deadline != b->deadline)
		return (a->deadline < b->deadline);
	return (a->coder_id < b->coder_id);
}
```

`deadline` se calcula en `coders/dispatcher.c:25-35`:

```c
start = coder->last_compile_start;
if (start == 0)
	start = sim->start_ms;
req->deadline = start + sim->args.t_burnout;
```

**Punto clave:** el ancla del deadline es el **inicio de compile**, no el grant (coherente con el subject: “did not start compiling”).

### RF2 (fase 2 del refactor: dispatcher)

`coders/dispatcher.c` implementa:

- `dispatcher_routine()` (`:219-233`): locking de `state_mutex`, ciclo `dispatch_grants()` → `wait_dispatch()`.
- `fill_request()` (`:25-35`): asigna `seq = sim->next_seq++` y `deadline`.
- `wait_grant_locked()` / `request_wait_grant()` (`:37-62`): push de la request, broadcast de `dispatch_cond`, espera en la condición propia del coder.
- `pair_state()` / `dongle_state()` (`:87-117`): clasifica el par como `PS_BLOCKED`, `PS_COOLING` o `PS_READY`.
- `try_grant()` (`:119-142`): lock de dongles, set de `holder`, signal de `grant_cond`.
- `dispatch_grants()` (`:144-165`): drena el heap en orden de prioridad; concede pares factibles; difiere los no factibles y los reinserta **con la misma clave**.
- `next_cooldown()` / `wait_dispatch()` (`:167-204`): `pthread_cond_timedwait` hasta el próximo vencimiento de cooldown. Sin polling.
- `dispatcher_wake_all()` (`:206-217`): broadcast de todas las `grant_cond` y de `dispatch_cond`; se llama siempre con `state_mutex` tomado.

**Anti-head-of-line:** un request que no puede grantearse no bloquea a los demás; se difiere y vuelve al heap conservando `seq`/`deadline`.

### RF3 (fase 3 del refactor: flujo del coder)

`coders/coder.c:18-38`:

1. `request_wait_grant()`.
2. Si llegó un stop, `dongle_release_pair(..., false)` y salida.
3. `log_state(LOG_TAKEN)` ×2.
4. `coder_begin_compile()` → fija `last_compile_start`, estado `ST_COMPILING`.
5. `coder_sleep()` hasta `last_compile_start + t_compile`.
6. `dongle_release_pair(..., true)` → aplica cooldown.
7. `coder_finish_compile()` → incrementa `compiles_done`, stop si todos terminaron.

Luego debug y refactor (`coders/coder.c:53-56`).

`coders/coder_state.c:47-61` fija el ancla del deadline **bajo `state_mutex`** antes de loguear `is compiling`.

### RF4 (fase 4 del refactor: cooldown limpio)

`coders/dongle.c:54-72`:

```c
void	dongle_release_pair(t_sim *sim, t_coder *coder, bool apply_cooldown)
```

- `apply_cooldown=true`: release post-compile → `cooldown_until = now + sim->args.cooldown`.
- `apply_cooldown=false`: abort/stop → `cooldown_until = now` (sin castigo).
- `pick_order()` garantiza lock ascendente de dongles.
- Broadcast de `dispatch_cond` bajo `state_mutex` para disparar la nueva pasada.

### RF5 (fase 5 del refactor: monitor y logging)

- `log_state()` (`coders/log.c:82-94`): chequea `stop` bajo `state_mutex`, formatea fuera, escribe bajo `log_mutex`. Nunca hace I/O con `state_mutex`.
- `log_burned()` (`coders/log.c:96-106`): setea `log_closed=1` y escribe la línea final bajo `log_mutex`. Garantiza que `burned out` sea la última línea.
- `handle_burnout()` (`coders/monitor.c:20-30`): captura `now` **antes** de soltar `state_mutex`, setea `stop`, despierta monitor/dispatcher/coders, suelta el lock y recién llama a `log_burned()`.

### RF6 (fase 6 del refactor: revalidación integral)

Hecho:

- `make` limpio.
- `SKIP_BUILD=1 bash tests/run_tests.sh` → 27/27.
- Benchmarks de planilla (ver §7).
- Barrido de 36 configuraciones (N=2..7, cooldown 0/200/500, fifo/edf) sin cuelgues.
- `helgrind` en `3 1000 50 20 20 2 100 fifo`: 0 errores.

Pendiente para cerrar RF6 del todo:

- `valgrind --tool=drd`.
- Build con `-fsanitize=thread` y ejecución.
- `valgrind --leak-check=full`.
- Stress con 100/200 coders.

---

## 4. Contrato de concurrencia (no negociable)

### 4.1 Jerarquía de locks

```
state_mutex  →  dongle(s) en orden ascendente de ID  →  log_mutex
```

- El dispatcher es el único que lockea dongles, y lo hace bajo `state_mutex`.
- `log_state()` **no** mantiene `state_mutex` durante `write()`.
- `log_burned()` se llama después de soltar `state_mutex`.
- `dispatcher_wake_all()` se llama con `state_mutex` tomado.
- `dongle_release_pair()` toma `state_mutex` y dentro lockea los dongles en orden ascendente.

### 4.2 Invariantes

1. Todo `is compiling` está precedido por exactamente dos `has taken a dongle` del mismo coder.
2. Ningún dongle está en manos de dos coders simultáneamente.
3. `burned out` es siempre la última línea y surge dentro de los 10 ms del vencimiento real.
4. Nunca se aplica cooldown a un release abortado.
5. El par se concede todo-o-nada: no existe halfway state.
6. `seq` se asigna bajo `state_mutex`; es único y no se reutiliza.

---

## 5. Flujo completo de un compile

```
coder thread                dispatcher thread              monitor thread
------------                -----------------              --------------
request_wait_grant()
  push t_request(seq, deadline)
  broadcast(dispatch_cond)
  wait(grant_cond)
                            dispatch_grants()
                              pop en orden de clave
                              pair_state()
                              mark_taken(a,b)
                              signal(grant_cond)
  LOG_TAKEN ×2
  coder_begin_compile()
    last_compile_start = now
  LOG_COMPILING
  sleep(t_compile)
  dongle_release_pair(true)
    available=1, cooldown_until=now+cd
    broadcast(dispatch_cond)
  coder_finish_compile()
  LOG_DEBUGGING → sleep
  LOG_REFACTORING → sleep
  vuelve a request_wait_grant()
                                                            check deadlines
                                                            si vence → stop + log_burned
```

---

## 6. El fix de starvation (Medium 400)

### 6.1 Causa raíz

El anti-head-of-line permitía grantear un request más nuevo cuando el request más viejo estaba bloqueado **solo por cooldown**. Como los dos dongles de un par podían vencer el cooldown con un desfase de pocos ms, el request viejo quedaba en `PS_COOLING` y un request de menor prioridad le robaba el par. Repetido, eso starveaba a un coder hasta burnout (~12650 ms en el caso 400).

### 6.2 Solución

Se agregó `reserved` en `t_dongle` y la máquina de estados de par:

- `PS_BLOCKED`: algún dongle está tomado, o hay reserva ajena.
- `PS_COOLING`: ambos dongles están `available` pero al menos uno sigue en cooldown.
- `PS_READY`: ambos libres y fuera de cooldown.

En `try_grant()`, si el request de mayor prioridad está en `PS_COOLING`, se marcan `reserved` sus dos dongles. Los requests posteriores ven `PS_BLOCKED` y no pueden robarlos. `clear_reserved()` se llama al comienzo de cada pasada.

Esto mantiene el anti-head-of-line para dongles tomados, pero elimina el robo por cooldown.

### 6.3 Resultado

- Antes: 400 burneaba un coder.
- Ahora: `5 3000 200 200 200 10 400 fifo|edf` → 0 burnout, 50 compiles (10 por coder), ~14,7 s.
- Cooldown verificado por timestamps: gap mínimo post-release = 400 ms, 0 violaciones.
- Fases: compile min 199 / max 209 / avg 201,1 ms; debug avg 201,2 ms.

---

## 7. Criterio real de la planilla sobre 400 vs 800

### 7.1 Caso 400 — exige no burnout

`Intra Projects Codexion Edit.pdf`, líneas 276-279 del texto extraído:

> `./codexion 5 3000 200 200 200 10 400 fifo` ... `time_to_burnout (3000) is generous, so no coder should burn out and the run should complete.`

### 7.2 Caso 800 — solo compara orden de grants

Líneas 281-284:

> `./codexion 5 3000 200 200 200 10 800 fifo` then `... edf` ... `The large cooldown (800) forces coders to queue for the dongles. Compare the order in which the waiting coders are granted the dongles: under edf, a coder closer to its burnout deadline may be served ahead of one that requested earlier, so the grant order can differ from the strict arrival order seen with fifo.`

**Conclusión:** 800 no viene con cláusula de “sin burnout”. En nuestra ejecución quema un coder cerca de 3000 ms (`fifo`: ~3004; `edf`: ~3003) y eso no contradice la planilla. Intentar forzar no-burnout en 800 exigiría escalonar deliberadamente los grants (dejar dongles ociosos), lo cual no pide el enunciado y complica la demostración de prioridad.

### 7.3 Duración esperada del caso 400

50 compiles × 2 dongles × (200 compile + 400 cooldown) = 60000 dongle-ms; entre 5 dongles dan 12000 ms como mínimo teórico. El run real de ~14,7 s está cerca de ese piso. **No lo confundas con un hang**: un timeout de 10 s da falso positivo.

---

## 8. Verificación de resultados

| Caso | Esperado | Resultado |
|---|---|---|
| `1 800 200 200 200 10 0 fifo` | burnout ~800 (1 dongle) | PASS |
| `5 2000 200 200 200 10 0 fifo` | sin burnout | PASS |
| `5 2000 200 200 200 7 0 edf` | sin burnout | PASS |
| `5 500 200 200 200 10 0 fifo` | burnout ~500, última línea | PASS |
| `5 3000 200 200 200 10 400 fifo` | sin burnout, completa | PASS |
| `5 3000 200 200 200 10 400 edf` | sin burnout, completa | PASS |
| `5 3000 200 200 200 10 800 fifo/edf` | comparar orden de grants | PASS |
| Suite F8 | 27/27 | PASS |
| Helgrind (caso chico) | 0 errores | PASS |

Barrido adicional: 36 casos (N 2..7 × cooldown 0/200/500 × fifo/edf) con `timeout 6` → 0 fallas. El “cuelgue” de N=3 con cooldown 300 era falso positivo: con un solo par concurrente el run tarda ~5 s.

---

## 9. Cómo evaluar el orden de prioridad del heap (demostración en evaluación)

### 9.1 Qué se está verificando

- FIFO: `seq` ascendente. `seq` se asigna al hacer push de la request, bajo `state_mutex`.
- EDF: `deadline` ascendente; si hay empate, `coder_id` ascendente.
- `deadline = último inicio de compile + time_to_burnout`. Al inicio todos comparten `sim.start_ms`, por eso los deadlines iniciales empatan.

### 9.2 Método black-box (rápido, sin tocar código)

```bash
for cd in 400 800; do
  for s in fifo edf; do
    ./codexion 5 3000 200 200 200 10 "$cd" "$s" > "/tmp/plan${cd}_${s}.log"
  done
done
```

Parsear **`is compiling`**, no `has taken a dongle`:

- Hay exactamente un `is compiling` por compile concedido.
- `has taken a dongle` aparece dos veces por coder y su timestamp puede correrse 1 ms entre ambas líneas; sirve para contar, no para ordenar.
- Dentro del mismo milisegundo, el orden de las líneas de stdout **no** es el orden real del dispatcher: los coders logean cuando despiertan.

Comparar los sets de coders por ciclo de cooldown. Para una prueba estricta, usar la instrumentación de §9.3.

### 9.3 Método con instrumentación temporal (prueba fuerte)

Agregar temporalmente en `coders/dispatcher.c`:

```c
#include <stdio.h>   // agregar junto a los otros includes
...
	if (st != PS_READY)
		return (false);
	fprintf(stderr, "GRANT t=%lld id=%d seq=%lld deadline=%lld sched=%d\n",
		now, coder->id, req->seq, req->deadline, sim->args.scheduler);
	mark_taken(sim, a, coder->id);
```

`sched=0` es FIFO y `sched=1` es EDF (`coders/sim.h:18-22`).

Compilar y correr:

```bash
make clean && make
for cd in 400 800; do
  for s in fifo edf; do
    ./codexion 5 3000 200 200 200 10 "$cd" "$s" \
      >/tmp/dbg${cd}_${s}.out 2>/tmp/dbg${cd}_${s}.grants
  done
done
```

Checker:

```python
import re

for cd in (400, 800):
    for s in ("fifo", "edf"):
        gs = []
        for line in open(f"/tmp/dbg{cd}_{s}.grants"):
            m = re.match(
                r"GRANT t=(\d+) id=(\d+) seq=(\d+) deadline=(\d+) sched=(\d+)",
                line.strip())
            gs.append(tuple(map(int, m.groups())))

        key = (lambda g: (g[3], g[1])) if s == "edf" else (lambda g: (g[2],))

        groups, cur = [], []
        for g in gs:
            if cur and g[0] != cur[-1][0]:
                groups.append(cur)
                cur = []
            cur.append(g)
        groups.append(cur)

        violations = sum(1 for grp in groups
                         if [key(g) for g in grp] != sorted(key(g) for g in grp))

        inversions = 0
        for i in range(len(gs)):
            for j in range(i + 1, len(gs)):
                if key(gs[i]) < key(gs[j]) and gs[i][2] > gs[j][2]:
                    inversions += 1
                    break

        print(f"cd={cd} {s}: grants={len(gs)} passes={len(groups)} "
              f"violations={violations} key-inversions={inversions}")
```

Resultado obtenido:

| Caso | Grants | Pasadas | Violaciones de clave |
|---|---:|---:|---:|
| 400 FIFO | 50 | 45 | 0 |
| 400 EDF | 50 | 32 | 0 |
| 800 FIFO | 6 | 4 | 0 |
| 800 EDF | 6 | 3 | 0 |

En 400 EDF aparecieron 6 inversiones de clave vs FIFO: por ejemplo se concedió a `coder3` (`seq=4`, `id=3`) antes que a `coder4` (`seq=3`, `id=4`), con deadline idéntico. Eso demuestra que EDF no sigue estrictamente la llegada, sino su clave (deadline y desempate por id).

### 9.4 Cómo interpretar sin equivocarse

- Una pasada del dispatcher es un mismo valor de `t` en el log instrumentado. Dentro de esa pasada, las claves deben salir en orden no decreciente.
- Que un `seq` menor aparezca en una pasada **posterior** no es violación: ese request estaba en `PS_COOLING` o su par estaba tomado.
- El `seq` inicial es no determinista: depende del orden de arranque de los threads. No esperes “coder1 primero” en todas las ejecuciones.
- Cuando termines, **sacá la instrumentación**, corré `make clean && make` y `SKIP_BUILD=1 bash tests/run_tests.sh`.

---

## 10. Puntos de atención especial en el cambio de sistemas

Checklist para no romper el modelo al mantener o defender el código:

1. **Atomicidad del par.** Nunca volver a tomar un dongle y esperar el otro. El grant es todo-o-nada.
2. **Jerarquía de locks.** `state_mutex → dongles ascendentes → log_mutex`. Ningún camino debe invertirla.
3. **I/O fuera de `state_mutex`.** Si `write()` vuelve a quedar dentro del lock, el monitor puede tardar >10 ms en detectar burnout.
4. **`dispatcher_wake_all()` con `state_mutex` tomado.** Es lo que evita lost wakeups en stop/burnout/finish.
5. **Cooldown solo post-compile.** Los abortos/stop pasan `apply_cooldown=false`; si se aplica cooldown en un aborto, se contamina el benchmark.
6. **No tocar `reserved` a la ligera.** Se limpia al inicio de cada pasada y solo se setea para `PS_COOLING`. Sacarlo revive el starvation de 400; setearlo para `PS_BLOCKED` rompe el anti-head-of-line.
7. **Reinsertar diferidos con la misma clave.** No reasignar `seq` ni recalcular `deadline` al diferir.
8. **`seq` no determina identidad.** Es solo orden de llegada; el orden de arranque de threads es no determinista.
9. **stdout same-ms ≠ orden real.** Para demostrar prioridad, instrumentá stderr o trabajá con sets por ciclo.
10. **Sin polling.** Se conserva `pthread_cond_timedwait` hasta el próximo cooldown; no reintroducir `usleep(1000)` de sondeo.
11. **No hardcodear par/impar.** La concurrencia máxima ya la regula el dispatcher; hardcodear rompe FIFO/EDF para N impar.
12. **`log_closed` y timestamp del burnout.** Capturar `now` antes de soltar `state_mutex`; `burned out` debe ser la última línea.
13. **`compiles_required == 0`.** `main.c:123-124` retorna antes de `sim_init`; no mover ese early return.
14. **N == 1.** Con un solo dongle no hay par posible: burnout cerca de `time_to_burnout`, salida 0. Es esperado.
15. **Recompilar de verdad.** `Makefile` compila todos `coders/*.c` con `-Werror`. Después de cambiar el comparador: `make clean && make`. Ojo: `SKIP_BUILD=1 bash tests/run_tests.sh` **no** recompila.
16. **No mezclar con entrega.** El PDF de la planilla queda ignorado por `.gitignore`; `notes/` es local. No tocar `docs/`.
17. **El plan original está desactualizado.** `notes/PLAN_REFACTOR.md` sigue con casillas sin tildar y con la afirmación errónea sobre 800; este informe manda.
18. **Timeout de pruebas.** El caso 400 tarda ~15 s por física del cooldown; un timeout corto da falso “cuelgue”.

---

## 11. Comandos de referencia rápida

```bash
# Build y suite
make clean && make
SKIP_BUILD=1 bash tests/run_tests.sh

# Benchmarks de planilla
./codexion 5 3000 200 200 200 10 400 fifo
./codexion 5 3000 200 200 200 10 400 edf
./codexion 5 3000 200 200 200 10 800 fifo
./codexion 5 3000 200 200 200 10 800 edf

# Herramientas de hilos (RF6 pendiente)
valgrind --tool=helgrind ./codexion 3 1000 50 20 20 2 100 fifo
valgrind --tool=drd ./codexion 3 1000 50 20 20 2 100 fifo
valgrind --leak-check=full ./codexion 3 1000 50 20 20 2 100 fifo
```

---

## 12. Cómo revertir FIFO a LIFO según los puntos finales de la planilla

### 12.1 Lo que pide exactamente la planilla

`Intra Projects Codexion Edit.pdf`, líneas 297-316 del texto extraído:

> **Codexion recode — FIFO to LIFO**
>
> “Ask the evaluated student to turn the "fifo" scheduler into a "lifo" one: when several coders are waiting for the same dongle, it must now be granted to the coder whose request arrived LAST instead of first. Make clear to the student that this recode only has to prove they can modify their own scheduler: it is expected to wreck the algorithm's efficiency and may starve early waiters, which is intended and fine.”
>
> “Run the program once before the change and once after, with the SAME contention-heavy parameters (for example: `./codexion 5 3000 200 200 200 10 800 fifo`), and compare the order in which the waiting coders acquire the dongles in the logs.”
>
> “The recode is validated if, at each grant, the dongle goes to the coder whose request is the most recent among those currently waiting (last-in, first-served), while the rest of the program keeps working: no coder duplicates a dongle and the logs stay serialized. Do not expect the whole run to be a clean "reverse of the arrival order": under sustained contention new requests keep landing on the stack, so a correct "lifo" will legitimately keep skipping an earlier waiter. Judge the last-in-first-served decision grant by grant, not as a global reversal.”
>
> “Also read the code to confirm the change is made in the scheduler/queue logic itself and not faked at the log level.”

### 12.2 Cambio correcto (una sola línea)

En `coders/sched_heap.c:27-28`, la rama FIFO está así:

```c
	if (sim->args.scheduler == FIFO)
		return (a->seq < b->seq);
```

Para LIFO, invertir **solo** el operador:

```c
	if (sim->args.scheduler == FIFO)
		return (a->seq > b->seq);
```

- No tocar la rama EDF (`deadline`, desempate por `coder_id`).
- No tocar logging ni formatos de salida: la planilla lo rechaza (“not faked at the log level”).
- `seq` es único, así que no hace falta desempate adicional.
- No renombrar el string `"fifo"` del CLI; el ejercicio es sobre el comportamiento del scheduler elegido.

### 12.3 Procedimiento de demostración

```bash
# 1) ANTES (FIFO original)
make clean && make
./codexion 5 3000 200 200 200 10 800 fifo > /tmp/antes_fifo.log

# 2) Aplicar el cambio de '<' a '>' en coders/sched_heap.c

# 3) DESPUÉS (mismo comando, mismo scheduler string)
make clean && make
./codexion 5 3000 200 200 200 10 800 fifo > /tmp/despues_lifo.log

# 4) Comparar el orden de grants (usar 'is compiling' o la instrumentación de §9.3)
diff <(grep 'is compiling' /tmp/antes_fifo.log) \
     <(grep 'is compiling' /tmp/despues_lifo.log)
```

Qué validar, grant por grant:

- Con varios requests esperando, el elegido es el de **mayor `seq`** entre los factibles.
- No se espera un reverse global: bajo contención llegan requests nuevos y un waiter viejo puede saltarse legítimamente.
- Se acepta inanición y pérdida de eficiencia: la planilla lo dice explícitamente.
- Siguen sin romperse: dos `has taken a dongle` por compile, ningún dongle duplicado, logs serializados, sin races/deadlocks.

### 12.4 Restaurar después de la defensa

Volver a `a->seq < b->seq` en `coders/sched_heap.c:28` y correr:

```bash
make clean && make
SKIP_BUILD=1 bash tests/run_tests.sh   # 27 pass, 0 fail
```

El cambio LIFO es **live coding temporario**: no debe quedar commiteado.
