*This project has been created as part of the 42 curriculum by vskopova.*

# Codexion

## Description

Codexion is a C simulation of coders competing for shared USB dongles around a circular table. It explores POSIX threads, mutual exclusion, condition variables, deadline monitoring, and priority scheduling (`fifo` and `edf`).

Each coder runs in its own thread and sits between two dongles (`left` and `right`). To compile, a coder needs both neighboring dongles at the same time. After compiling, the coder releases both dongles (starting their cooldown), then debugs, refactors, and requests them again.

A monitor thread stops the simulation as soon as either:
- every coder has completed `number_of_compiles_required` compilations, or
- any coder goes at least `time_to_burnout` milliseconds without starting a new compilation (measured from the simulation start before the first compilation, or from the start of the previous compilation).

## Instructions

### Compilation

Requires a POSIX environment with `cc`, `pthread`, and `make`.

```sh
make
```

| Command | Action |
| --- | --- |
| `make` / `make all` | Build `codexion` with `-Wall -Wextra -Werror -pthread` |
| `make clean` | Remove object files |
| `make fclean` | Remove object files and `codexion` |
| `make re` | Rebuild from scratch |

### Execution

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
| --- | --- |
| `number_of_coders` | Number of coders and dongles (`>= 1`) |
| `time_to_burnout` | Max time between compilation starts (ms) |
| `time_to_compile` | Compilation duration (ms) |
| `time_to_debug` | Debugging duration (ms) |
| `time_to_refactor` | Refactoring duration (ms) |
| `number_of_compiles_required` | Required compilations per coder (`0` exits immediately) |
| `dongle_cooldown` | Delay after release before a dongle can be reused (ms) |
| `scheduler` | `fifo` or `edf` |

Examples:

```sh
./codexion 5 2000 200 200 200 10 0 fifo
./codexion 5 3000 200 200 200 10 800 fifo
./codexion 5 3000 200 200 200 10 800 edf
./codexion 5 650 200 100 100 5 50 edf
./codexion 1 800 200 200 200 10 0 fifo
```

## Project structure

```text
include/
    codexion.h      Shared structs and function declarations
src/
    main.c          Entry point, thread creation, start barrier, join
    parse.c         CLI argument validation and parsing
    init.c          Memory allocation, mutex/cond init, and cleanup
    heap.c          Custom 2-entry min-heap for FIFO / EDF priority
    dongles.c       Per-dongle mutex operations (queue, take, release)
    scheduler.c     Startup ordering/spacing, acquire loop, and waiting
    coder.c         Coder thread lifecycle (compile, debug, refactor)
    monitor.c       Monitor thread (global completion and burnout check)
    utils.c         Monotonic microsecond clock, sleep, and logging
Makefile            Build and cleanup rules
```

## Blocking cases handled

### Deadlock prevention (Coffman's conditions)

To prevent circular wait and hold-and-wait, a coder never holds one dongle while waiting for the second. Both dongles are checked and reserved together under `data->mutex` only when both are free, cooled down, and have this coder at the top of their priority heaps. A single coder (`number_of_coders == 1`) is handled separately: it takes its only dongle and waits on `data->cond` until burnout.

### Scheduling (FIFO / EDF) and odd-ring contention

Each dongle has a custom min-heap (`src/heap.c`). Because only the two adjacent coders can ever request a given dongle, each heap holds at most 2 requests (`O(1)` push, peek, and pop):
- **FIFO:** lower submission sequence number wins.
- **EDF:** earlier burnout deadline wins (ties broken by sequence number).

Before the start barrier opens, initial requests are queued in odd-then-even coder order so non-adjacent coders start together. On odd-sized rings (`N > 1`), initial starts are spaced across one `compile + cooldown` cycle (`offset = ceil(seq * (compile + cooldown) / floor(N / 2))`) so pairs stagger cleanly instead of colliding in lockstep waves.

### Cooldown and waiting

On release, each dongle records `available_at_us = now + cooldown_us` (+1 us guard when `cooldown > 0`). While waiting in `acquire_dongles`:
- If either dongle is currently `in_use`, the coder sleeps in `pthread_cond_wait` until a release or stop broadcast.
- If both dongles are free (waiting on cooldown, startup stagger, or neighbor priority), the coder releases `data->mutex`, sleeps 500 us, and re-acquires `data->mutex` to re-check readiness.

### Burnout detection and log serialization

All internal timestamps use monotonic microseconds (`CLOCK_MONOTONIC`) and convert to elapsed milliseconds only when printing. The monitor checks global completion and burnout every 500 us under `data->mutex`. Because `data->mutex` also serializes `printf` + `fflush(stdout)`, no normal log can appear after `burned out`, and each compilation's three lines (`has taken a dongle` x2 + `is compiling`) always print consecutively.

## Thread synchronization mechanisms

| Mechanism | Role |
| --- | --- |
| `data->mutex` | Protects simulation state (`started`, `stopped`, counters, deadlines), scheduling coordination, and serialized stdout logging |
| `data->cond` | Wakes threads on simulation start, dongle release, and shutdown |
| `dongle->mutex` | Protects each dongle's `in_use`, `available_at_us`, and priority `heap` |
| `pthread_create` / `pthread_join` | Spawns and cleanly joins all coder threads and the monitor thread |

Lock ordering is strictly `data->mutex` -> `dongle->mutex` (one dongle at a time), eliminating lock-order inversions and deadlocks.

## Resources

- **Codexion subject (42 curriculum)**
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) — threads, mutexes, and condition variables
- POSIX manuals: `pthread_create`, `pthread_join`, `pthread_mutex_lock`, `pthread_cond_wait`, `clock_gettime`

### AI use

AI assistance was used for:
- Reviewing argument parsing (`src/parse.c`), initialization/cleanup (`src/init.c`), and POSIX thread synchronization (`src/scheduler.c`, `src/dongles.c`, `src/monitor.c`).
- Diagnosing concurrency bugs (odd-ring cooldown contention, wait-expiry edge cases, and lock ordering) and simplifying the codebase structure and custom 2-entry min-heap (`src/heap.c`).
- Writing verification test scripts (`tests/`) and drafting this `README.md`.
