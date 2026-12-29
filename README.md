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

Initial EDF requests are queued before the start barrier is released. Because initial deadlines are equal, odd coder IDs receive earlier sequence numbers than even IDs. For odd coder counts greater than one, initial grants are additionally spaced by:

```text
slots = floor(number_of_coders / 2)
resource_time = time_to_compile + dongle_cooldown
initial_offset = ceil(request_sequence * resource_time / slots)
```

Rounding is applied to the total offset, rather than to each interval, so fractional-millisecond spacing does not accumulate a full millisecond of delay per coder.

For five coders with a 200 ms compilation and a 50 ms cooldown, this gives the initial order `1, 3, 5, 2, 4`, spaced by 125 ms. This intentionally leaves some initially available capacity idle to establish staggered reuse of dongles around an odd ring. It is an implementation choice supporting EDF liveness, not a startup algorithm explicitly prescribed by the subject. Burnout monitoring remains active during these waits. Later requests use normal EDF arbitration without this initial offset.

The startup comparison in `tests/check_scaling.py --compare-startup` disables spacing only in a temporary copy. In the baseline comparison, `5 650 200 100 100 5 50 edf` completed 3/3 with spacing and burned out 3/3 without it. One unspaced trace starts coders 1/3 at 0 ms, 2/5 at 255 ms, and 4/1 at 507 ms; coder 3 then burns out at 650 ms. Starting independent coders together creates uneven later access on this odd ring. This demonstrates a benefit for that configuration, not a universal liveness proof.

## Blocking cases handled

### Deadlock prevention and Coffman's conditions

The four necessary Coffman conditions for deadlock are mutual exclusion, hold-and-wait, no preemption, and circular wait.

Dongles remain exclusive and are not forcibly taken from a compiling coder. To avoid a circular chain of coders each holding one dongle while waiting for another, the scheduler checks both dongles and reserves them together under `scheduler_mutex`. A waiting coder does not hold a partial pair. Availability checks and reservation cannot be interleaved by another scheduler operation.

A single coder is handled separately: it takes its only dongle and waits for shutdown instead of trying to lock the same mutex twice.

### Starvation prevention and resource contention

Pending requests receive FIFO or EDF priority for shared dongles. A lower-priority conflicting request cannot bypass a higher-priority one. Independent requests may proceed, avoiding unnecessary blocking behind an unrelated busy request. Deterministic EDF startup and odd-count spacing address the startup patterns that caused avoidable burnout in the tested cases.

These mechanisms have passed the described regression tests; they are not a proof of EDF liveness for every feasible configuration.

### Cooldown and waiting

On release, each dongle's `available_at_us` is set using monotonic microseconds plus the cooldown converted to microseconds. A one-microsecond guard for positive cooldowns prevents truncation from shortening the interval. Acquisition checks both ownership and this timestamp. Timed condition waits recheck cooldown expiration and initial startup offsets in intervals of at most 1 ms. When no time-based condition is pending, a coder waits for a release/shutdown notification without periodic polling. Release and shutdown broadcast to waiters; submitting or granting a request does not broadcast because these actions cannot make a conflicting request eligible. Every wake-up rechecks eligibility under `scheduler_mutex`.

Long waits until the exact cooldown deadline were tested but caused late wake-ups and tight five-coder failures on this Mac. Short waits are therefore retained for time-based conditions; they are removed only when a state-change notification is needed.

### Burnout detection and shutdown

The monitor checks shared state between `usleep(500)` calls. Deadline updates reject a compilation start if that coder's deadline has already expired. The subject requires burnout reporting within 10 ms; the polling interval supports that goal, but OS scheduling and output delays still affect observed timing.

Each activity records its monotonic start before logging and waits until that start plus its configured duration. This avoids adding a fresh full-duration sleep after logging. Waits shorten near the deadline, with a final polling window of at most 100 microseconds of remaining time; they periodically check the stop flag. This reduces avoidable delay but cannot prevent OS preemption or blocked output. Shutdown broadcasts wake waiting threads, and all created threads are joined before synchronization objects are destroyed and allocated arrays are freed. Partial initialization failures clean up resources already created.

### Log serialization

`log_mutex` prevents messages from interleaving. Each action line is assembled in a fixed-size buffer and sent using `write`, including handling partial writes, so action output does not wait in a `printf` buffer when piped. An output-write failure stops normal activity; a slow or blocked output destination can still delay the program. Normal logging also checks the stop flag under `state_mutex`. The monitor sets that flag and prints burnout while holding the relevant locks, preventing subsequent normal action messages.

## Thread synchronization mechanisms

| Mechanism | Role |
| --- | --- |
| `pthread_create` / `pthread_join` | Start coder and monitor threads; wait for them before cleanup |
| `state_mutex` | Protect stop/start flags, deadline updates, and compilation-count updates and monitor reads |
| `scheduler_mutex` | Protect the heap, request sequences, availability checks, reservation, and release |
| Per-dongle `mutex` | Protect a short read or update of `in_use` and `available_at_us`; never held during compilation |
| `log_mutex` | Serialize output |
| `start_cond` | Hold workers and monitor until shared timestamps and initial requests are ready |
| `scheduler_cond` | Notify waiting coders after scheduler changes and during shutdown |

For example, the monitor reads compilation timestamps under the same `state_mutex` used to update them. It cannot observe an update halfway through. Similarly, a scheduler operation checks and reserves both dongles while holding `scheduler_mutex`, preventing two coders from claiming the same resource.

Dongle state is accessed under `scheduler_mutex`, then one dongle mutex at a time; each dongle mutex is released before leaving the scheduler operation. The `in_use` flag reserves ownership throughout compilation. This avoids holding a dongle mutex and then acquiring `scheduler_mutex`, which previously produced a potential lock-order-inversion warning. When both are needed, scheduler operations acquire `scheduler_mutex` before `state_mutex`. Logging acquires `state_mutex` before `log_mutex`. The monitor releases `state_mutex` before calling the shutdown helper that acquires `scheduler_mutex`.

Condition waits release their associated mutex while sleeping and reacquire it before returning. Shared predicates are checked again after waking. The startup event is implemented with a Boolean `started` flag and `start_cond`, not a separate custom event library.

Elapsed-time calculations use `CLOCK_MONOTONIC`. Cooldowns and activity durations are checked in microseconds; user arguments, burnout timestamps, and logs remain in milliseconds. Absolute deadlines passed to the default `pthread_cond_timedwait` use `CLOCK_REALTIME`; these are separate clock domains and are not directly subtracted from each other.

## Validation and current limitations

Run the included Python 3 checks from the repository root:

```sh
python3 tests/check.py
python3 tests/check.py --sanitizer thread
python3 tests/check.py --sanitizer address
python3 tests/check_resources.py
python3 tests/check_logging.py
python3 tests/check_edf_decisions.py
python3 tests/check_heap.py
python3 tests/check_scaling.py --compare-startup
python3 tests/check_edf_trace.py --runs 30
python3 tests/check_timing.py
norminette src include
```

The Python runners build temporary executables or test harnesses and leave source files unchanged. Each subprocess test has a 30-second timeout; reports are saved in the temporary directory printed by the runner. The timing runner uses the existing executable, so run `make` first. Sanitizer runs use generous deadlines because instrumentation changes execution timing.

The behavior runner verifies completed counters after joining threads, not just compilation-start log counts. `check_resources.py` injects failure at each of the three project allocations and at the first/middle coder or monitor thread creation; it checks diagnostics, zero remaining project allocations, and termination. It also checks live piped output and 100 cooldown/ownership cycles. `check_logging.py` checks all five messages, maximum timestamp/ID values, forced partial writes, and a write failure. Fault-injection helpers exist only in the temporary harness and are not linked into the submitted executable.

Latest validation on macOS:

| Check | Result |
| --- | --- |
| Norminette 3.3.60, `src` and `include` | All files passed |
| Unchanged `make` | No relinking |
| Behavior suite | 32/32 passed, including repeated 5/6/101/201-coder cases |
| ThreadSanitizer, deadlock detection enabled | 20/20 passed; no data-race or lock-order-inversion reports |
| AddressSanitizer | 20/20 passed; no invalid-access reports (separate from leak detection) |
| Allocation/thread failure injection | 6/6 passed |
| Live pipe and microsecond cooldown checks | Passed |
| Log formatting, partial writes, and write-error handling | Passed |


### Scheduler review and scale checks

The scheduler now uses heap-order pruning and indexed lookup, and only polls when cooldown or initial spacing is pending. Validation of these changes included:

| Check | Result on this Mac |
| --- | --- |
| Independent four-coder eligibility oracle | 49,152 decisions matched |
| Mixed FIFO/EDF heap insertions and removals | 6,000 mutations plus drains; ordering, indices and conflict decisions passed under AddressSanitizer/UndefinedBehaviorSanitizer |
| Final behavior suite | 32/32 passed, including repeated 5/6/101/201-coder cases |
| Final ThreadSanitizer suite | 20/20 passed, no race or lock-order reports |
| `500 2000 200 200 200 3 0 edf` | 3/3 completed before and after the scheduler changes |
| `1000 2000 200 200 200 3 0 edf` | 3/3 completed before and after the scheduler changes |
| Final alternating tight five-coder comparison | Updated build 3/3 completed; previous build 2/3 completed |

Additional timing runs were not uniformly successful. One scaling batch had a four-coder EDF failure with a jump from 501 ms to 956577 ms, a five-coder failure with a similar multi-minute gap, and a shorter five-coder failure at 901 ms. An interrupted sanitizer batch completed 19/20, with its failed case jumping from 6 ms to 914154 ms; the subsequent final batch completed 20/20. These are retained observations, not silently counted as passes. The shorter failure's exact cause is not established by its action log. No universal EDF liveness guarantee or equivalence to a single-core evaluation machine is claimed.

The 500/1000-coder failure reported from a single-core environment was not reproduced here. Run `python3 tests/check_scaling.py --compare-startup` on the actual evaluation machine; each run has a 30-second timeout, and the runner records completed counters as well as action logs. Keeping the machine awake avoids one source of invalid timing comparisons, but cannot eliminate OS scheduling delays.

The 410 ms boundary case uses `4 410 200 100 100 5 0 edf`. Its nominal cycle consumes 400 ms, leaving only 10 ms for scheduling and execution overhead. An earlier failing log showed a coder entering debugging at 400 ms and refactoring at 512 ms, which leaves insufficient time for its 100 ms refactor before the 610 ms deadline. Because a coder requests its next dongles only after refactoring finishes, coder 2 could not yet submit its next request before its deadline. This establishes that the observed death was not a ready request being denied by EDF. The old log cannot distinguish the source of the phase delay (OS preemption, output/lock delay, or waiting overhead).

After changing activity waits to absolute phase deadlines, an alternating comparison completed 15/15 old-build runs and 14/15 updated-build runs. The updated failure contains a timestamp jump from 901 ms to 249185 ms, consistent with system sleep or process suspension; it is recorded as a failure, not silently excluded. Successful updated runs had maximum logged compile-start gaps of 400–401 ms; the old build ranged up to 409 ms. This small, non-deterministic sample is not proof of a performance improvement or universal liveness. Injecting a 3 ms delay into every output write caused both builds to burn out, confirming that slow output remains a timing limitation. A subsequent updated-build run with idle sleep inhibited (`caffeinate -i` on macOS) completed 10/10 repetitions of the four-coder case. Each execution retained a 30-second timeout. Repeat the timing runner on the evaluation machine while it remains awake.

A further investigation checked 49,152 four-coder eligibility decisions against an independent ring-based oracle: every pending-request subset, dongle busy mask, priority permutation, and both distinct deadlines and equal-deadline sequence ties. All matched. Thirty updated-build runs with per-worker in-memory tracing completed; all 656 observed grants respected resource availability and pending EDF priority. Traces are printed only after threads join. The longest observed noninitial request-to-grant interval was 4.677 ms, and the longest compile-start interval was 404.781 ms.

A separate test deliberately requested a 12 ms pause after coder 2's first debug phase. The measured pause was about 15 ms; refactoring began at 515 ms and the coder burned out at 610 ms, without ever issuing its next dongle request. This reproduces the original failure mechanism without an EDF ordering violation. The evidence supports phase/execution delay as the explanation for that four-coder failure; it is not a proof of liveness for every configuration or a guarantee against OS/output stalls. `check_edf_trace.py` reports burnouts rather than hiding them, and its deliberately delayed run is expected to burn out.

A second batch of 30 traced runs also completed, with extra tracing around sleep calls and logging. It recorded sleep overshoot up to 7.551 ms, with all four coders affected around the same instant. However, a separate batch using the ordinary, uninstrumented executable completed only 8/10 runs: one failure jumped from 1100 ms to 132977 ms, and the other had no normal action output between 300 ms and burnout at 410 ms. Idle-sleep inhibition does not prevent explicit sleep, process suspension, or scheduling delays. Tracing itself can change scheduling; successful traced runs do not establish that the normal executable will always meet this tight boundary. These observations preceded the heap-traversal and waiting-efficiency changes described above.


The subject encourages test programs but says they need not be submitted and are not graded. The optional `tests/` scripts are useful during the defence, are excluded from the Makefile's source list, and generate their C harnesses only in temporary directories. Do not submit generated test binaries or temporary logs.


FIFO retains actual request-arrival ordering. Its initial requests are not rearranged into odd/even groups to improve benchmark results. Only EDF uses the explicitly described initial equal-deadline ordering. FIFO can burn out on a configuration feasible under a different schedule: an earlier conflicting request may hold back a later request. The subject's feasible-parameter liveness requirement applies to EDF, not FIFO. Both `check_timing.py` and `check_scaling.py` exercise `4 410 200 100 100 5 0 fifo`; its outcome depends on startup arrival order and execution timing.

Completion is checked globally under `state_mutex`. If all coders have reached the target, the monitor ends the simulation successfully; otherwise it checks every coder for burnout, including coders already at their individual target. Internal completion counters saturate at the required target to avoid overflow while coders continue working. Consequently, action logs may contain more compilation starts than the target, and a final in-progress compilation can be interrupted by shutdown. A compilation-start log alone does not prove that the compilation completed.

## Resources

- **Codexion subject, version 1.5:** project requirements, permitted functions, and evaluation constraints.
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) by Remzi H. Arpaci-Dusseau and Andrea C. Arpaci-Dusseau: chapters on threads, locks, condition variables, and concurrency bugs.
- [POSIX mutex locking](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_lock.html): mutex ownership and locking semantics.
- [POSIX condition waits](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_wait.html): waiting, mutex reacquisition, and timed waits.
- Local manual pages: `man pthread_create`, `man pthread_join`, `man pthread_cond_timedwait`, `man clock_gettime`, and, on macOS, `man leaks`.

### AI use

OpenAI Codex was used to explain the subject and threading concepts; review parsing, initialization, header declarations, and cleanup; provide code suggestions; and help create the initial `main` and Makefile. It also helped diagnose scheduling failures, implemented the approved EDF startup-order and odd-count-spacing changes, created and ran regression, sanitizer, fault-injection, and leak checks, implemented the approved mutex-lifetime, logging, and timing corrections, helped resolve Norm violations, and drafted this README from the source code and subject.

AI assistance included code generation and edits, not only proofreading. Its output and reported tests do not replace understanding the implementation, checking the subject, or peer review.
