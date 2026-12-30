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

Numeric arguments must contain decimal digits only and fit in an `int`. Empty strings, signs, whitespace, non-integers, overflow, and zero coders are rejected. Zero durations and zero required compilations are accepted. With a zero compilation target, the program exits successfully before allocating arrays or creating threads. With a positive target and zero burnout time, burnout is immediate.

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

## Project structure

```text
include/
    codexion.h          Shared types and function declarations
src/
    main.c              Program entry point
    parsing.c           Argument validation
    simulation/         Initialization, threads, monitor, start and stop
    coders/             Coder setup and activity cycle
    dongles/            Dongle setup, ownership and cooldown
    scheduler/          Requests, FIFO/EDF priority, startup and waiting
    heap/               Priority queue operations and indexed lookup
    utils/              Timing and serialized logging
tests/                  Optional regression and diagnostic scripts
Makefile                Build and cleanup rules
README.md               Usage, design and validation notes
```

Run build and test commands from the repository root. The Makefile lists source files explicitly; test harnesses discover C sources recursively inside `src/`.

## Scheduling design

Requests are stored in a custom binary min-heap. Each request contains a coder pointer, a burnout deadline, and a sequence number.

- **FIFO:** smaller sequence numbers have priority.
- **EDF:** earlier deadlines have priority. Equal deadlines are resolved by sequence number.

A request can proceed when both dongles are available and no higher-priority pending request shares either dongle. Conflict checking starts at the heap root. If a node does not outrank the candidate, its entire subtree is skipped: the min-heap property guarantees that none of its descendants can outrank the candidate either. This pruning depends on maintained heap order and would not be correct on an unsorted array. Independent requests may proceed even when they are not the global root, allowing unrelated coders to compile concurrently.

Each coder stores its pending request's heap index, maintained during insertion, swaps, and removal. Lookup is O(1); insertion and removal are O(log N). Conflict traversal prunes lower-priority subtrees but remains O(N) in the worst case, with O(log N) recursion depth. Removing a request from the middle restores heap order by sifting up or down. A separate heap for each dongle is an alternative design; this implementation retains one global heap.

For both policies, the first request of every coder is registered before the start barrier is released. The insertion order is odd coder IDs followed by even IDs. This is the initial FIFO submission order and the tie-break order for initially equal EDF deadlines. Later requests are submitted by worker threads after refactoring and receive increasing sequence numbers in submission order. Pending FIFO requests are never sorted by deadline or allowed to overtake an earlier conflicting request.

This defined startup order avoids an unlucky chain of adjacent initial requests serializing the whole ring. For odd coder counts greater than one, initial grants are additionally spaced by:

```text
slots = floor(number_of_coders / 2)
resource_time = time_to_compile + dongle_cooldown
initial_offset = ceil(request_sequence * resource_time / slots)
```

Rounding is applied to the total offset, rather than to each interval, so fractional-millisecond spacing does not accumulate a full millisecond of delay per coder.

For five coders with a 200 ms compilation and a 50 ms cooldown, this gives the initial order `1, 3, 5, 2, 4`, spaced by 125 ms. This intentionally leaves some initially available capacity idle to establish staggered reuse of dongles around an odd ring. It is an implementation choice supporting progress under both policies, not a startup algorithm explicitly prescribed by the subject. Burnout monitoring remains active during these waits. Later requests use the selected FIFO or EDF policy without this initial offset.

With the evaluation-sheet case `5 3000 200 200 200 10 800 fifo`, the resource interval is 1000 ms, so the five initial offsets are 0, 500, 1000, 1500 and 2000 ms. This establishes staggered resource reuse with a nominal 2500 ms cycle, below the 3000 ms burnout deadline. A random initial FIFO order could instead leave only one coder progressing per resource interval. `tests/check_scaling.py --compare-startup` compares the normal startup with a temporary copy that disables initial spacing.

## Blocking cases handled

### Deadlock prevention and Coffman's conditions

The four necessary Coffman conditions for deadlock are mutual exclusion, hold-and-wait, no preemption, and circular wait.

Dongles remain exclusive and are not forcibly taken from a compiling coder. To avoid a circular chain of coders each holding one dongle while waiting for another, the scheduler checks both dongles and reserves them together under `scheduler_mutex`. A waiting coder does not hold a partial pair. Availability checks and reservation cannot be interleaved by another scheduler operation.

A single coder is handled separately: it takes its only dongle and waits for shutdown instead of trying to lock the same mutex twice.

### Starvation prevention and resource contention

Pending requests receive FIFO or EDF priority for shared dongles. A lower-priority conflicting request cannot bypass a higher-priority one. Independent requests may proceed, avoiding unnecessary blocking behind an unrelated busy request. Defined initial submission order and odd-count spacing address the startup patterns that caused avoidable burnout in the tested cases.

These mechanisms have passed the described regression tests; they are not a proof of EDF liveness for every feasible configuration.

### Cooldown and waiting

On release, each dongle's `available_at_us` is set using monotonic microseconds plus the cooldown converted to microseconds. A one-microsecond guard for positive cooldowns prevents truncation from shortening the interval. Acquisition checks both ownership and this timestamp. Timed condition waits recheck cooldown expiration and initial startup offsets in intervals of at most 1 ms. When the computed delay is zero, eligibility is checked again under `scheduler_mutex` before entering an untimed wait. A cooldown or startup offset may have expired since the previous eligibility check: in that case, the coder returns to the acquisition loop immediately. Only a still-blocked request waits for a release/shutdown notification without periodic polling. Release and shutdown broadcast to waiters; submitting or granting a request does not broadcast because these actions cannot make a conflicting request eligible. Every wake-up rechecks eligibility under `scheduler_mutex`.

Long waits until the exact cooldown deadline were tested but caused late wake-ups and tight five-coder failures on this Mac. Short waits are therefore retained for time-based conditions; they are removed only when a state-change notification is needed.

### Burnout detection and shutdown

The monitor checks shared state between `usleep(500)` calls. Deadline updates reject a compilation start if that coder's deadline has already expired. The subject requires burnout reporting within 10 ms; the polling interval supports that goal, but OS scheduling and output delays still affect observed timing.

Each activity records its monotonic start before logging and waits until that start plus its configured duration. This avoids adding a fresh full-duration sleep after logging. Waits shorten near the deadline, with a final polling window of at most 100 microseconds of remaining time; they periodically check the stop flag. This reduces avoidable delay but cannot prevent OS preemption or blocked output. Shutdown broadcasts wake waiting threads, and all created threads are joined before synchronization objects are destroyed and allocated arrays are freed. Partial initialization failures clean up resources already created.

### Log serialization

`log_mutex` prevents messages from interleaving. `log_compile` holds both `state_mutex` and `log_mutex` across the two dongle lines and the compilation line, so the entire three-line group stays consecutive, including relative to burnout messages. Each action line is assembled in a fixed-size buffer and sent using `write`, including handling partial writes, so action output does not wait in a `printf` buffer when piped. An output-write failure stops normal activity; a slow or blocked output destination can still delay the program. Normal logging also checks the stop flag under `state_mutex`. The monitor sets that flag and prints burnout while holding the relevant locks, preventing subsequent normal action messages.

## Thread synchronization mechanisms

| Mechanism | Role |
| --- | --- |
| `pthread_create` / `pthread_join` | Start coder and monitor threads; wait for them before cleanup |
| `state_mutex` | Protect stop/start flags, deadline updates, and compilation-count updates and monitor reads |
| `scheduler_mutex` | Protect the heap, request sequences, availability checks, reservation, and release |
| Per-dongle `mutex` | Protect a short read or update of `in_use` and `available_at_us`; never held during compilation |
| `log_mutex` | Serialize action lines and complete three-line compilation groups |
| `start_cond` | Hold workers and monitor until shared timestamps and initial requests are ready |
| `scheduler_cond` | Notify waiting coders after scheduler changes and during shutdown |

For example, the monitor reads compilation timestamps under the same `state_mutex` used to update them. It cannot observe an update halfway through. Similarly, a scheduler operation checks and reserves both dongles while holding `scheduler_mutex`, preventing two coders from claiming the same resource.

Dongle state is accessed under `scheduler_mutex`, then one dongle mutex at a time; each dongle mutex is released before leaving the scheduler operation. The `in_use` flag reserves ownership throughout compilation. This avoids holding a dongle mutex and then acquiring `scheduler_mutex`, which previously produced a potential lock-order-inversion warning. When both are needed, scheduler operations acquire `scheduler_mutex` before `state_mutex`. Logging acquires `state_mutex` before `log_mutex`. The monitor releases `state_mutex` before calling the shutdown helper that acquires `scheduler_mutex`.

Condition waits release their associated mutex while sleeping and reacquire it before returning. Shared predicates are checked again after waking. The startup event is implemented with a Boolean `started` flag and `start_cond`, not a separate custom event library.

Elapsed-time calculations use `CLOCK_MONOTONIC`. Cooldowns and activity durations are checked in microseconds; user arguments, burnout timestamps, and logs remain in milliseconds. Absolute deadlines passed to the default `pthread_cond_timedwait` use `CLOCK_REALTIME`; these are separate clock domains and are not directly subtracted from each other.

## Validation and current limitations

Run checks from the repository root:

```sh
make re
make
norminette src include
python3 tests/check_wait.py
python3 tests/check_evaluation.py
python3 tests/check.py
python3 tests/check.py --sanitizer thread
python3 tests/check.py --sanitizer address
python3 tests/check_resources.py
python3 tests/check_logging.py
python3 tests/check_heap.py
python3 tests/check_edf_decisions.py
```

Validation on macOS, 2026-12-30:

| Check | Result |
| --- | --- |
| Build and Norminette 3.3.60 | Passed; unchanged `make` does not relink |
| Evaluation-sheet cases and 200-coder log groups | 24/24 passed (three runs per case) |
| General behavior regression | 32/32 passed |
| ThreadSanitizer | 20 general cases plus both 800 ms cooldown cases and the 200-coder logging case passed; no race or lock-order reports |
| AddressSanitizer | 20/20 passed; no invalid-access reports |
| Deterministic wait-expiry regression | Passed |
| Allocation/thread failure injection, live pipe, cooldown and partial writes | Passed |
| macOS `leaks` | Zero leaked bytes reported for completion, burnout and single-coder runs |

The previously failing `5 3000 200 200 200 10 800 fifo` case completed in all three evaluation runs. Those runs also checked each grant against the pending FIFO queue; the result does not rely on allowing later conflicting requests to overtake earlier ones.

All Python subprocess tests have a 30-second timeout. The runners build temporary copies and print their report directories. No diagnostic instrumentation is linked into the submitted executable.

`check_evaluation.py` repeats the seven evaluation-sheet benchmark cases three times, plus a 200-coder logging stress case. It verifies completed counters after joining threads, strict three-line compilation groups, final burnout output and its deadline, and resource availability and FIFO/EDF priority at every grant. Individual cases can be selected with `--case`, repetitions with `--runs`, and sanitizers with `--sanitizer thread` or `--sanitizer address`.

`check_wait.py` uses a controlled clock to reproduce cooldown and startup expiry between the eligibility check and entry to the wait. It also checks that occupied resources still use an event wait and a future cooldown uses a timed wait. This covers the previously found missed-expiry bug without relying on OS timing.

The general behavior runner covers zero-target handling, single-coder burnout, cooldowns and repeated 5/6/101/201-coder cases. The resource runner injects allocation and thread-creation failures, verifies cleanup, and checks live piped output and cooldown boundaries. Heap tests compare indexed lookup and pruned conflict searches with independent expectations after mixed insertions and removals.

For optional timing investigations, use `python3 tests/check_timing.py`, `python3 tests/check_scaling.py --compare-startup`, or `python3 tests/check_edf_trace.py`. These report timing-sensitive outcomes rather than proving universal liveness. The evaluation sheet limits its normal tests to at most 200 coders and avoids activity timings below 60 ms; larger-count and 410 ms boundary runs are additional stress tests.

Earlier versions failed the FIFO cooldown benchmarks, could enter an untimed wait after a cooldown had already expired, and allowed other messages inside compilation log groups. The current implementation addresses those cases with common initial request registration/spacing, a final readiness check before an untimed wait, and grouped compilation logging.

OS scheduling, system sleep and slow output can still delay execution. Passing finite tests does not establish liveness for every feasible configuration. The requested coder cap was removed: extremely large positive counts remain dependent on allocation and thread resources; integer-size checks and failure cleanup are not a guarantee against OS memory exhaustion.

Completion is checked globally under `state_mutex`. If all coders have reached the target, the monitor ends the simulation; otherwise it checks every coder for burnout, including coders already at their individual target. Counters saturate at the required target while coders continue working. A compilation-start log alone does not prove that the compilation completed.

The subject encourages test programs but says they need not be submitted and are not graded. The optional `tests/` scripts are excluded from the Makefile's source list and generate C harnesses only in temporary directories.

## Resources

- **Codexion subject, version 1.5:** project requirements, permitted functions, and evaluation constraints.
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) by Remzi H. Arpaci-Dusseau and Andrea C. Arpaci-Dusseau: chapters on threads, locks, condition variables, and concurrency bugs.
- [POSIX mutex locking](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_lock.html): mutex ownership and locking semantics.
- [POSIX condition waits](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_wait.html): waiting, mutex reacquisition, and timed waits.
- Local manual pages: `man pthread_create`, `man pthread_join`, `man pthread_cond_timedwait`, `man clock_gettime`, and, on macOS, `man leaks`.

### AI use

OpenAI Codex was used to explain the subject and threading concepts; review parsing, initialization, header declarations, and cleanup; provide code suggestions; and help create the initial `main` and Makefile. It also helped diagnose scheduling failures, implemented the approved FIFO/EDF startup-order and odd-count-spacing changes, created and ran regression, sanitizer, fault-injection, and leak checks, implemented the approved mutex-lifetime, grouped-logging, wait-predicate, and timing corrections, helped resolve Norm violations, and drafted this README from the source code and subject.

AI assistance included code generation and edits, not only proofreading. Its output and reported tests do not replace understanding the implementation, checking the subject, or peer review.
