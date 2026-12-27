*This project has been created as part of the 42 curriculum by vskopova.*

# Codexion

## Description

Codexion is a C simulation of coders competing for shared USB dongles. It explores POSIX threads, mutual exclusion, deadline monitoring, and priority scheduling.

Each coder runs in a separate thread and sits in a circular arrangement. There is one dongle between neighboring coders. To compile, a coder needs both neighboring dongles. After compiling, the coder releases them, debugs, refactors, and requests them again. Released dongles must complete a cooldown before reuse.

A separate monitor stops the simulation when a coder burns out or every coder has completed the required number of compilations. Reaching an individual target does not retire a coder: it continues compiling, debugging, and refactoring until the global stop. Every coder remains subject to burnout while the global target is unmet. Burnout is measured from the **start** of the last compilation, or from the simulation start before the first compilation. Compiling time therefore counts toward the next deadline.

## Instructions

### Requirements and compilation

Use a POSIX environment with a C compiler (`cc`), POSIX threads, and `make`. No external package installation is required.

```sh
make
```

The Makefile builds `codexion` with `-Wall -Wextra -Werror -pthread`. Header changes trigger recompilation, and an unchanged build does not relink unnecessarily.

| Command | Action |
| --- | --- |
| `make` or `make all` | Build the executable |
| `make clean` | Remove object files listed in the Makefile |
| `make fclean` | Remove those object files and the executable |
| `make re` | Clean and rebuild |

### Execution

All eight arguments are mandatory:

```text
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
| --- | --- |
| `number_of_coders` | Number of coders and dongles; at least 1 |
| `time_to_burnout` | Maximum interval between compilation starts, in milliseconds |
| `time_to_compile` | Compilation duration, in milliseconds |
| `time_to_debug` | Debugging duration, in milliseconds |
| `time_to_refactor` | Refactoring duration, in milliseconds |
| `number_of_compiles_required` | Required completed compilations per coder |
| `dongle_cooldown` | Minimum delay before a released dongle can be reused, in milliseconds |
| `scheduler` | Exactly `fifo` or `edf` |

Numeric arguments must contain decimal digits only and fit in an `int`. Empty strings, signs, whitespace, non-integers, overflow, and zero coders are rejected. Zero durations and zero required compilations are accepted. With a zero compilation target, the simulation ends without compiling. With a positive target and zero burnout time, burnout is immediate.

Examples:

```sh
# EDF with an even number of coders
./codexion 6 650 200 100 100 5 50 edf

# EDF with an odd number of coders
./codexion 5 650 200 100 100 5 50 edf

# FIFO with a generous deadline
./codexion 6 2000 200 100 100 5 50 fifo

# One coder cannot acquire two distinct dongles and will burn out
./codexion 1 300 100 100 100 5 50 edf
```

Output uses elapsed milliseconds and coder IDs starting at 1:

```text
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```

Each compilation is preceded by two dongle-acquisition messages. Exact ordering between independent coders can vary. Burnout is a simulation outcome, not a command-line error: the current program returns success after normal shutdown, including shutdown caused by burnout.

## Scheduling design

Requests are stored in a custom binary min-heap. Each request contains a coder pointer, a burnout deadline, and a sequence number.

- **FIFO:** smaller sequence numbers have priority.
- **EDF:** earlier deadlines have priority. Equal deadlines are resolved by sequence number.

A request can proceed when both dongles are available and no higher-priority pending request shares either dongle. The scheduler checks all pending requests for conflicts, rather than allowing only the heap root to proceed. This permits unrelated coders to compile concurrently. Removing a request from the middle of the heap restores heap order by sifting up or down.

Initial EDF requests are queued before the start barrier is released. Because initial deadlines are equal, odd coder IDs receive earlier sequence numbers than even IDs. For odd coder counts greater than one, initial grants are additionally spaced by:

```text
slots = floor(number_of_coders / 2)
resource_time = time_to_compile + dongle_cooldown
initial_offset = ceil(request_sequence * resource_time / slots)
```

Rounding is applied to the total offset, rather than to each interval, so fractional-millisecond spacing does not accumulate a full millisecond of delay per coder.

For five coders with a 200 ms compilation and a 50 ms cooldown, this gives the initial order `1, 3, 5, 2, 4`, spaced by 125 ms. Burnout monitoring remains active during these waits. Later requests use normal EDF arbitration without this initial offset.

## Blocking cases handled

### Deadlock prevention and Coffman's conditions

The four necessary Coffman conditions for deadlock are mutual exclusion, hold-and-wait, no preemption, and circular wait.

Dongles remain exclusive and are not forcibly taken from a compiling coder. To avoid a circular chain of coders each holding one dongle while waiting for another, the scheduler checks both dongles and reserves them together under `scheduler_mutex`. A waiting coder does not hold a partial pair. Availability checks and reservation cannot be interleaved by another scheduler operation.

A single coder is handled separately: it takes its only dongle and waits for shutdown instead of trying to lock the same mutex twice.

### Starvation prevention and resource contention

Pending requests receive FIFO or EDF priority for shared dongles. A lower-priority conflicting request cannot bypass a higher-priority one. Independent requests may proceed, avoiding unnecessary blocking behind an unrelated busy request. Deterministic EDF startup and odd-count spacing address the startup patterns that caused avoidable burnout in the tested cases.

These mechanisms have passed the described regression tests; they are not a proof of EDF liveness for every feasible configuration.

### Cooldown and waiting

On release, each dongle's `available_at` is set to the current time plus its cooldown. Acquisition checks both ownership and this timestamp. Timed condition waits allow a coder to recheck cooldown expiration even if no new release signal arrives. Otherwise, waits use a short timeout to recheck eligibility. Every wake-up is followed by another eligibility check.

### Burnout detection and shutdown

The monitor checks shared state between `usleep(500)` calls. Deadline updates reject a compilation start if that coder's deadline has already expired. The subject requires burnout reporting within 10 ms; the polling interval supports that goal, but OS scheduling and output delays still affect observed timing.

Activity waits periodically check the stop flag. Shutdown broadcasts wake waiting threads, and all created threads are joined before synchronization objects are destroyed and allocated arrays are freed. Partial initialization failures clean up resources already created.

### Log serialization

`log_mutex` prevents messages from interleaving. Normal logging also checks the stop flag under `state_mutex`. The monitor sets that flag and prints burnout while holding the relevant locks, preventing subsequent normal action messages.

## Thread synchronization mechanisms

| Mechanism | Role |
| --- | --- |
| `pthread_create` / `pthread_join` | Start coder and monitor threads; wait for them before cleanup |
| `state_mutex` | Protect stop/start flags, deadline updates, and compilation-count updates and monitor reads |
| `scheduler_mutex` | Protect the heap, request sequences, availability checks, reservation, and release |
| Per-dongle `mutex` | Held by the owner from reservation through release |
| `log_mutex` | Serialize output |
| `start_cond` | Hold workers and monitor until shared timestamps and initial requests are ready |
| `scheduler_cond` | Notify waiting coders after scheduler changes and during shutdown |

For example, the monitor reads compilation timestamps under the same `state_mutex` used to update them. It cannot observe an update halfway through. Similarly, a scheduler operation checks and reserves both dongles while holding `scheduler_mutex`, preventing two coders from claiming the same resource.

When both are needed, scheduler operations acquire `scheduler_mutex` before `state_mutex`. Logging acquires `state_mutex` before `log_mutex`. The monitor releases `state_mutex` before calling the shutdown helper that acquires `scheduler_mutex`.

Condition waits release their associated mutex while sleeping and reacquire it before returning. Shared predicates are checked again after waking. The startup event is implemented with a Boolean `started` flag and `start_cond`, not a separate custom event library.

Elapsed-time calculations use `CLOCK_MONOTONIC`. Absolute deadlines passed to the default `pthread_cond_timedwait` use `CLOCK_REALTIME`; these are separate clock domains and are not directly subtracted from each other.

## Validation and current limitations

Development checks included:

- After correcting startup-offset rounding: 40 runs with a 30-second timeout each produced 10/10 passes for 101 coders (`100 20 0 0 5 0 edf`), 10/10 for 201 coders with those timings, 10/10 for six coders (`650 200 100 100 5 50 edf`), and 9/10 for five coders with those latter timings. The remaining five-coder burnout shows that tight-deadline reliability still needs investigation; the rounding correction alone does not establish general EDF liveness.

- After switching to global completion: 24 normal runs and 14 ThreadSanitizer runs passed, with a 30-second timeout per run. Successful runs checked completed counters after thread joins, rather than relying only on compilation-start messages. ThreadSanitizer reported no data races in these runs.
- Four focused monitor checks verified burnout after an individual target, continued execution while the global target is unmet, global completion, and zero-target success.

- 46 passing regression runs covering FIFO/EDF, varied coder counts, zero values, cooldowns, expected burnout, and repeated five- and six-coder cases.
- Six instrumented runs checking request priority, exclusive dongle ownership, cooldown, compilation duration, and completion counts.
- Six macOS `leaks --atExit` checks covering successful FIFO/EDF completion, burnout, zero target, and invalid input. Each had a 30-second timeout and reported zero leaks. macOS restricted detailed memory-content inspection.

These checks used temporary builds and test scripts outside the repository. They are a record of tested behavior, not a bundled test suite or a guarantee for every execution. Allocation and thread-creation failure cleanup was reviewed, but failures were not artificially injected. ThreadSanitizer checks are described below; final Norm validation remains outstanding.

Completion is checked globally under `state_mutex`. If all coders have reached the target, the monitor ends the simulation successfully; otherwise it checks every coder for burnout, including coders already at their individual target. Internal completion counters saturate at the required target to avoid overflow while coders continue working. Consequently, action logs may contain more compilation starts than the target, and a final in-progress compilation can be interrupted by shutdown. A compilation-start log alone does not prove that the compilation completed.

## Resources

- **Codexion subject, version 1.5:** project requirements, permitted functions, and evaluation constraints.
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) by Remzi H. Arpaci-Dusseau and Andrea C. Arpaci-Dusseau: chapters on threads, locks, condition variables, and concurrency bugs.
- [POSIX mutex locking](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_lock.html): mutex ownership and locking semantics.
- [POSIX condition waits](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_wait.html): waiting, mutex reacquisition, and timed waits.
- Local manual pages: `man pthread_create`, `man pthread_join`, `man pthread_cond_timedwait`, `man clock_gettime`, and, on macOS, `man leaks`.

### AI use

OpenAI Codex was used to explain the subject and threading concepts; review parsing, initialization, header declarations, and cleanup; provide code suggestions; and help create the initial `main` and Makefile. It also helped diagnose scheduling failures, implemented the approved EDF startup-order and odd-count-spacing changes, created and ran temporary regression and leak checks, and drafted this README from the source code and subject.

AI assistance included code generation and edits, not only proofreading. Its output and reported tests do not replace understanding the implementation, checking the subject, or peer review.
