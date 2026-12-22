*This project has been created as part of the 42 curriculum by laviles.*

# Codexion

Codexion is a concurrency simulation in C (42 project). Coders compete for a limited set of USB dongles to compile, following a shared-resource protocol with cooldown and fair scheduling (FIFO or EDF, Earliest Deadline First).

## Description

The program simulates `N` coders (one thread per coder) and `N` dongles arranged in a ring: coder `i` has dongle `i` on their left and dongle `(i + 1) % N` on their right. Compiling requires holding **both** dongles simultaneously. Two additional threads coordinate the run: a **dispatcher** that grants dongle pairs atomically, and a **monitor** that detects burnout (a coder that does not start compiling within `time_to_burnout`) and stops the simulation. The run also stops when every coder reaches `number_of_compiles_required`.

Instead of having each coder acquire dongles itself, coders enqueue a single request into **one shared priority heap** and wait for the dispatcher to grant them their whole pair. This central arbiter is what makes deadlock-free atomic pair allocation, fair FIFO/EDF scheduling, and cooldown-aware reservation possible.

Key constraints from the subject (v1.5, source of truth): no global variables, no data races, serialized logs, burnout reported within 10 ms, and a custom heap-based scheduler (no standard-library priority queue).

## Instructions

### Build

```sh
make
```

This builds the `codexion` binary at the repository root.

### Run

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

- `number_of_coders`: number of coders (and dongles), `>= 1`
- `time_to_burnout`: max ms before a coder must start compiling
- `time_to_compile`: compile duration in ms (holds two dongles)
- `time_to_debug`: debug duration in ms
- `time_to_refactor`: refactor duration in ms
- `number_of_compiles_required`: target compiles per coder (`0` is valid)
- `dongle_cooldown`: dongle cooldown in ms after a real compile release
- `scheduler`: `fifo` or `edf`

Example:

```sh
./codexion 5 800 200 200 200 10 5 edf
```

## Resources

- 42 subject: Codexion (v1.5, English) — canonical requirements document
- POSIX threads: `pthread_create`, `pthread_mutex_*`, `pthread_cond_*`
- Dining Philosophers / deadlock (Coffman conditions) and central arbitration
- EDF (Earliest Deadline First) scheduling and min-heap priority queues

AI assistance was used to analyze concurrency behavior, review test scenarios, and implement targeted fixes in the dispatcher, monitor, cooldown, and logging paths. The architectural decisions and overall design are the author's.

## Blocking cases handled

- **Deadlock prevention (atomic pair grant):** coders never lock dongles directly. Each coder pushes one `t_request` into the single shared heap and waits on its own `grant_cond` until the dispatcher grants **both** dongles together under `state_mutex`. Because allocation is all-or-nothing, circular wait (Coffman) cannot occur. The `N == 1` case is handled explicitly: left and right dongle coincide, so no pair can ever be granted (`PS_BLOCKED`) and the sole coder burns out as the subject requires.
- **Starvation / fairness:** a single global min-heap (`sim->requests`, backed by `request_pool` of size `N`) holds all pending requests. FIFO orders by arrival `seq`; EDF orders by `last_compile_start + time_to_burnout` (falling back to `start_ms` for the first compile), with `coder_id` as a deterministic tie-breaker. `dispatch_grants` pops in priority order and defers requests that cannot be granted yet into `sim->deferred`, re-pushing them afterwards so no request is lost or overtaken. When a pair is in cooldown, both dongles are marked `reserved` (`PS_COOLING`) so a later request cannot jump ahead of the waiting head while the timer expires.
- **Cooldown:** cooldown is applied on release only after a real compile (`dongle_release_pair(..., true)` sets `cooldown_until = now + dongle_cooldown` on both dongles). Aborted compiles release with `false` and no cooldown. The dispatcher wakes either on state broadcasts or on a timed wait to the earliest pending `cooldown_until` (`next_cooldown`), so grants never happen before cooldown expires.
- **Burnout detection:** a dedicated monitor computes each coder's deadline `last_compile_start + time_to_burnout` and sleeps on `state_cond` via `pthread_cond_timedwait` until the next deadline. On burnout it stops the simulation, wakes all threads, and logs the event within 10 ms of the actual deadline.
- **Log serialization:** all messages are emitted through a single `write(1, ...)` path guarded by `log_mutex`. The two dongle-taken lines and compile line are emitted as one locked group, so another coder's log cannot split that sequence. Once `log_burned` runs, `log_closed` is set so no further state line can appear after the burnout message.

## Thread synchronization mechanisms

- **`state_mutex` + `state_cond`:** protects shared simulation state (the request heap, `stop`, `next_seq`, dongle `reserved` flags, coder `grant`/`last_compile_start`/`compiles_done`/`state`, and `log_closed`). The monitor waits on `state_cond` until the next deadline or a state broadcast; `coder_begin_compile` and `coder_finish_compile` broadcast it so the monitor recomputes deadlines immediately.
- **Per-dongle `pthread_mutex_t`:** each dongle has its own mutex protecting `available`, `holder`, `reserved`, and `cooldown_until`. The dispatcher marks a pair taken (`mark_taken`) and releases update these fields (`release_locked`) while holding the dongle mutex; no dongle has a condition variable of its own — waiting happens through the dispatcher/coder condition variables instead.
- **`grant_cond` (one per coder):** a coder enqueues its request, broadcasts `dispatch_cond`, and waits on its own `grant_cond` until the dispatcher sets `coder->grant = 1` and signals it, or until `stop`.
- **`dispatch_cond`:** parks the dispatcher when there are no pending requests or when it must wait for the earliest cooldown (`pthread_cond_timedwait`). Coders, release, and shutdown broadcast it to trigger a new arbitration pass.
- **`log_mutex`:** serializes the `write(1, ...)` path and the compile-start log group (two dongle-taken lines followed by the compile line); the burnout line is always last.
- **Stop protocol:** `stop` is set under `state_mutex`, then `state_cond`, every `grant_cond`, and `dispatch_cond` are broadcast (`dispatcher_wake_all`) so blocked coders, the monitor, and the dispatcher wake up and exit cleanly with all allocations freed in `sim_destroy`.

### 📐 Technical Architecture & Memory Design
For a detailed visual breakdown of the custom min-heap data structure, thread synchronization, and memory management flow, see the architectural slide deck:
📄 **[Codexion_Concurrency_and_Memory_Architecture.pdf](Codexion_Concurrency_and_Memory_Architecture.pdf)**

This document is useful for defense and technical review because it explains the design rationale behind the heap layout, request ordering, and memory ownership choices.
