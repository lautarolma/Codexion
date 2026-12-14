*This project has been created as part of the 42 curriculum by laviles.*

# Codexion

Codexion is a concurrency simulation in C (42 project). Coders compete for a limited set of USB dongles to compile, following a shared-resource protocol with cooldown and fair scheduling (FIFO or EDF, Earliest Deadline First).

## Description

The program simulates `N` coders (one thread per coder) and `N` dongles (one mutex/condition-variable pair per dongle). To compile, a coder must hold two dongles at the same time. A monitor detects burnout (a coder that does not start compiling within `time_to_burnout`) and stops the simulation. The run also stops when every coder reaches `number_of_compiles_required`.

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
- `dongle_cooldown`: dongle cooldown in ms after release
- `scheduler`: `fifo` or `edf`

Example:

```sh
./codexion 5 800 200 200 200 10 5 edf
```

## Resources

- 42 subject: [`docs/Codexion-Subject-v1.5-EN.md`](https://github.com/lautarolma/codexion_docs/blob/main/Codexion-Subject-v1.5-EN.md) (v1.5, source of truth)
- Project documentation lives in a git submodule: fetch it with `git submodule update --init` (or clone with `--recurse-submodules`)
- POSIX threads: `pthread_create`, `pthread_mutex_*`, `pthread_cond_*`
- Dining Philosophers / deadlock (Coffman conditions) and resource-ordering
- EDF (Earliest Deadline First) scheduling and min-heap priority queues

AI usage: used as a coding/review assistant for design discussion, code review, and documentation drafting. All generated suggestions were reviewed and validated against the subject and the code.

## Blocking cases handled

- **Deadlock prevention:** dongles are acquired in a global ascending index order, which breaks circular wait (Coffman condition). The case `N == 1` (single dongle) is handled explicitly.
- **Starvation / fairness:** each dongle keeps a min-heap wait queue; a coder takes a dongle only when it is at the queue head and the dongle is available after cooldown. FIFO orders by arrival sequence; EDF orders by earliest burnout deadline, with a deterministic tie-breaker (`coder_id`).
- **Cooldown:** a released dongle records `cooldown_until`; waiters re-check with a timed wait so a dongle is not taken before cooldown expires.
- **Burnout detection:** a dedicated monitor compares `last_compile_start + time_to_burnout` against current time and reports burnout within 10 ms.
- **Log serialization:** all state logs go through a mutex-protected writer and a single `write(1, ...)` call path to avoid interleaved lines.

## Thread synchronization mechanisms

- **`pthread_mutex_t` / `pthread_cond_t` per dongle:** protects dongle state (`available`, `holder`, `cooldown_until`, wait queue) and parks waiters until availability/cooldown/stop changes.
- **`state_mutex` + `state_cond`:** protects shared simulation state (`stop`, coder compile progress/deadline fields, sequence counter) and lets the monitor sleep until the next relevant deadline/state change.
- **`log_mutex`:** serializes output so messages never interleave.
- **Stop protocol:** stop is set under shared state, then condition variables are broadcast so blocked coders/monitor wake up and exit cleanly.

### 📐 Technical Architecture & Memory Design
For a detailed visual breakdown of the custom min-heap data structure, thread synchronization, and memory management flow, see the architectural slide deck:
📄 **[Codexion_Concurrency_and_Memory_Architecture.pdf](https://github.com/lautarolma/codexion_docs/blob/main/Codexion_Concurrency_and_Memory_Architecture.pdf)**

This document is useful for defense and technical review because it explains *why* the heap layout, waiter ordering, and memory ownership choices were made (not only *what* the code does).
