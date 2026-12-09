# ARCHITECTURE — Codexion (EN v1.5)

**Estado:** diseño técnico previo a implementación.
**Fuente de verdad:** `docs/Codexion-Subject-v1.5-EN.md`.
**Requisitos:** `docs/SPECS.md`.
**Fecha:** 2026-12-04.

---

## 1. Principios de diseño

1. **Correctitud antes que rendimiento.** Es un proyecto de concurrencia; el objetivo es no romper invariantes.
2. **Un único dueño del estado.** Todo vive en `t_sim`; sin variables globales (prohibidas por el subject).
3. **Jerarquía de locks estricta.** Sin anidamientos ambiguos; se documenta y se respeta.
4. **Claves de heap inmutables.** El comparador nunca lee estado que muta mientras el elemento está en la cola.
5. **Un único camino de cleanup.** Todo error y toda salida convergen al mismo `sim_destroy()`.
6. **Norma-friendly.** Archivos chicos, funciones cortas, nombres claros, sin construcciones prohibidas.

---

## 2. Restricciones duras (v1.5)

| Restricción | Implicancia de diseño |
|---|---|
| Un hilo por coder + monitor separado | `N + 1` hilos; `main` es el orquestador |
| `N` coders = `N` dongles (1 si `N == 1`) | arrays de tamaño exacto |
| Compilar requiere **dos** dongles | adquisición de par |
| Cooldown por dongle | `cooldown_until` por dongle |
| FIFO / EDF con heap propio | módulo `sched` |
| Tie-breaker determinista | `deadline` → `coder_id` |
| Log serializado, burnout ≤ 10 ms | mutex de log + monitor con `timedwait` |
| Sin globales | estado por puntero (`t_sim *`) |
| Sin leaks | preasignación exacta + cleanup único |
| `-Wall -Wextra -Werror -pthread` | código sin warnings |
| Norma | límites de líneas/funciones/archivos |

---

## 3. Vista de módulos

Todos los `.c/.h` viven **planos** en `coders/`. Los auxiliares usan prefijo `aux_`.

| Archivo | Responsabilidad | Depende de |
|---|---|---|
| `main.c` | entrada, orquestación, cleanup | `sim`, `parse` |
| `parse.c/.h` | validación estricta de argv | `aux_parse` |
| `aux_parse.c/.h` | `aux_parse_int` (dígitos, overflow) | — |
| `aux_time.c/.h` | `aux_now_ms`, `aux_ms_to_ts`, `aux_sleep_until` | — |
| `aux_fmt.c/.h` | formateo numérico para logs (sin `snprintf`) | — |
| `log.c/.h` | `log_state` serializado con `write` | `aux_fmt`, `sim` |
| `scheduler.c/.h` + `sched_heap.c/.h` | heap binario FIFO/EDF + comparador | `sim` |
| `dongle.c/.h` | estado del dongle, cola, cooldown, acquire/release | `sched`, `aux_time` |
| `coder.c/.h` | ciclo de vida del coder (hilo) | `dongle`, `log`, `sim` |
| `monitor.c/.h` | detección de burnout y stop | `sim`, `log` |
| `sim.c/.h` | estado global, init/destroy, stop | todos |

> Nota Norma: si un archivo supera el máximo de funciones, se parte por responsabilidad (p. ej. `dongle.c` → `dongle_state.c` + `dongle_queue.c`) manteniendo el prefijo de dominio.

---

## 4. Modelo de datos

```c
typedef enum e_sched { FIFO, EDF } t_sched;

typedef enum e_state {
    ST_TAKING, ST_COMPILING, ST_DEBUGGING, ST_REFACTORING
} t_state;

typedef struct s_waiter {
    int       coder_id;   /* inmutable */
    long long deadline;   /* snapshot al encolar (ms) */
    long long seq;        /* ticket de llegada (inmutable) */
} t_waiter;

typedef struct s_heap {
    t_waiter *items;      /* slice dentro del pool contiguo */
    int       size;
    int       cap;        /* == N */
} t_heap;

typedef struct s_dongle {
    int             id;
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
    int             available;       /* 1 = en la mesa */
    int             holder;          /* coder id o -1 */
    long long       cooldown_until;  /* ms absolutos */
    t_heap          waiters;
} t_dongle;

typedef struct s_coder {
    int       id;
    pthread_t thread;
    int       left;              /* índice de dongle */
    int       right;
    long long last_compile_start;/* ms absolutos */
    int       compiles_done;
    t_state   state;
} t_coder;

typedef struct s_args {
    int       n_coders;
    long long t_burnout, t_compile, t_debug, t_refactor;
    int       compiles_required;
    long long cooldown;
    t_sched   scheduler;
} t_args;

typedef struct s_sim {
    t_args          args;
    t_coder        *coders;
    t_dongle       *dongles;
    t_waiter       *waiter_pool;   /* N * N, slices por dongle */
    long long       start_ms;
    int             stop;
    long long       next_seq;
    pthread_mutex_t state_mutex;   /* coder state + stop + seq + monitor */
    pthread_cond_t  state_cond;    /* evento del monitor */
    pthread_mutex_t log_mutex;
    pthread_t       monitor;
    int             monitor_started;
} t_sim;
```

**Por qué `t_waiter` guarda snapshots:** el heap necesita claves estables. `deadline` y `seq` se copian al encolar y no se vuelven a leer del coder.

---

## 5. Modelo de concurrencia

### 5.1 Hilos
- `N` hilos coder (`pthread_create`), uno por coder.
- `1` hilo monitor.
- `main` crea, hace `join` y destruye.

### 5.2 Estado compartido y locks
| Estado | Protegido por |
|---|---|
| estado de cada dongle (`available`, `holder`, `cooldown_until`, cola) | `dongle[i].mutex` |
| estado de coder (`last_compile_start`, `compiles_done`, `state`) | `sim.state_mutex` |
| `stop`, `next_seq` | `sim.state_mutex` |
| salida de logs | `sim.log_mutex` |

### 5.3 Jerarquía de locks (obligatoria)
1. `dongle[i].mutex` (a lo sumo **uno** a la vez; nunca dos dongles anidados).
2. `sim.state_mutex` (se puede tomar teniendo un dongle).
3. `sim.log_mutex` (hoja; nunca se toman otros locks teniéndolo).

Regla: **nunca** tomar un `dongle.mutex` teniendo `state_mutex`. El monitor lo respeta: actualiza/lee bajo `state_mutex`, suelta, y recién después despierta dongles.

### 5.4 Evitación de deadlock: orden total de dongles
Cada coder adquiere sus dos dongles en **orden creciente de índice**. Con un orden total no puede haber espera circular → deadlock imposible (teorema de ordenamiento de recursos).

Consecuencia: puede haber *hold-and-wait* (el coder sostiene el primero mientras espera el segundo), pero **no** ciclo. Se acepta a cambio de simplicidad y de respetar el mutex por dongle que exige el subject.

### 5.5 Arbitraje justo: solo la cabeza toma
Cada dongle tiene su **heap de waiters** ordenado por el scheduler. Un waiter solo puede tomar el dongle si es la **cabeza** del heap, el dongle está `available` y pasó el cooldown. Así el orden FIFO/EDF se respeta de verdad (no "gana el que despierta primero").

### 5.6 Wakeups
- Al liberar: `pthread_cond_broadcast(&d->cond)`.
- Al hacer stop: se despiertan todos los dongles.
- Cooldown: el waiter cabeza usa `pthread_cond_timedwait` hasta `cooldown_until` para no hacer busy-wait.

`broadcast` (no `signal`) para corrección: despierta a todos y solo la cabeza avanza. `N` chico → el costo es despreciable.

### 5.7 Stop protocol
1. El monitor (o un coder que detecta objetivo cumplido) setea `sim.stop = 1` bajo `state_mutex`.
2. Suelta `state_mutex`.
3. Hace `broadcast` en `state_cond` y en cada `dongle.cond`.
4. Los coders salen de los wait loops y, si sostienen un dongle, lo liberan.
5. `main` hace `join` de todos y llama `sim_destroy()`.

---

## 6. Ciclo de vida del coder

Secuencia real (ojo: los dongles se sueltan **al terminar de compilar**, antes de debug):

```
loop:
    if stop: break
    acquire_pair()                     /* orden total */
    log "has taken a dongle" (x2)
    state = COMPILING
    lock state: last_compile_start = now; signal state_cond; unlock
    log "is compiling"
    sleep_until(last_compile_start + t_compile)
    release_pair()                     /* cooldown arranca acá */
    lock state: compiles_done++; if all_reached_goal: stop = 1; unlock
    log "is debugging"
    sleep_until(now + t_debug)
    log "is refactoring"
    sleep_until(now + t_refactor)
    /* vuelve a intentar adquirir inmediatamente */
```

- `compiles_done++` al **terminar** de compilar (transición a debug).
- `last_compile_start` al **empezar** a compilar (define el deadline de burnout).
- La condición de parada por objetivo se evalúa al incrementar y también en el monitor.

---

## 7. Adquisición y liberación de dongles

### 7.1 `acquire_pair`
```text
a, b = ordenar(left, right)            // a <= b
if !dongle_acquire(a, self): return false   // stop
if !dongle_acquire(b, self):
    dongle_release(a, self)            // rollback si stop
    return false
return true
```

### 7.2 `dongle_acquire`
```text
lock(d->mutex)
if !enqueued: push(waiter{id, deadline_snapshot, seq})   // seq bajo state_mutex
while !stop:
    if head == self && d->available:
        if now >= d->cooldown_until:
            d->available = 0; d->holder = self
            pop(); unlock; return true
        else:
            timedwait(d->cond, d->mutex, abs(d->cooldown_until))
    else:
        cond_wait(d->cond, d->mutex)
unlock; return false
```

Nota: cada `dongle_acquire` exitoso emite su propio `has taken a dongle` (log por
adquisición individual, no al completar el par). Así `N == 1` registra el único
dongle antes de bloquearse en el segundo.

### 7.3 `dongle_release`
```text
lock(d->mutex)
d->available = 1
d->holder = -1
d->cooldown_until = now + cooldown
cond_broadcast(d->cond)
unlock
```

### 7.4 Caso `N == 1`
Un solo coder y un solo dongle. Con `left == right == 0`, el coder adquiere el único dongle (log `has taken a dongle`), luego intenta adquirir el segundo (inexistente) y queda bloqueado; no compila y se agota en `t_burnout` → `exit 0`. **Decisión confirmada** (§17).

---

## 8. Scheduler / heap

- Heap binario mínimo, arreglos preasignados (`cap = N` por dongle).
- Operaciones: `push`, `pop`, `peek`. No hay `remove` arbitrario (solo la cabeza se otorga).
- Comparador:

```c
int sched_less(t_sim *s, t_waiter *a, t_waiter *b)
{
    if (s->args.scheduler == FIFO)
        return (a->seq < b->seq);
    if (a->deadline != b->deadline)
        return (a->deadline < b->deadline);
    return (a->coder_id < b->coder_id);   /* tie-breaker determinista */
}
```

- `seq`: ticket global incremental bajo `state_mutex`.
- Capacidad: un coder espera en **un** dongle a la vez (adquisición secuencial) → por dongle alcanza `N`.
- Memoria: `waiter_pool = malloc(N * N * sizeof(t_waiter))`, con chequeo de overflow; cada dongle usa su slice.

---

## 9. Monitor y burnout

- Deadline de cada coder: `last_compile_start + time_to_burnout` (inicial: `start_ms`).
- El monitor espera en `sim.state_cond` hasta el **mínimo deadline** con `pthread_cond_timedwait` (realtime).
- Los coders hacen `signal/broadcast` en `state_cond` al empezar a compilar y al terminar (extienden/cambian deadlines y permiten re-evaluar el objetivo).
- Al despertar:
  1. `now = aux_now_ms()`.
  2. Para cada coder no terminado, si `now >= deadline` → burnout.
  3. Loguea `X burned out` (uno por coder agotado) dentro de 10 ms.
  4. Setea `stop`, suelta `state_mutex`, despierta dongles.

**Precisión:** `timedwait` evita polling y da detección cercana al deadline. Fallback simple si el entorno degrada `timedwait`: loop de `usleep(1000)` (todavía dentro de 10 ms en la mayoría de los casos), documentado como plan B.

---

## 10. Tiempo y logging

- Base única: `clock_gettime(CLOCK_REALTIME)` (ms) vía `aux_now_ms()`.
  Motivo: `pthread_condattr_setclock` **no** está autorizado; `pthread_cond_timedwait` usa `CLOCK_REALTIME`. Usar monotonic obligaría a convertir cada deadline.
- `t_logevent` (`log.h`): `LOG_TAKEN`, `LOG_COMPILING`, `LOG_DEBUGGING`, `LOG_REFACTORING`, `LOG_BURNED`.
- Logs: `timestamp = now_ms - sim->start_ms`.
- `log_state(sim, coder_id, event)`:
  1. `lock(log_mutex)`.
  2. Formatea en un buffer de stack con `aux_fmt` (sin `snprintf`, que no está permitido).
  3. `write(1, buf, len)`.
  4. `unlock`.
- `write` garantiza salida inmediata y sin buffering; el mutex garantiza no-interleaving.

---

## 11. Memoria (arena degenerada)

- `sim_init` reserva **exacto**:
  - `coders  = malloc(N * sizeof(t_coder))`
  - `dongles = malloc(N * sizeof(t_dongle))`
  - `waiter_pool = malloc(N * N * sizeof(t_waiter))`
- `memset` a cero + inicialización explícita.
- `sim_destroy` libera esos 3 bloques (y destruye mutex/conds ya inicializados).
- Chequeos: `N` acotado, `N*N` sin overflow (`SIZE_MAX / sizeof`).
- Sin `realloc` ni free individual en caliente.
- `coders` y `dongles` se liberan **solo** después del `join` global.

---

## 12. Arranque, errores y shutdown

Orden de `main`:

```
parse_args(argc, argv, &args)        // error -> mensaje + exit
sim_init(&sim, &args)                // error -> cleanup parcial + exit
create monitor
create N coders
join N coders
join monitor
sim_destroy(&sim)
```

- Un solo `cleanup:` en `main` para todos los caminos.
- Si falla `pthread_create` a mitad: `stop = 1`, broadcast, join de los creados, destroy.
- Si falla un `malloc`: `sim_destroy` tolera campos parcialmente inicializados (punteros NULL / flags).
- `N == 1`: un dongle, caso especial §7.4.

---

## 13. Casos borde

| Caso | Manejo |
|---|---|
| `N == 1` | un dongle; toma uno, bloquea en el segundo y se agota (§7.4) |
| `cooldown == 0` | `timedwait` no se usa; toma inmediata tras release |
| `time_* == 0` | fases instantáneas; el ciclo puede ser muy rápido |
| Burnout durante compile | el deadline se evalúa igual; puede agotarse dentro de la fase |
| Burnout simultáneo | se loguea cada coder agotado y se para |
| Empate EDF | `coder_id` ascendente |
| Stop con coder esperando | `broadcast` + chequeo de `stop` en el loop |
| `broadcast` espurio | el loop revalida cabeza/available/cooldown |
| Clock realtime salta | aceptado por simplicidad (spec lo permite); documentado |

---

## 14. Alternativas consideradas

| Alternativa | Pros | Contras | Decisión |
|---|---|---|---|
| **Árbitro central** (request par atómico) | sin hold-and-wait; liveness más fácil | no usa mutex por dongle como pide el subject; un lock global | Descartada como principal; fallback si falla liveness |
| **Asimetría par/impar** | deadlock-free simple | no es orden total; más difícil de razonar con EDF | Descartada |
| **Un mutex global + conds por dongle** | muy simple | no cumple literal "mutex por dongle" | Descartada |
| **Monotonic + conversión** | robusto a saltos de reloj | más código y más bugs sutiles | Descartada (realtime es suficiente) |
| **`printf` para logs** | trivial | buffering cuando se redirige; posible delay | Descartada; `write` |

---

## 15. Norma y funciones

- Solo funciones autorizadas por v1.5 (lista en `SPECS.md`).
- `libft`: no.
- Sin globales.
- Sin `snprintf`, `fflush`, `pthread_condattr_setclock` (no autorizadas).
- Respetar límites de Norma: archivos chicos, funciones cortas, parámetros acotados, sin `for`/`do-while` si la Norma del campus lo prohíbe, headers con guardas.
- Norminette 3.3.60: directivas de preprocesador **sin** espacio tras `#` (`#include`, `#define`) en `.c`; funciones ≤ 25 líneas. Correr `norminette coders` antes de cada commit.

---

## 16. Riesgos y mitigaciones

| Riesgo | Mitigación |
|---|---|
| Liveness con hold-and-wait | EDF por dongle + orden total; test de estrés con `edf`; fallback a árbitro central |
| Precisión de burnout | `timedwait` al deadline; test con tolerancia 10 ms |
| Heap corrupto por claves mutables | snapshots inmutables; comparador puro |
| Deadlock por locks anidados | jerarquía documentada; nunca dos dongles anidados |
| Leaks en error paths | cleanup único + `valgrind` |
| Norma | revisar por archivo durante el desarrollo, no al final |
| `N*N` overflow | chequeo antes de `malloc` |

---

## 17. Decisiones de diseño (resueltas, v1.5)

1. **`N == 1`:** el coder toma el único dongle (log `has taken a dongle`), intenta el segundo inexistente, se bloquea y se agota en `t_burnout` → `exit 0` (§7.4).
2. **Parsing:** se acepta un único `+` inicial y whitespace inicial tipo `atoi`; el resto es estricto, con detección de overflow. Se rechaza `+`, `-5`, `42x`, `42 `.
3. **`number_of_compiles_required == 0`:** válido. Objetivo cumplido en `t = 0` → salida vacía y `exit 0`; `sim_init` setea `stop = 1` para evitar carrera con `t_burnout`.
4. **Monitor:** `pthread_cond_timedwait` primario + loop `usleep(1000)` como fallback. Base `CLOCK_REALTIME` pura (§10), con guardas: chequear retorno de `timedwait`, normalizar/clampear `timespec`, dormir en chunks.
