#!/usr/bin/env python3
"""Deterministically check expiry between eligibility testing and waiting."""
from pathlib import Path
import tempfile
from check import ROOT, execute

root = Path(tempfile.mkdtemp(prefix='codexion-wait-regression-'))
helper = root / 'test.c'
helper.write_text(r'''
#undef clock_gettime
#undef pthread_cond_wait
#undef pthread_cond_timedwait
#include "codexion.h"
#include <assert.h>
static long now_us = 1000000;
static int waits, timed_waits;
int test_clock_gettime(clockid_t clock, struct timespec *ts)
{
    (void)clock;
    ts->tv_sec = now_us / 1000000;
    ts->tv_nsec = (now_us % 1000000) * 1000;
    return 0;
}
int test_wait(pthread_cond_t *condition, pthread_mutex_t *mutex)
{
    (void)condition; (void)mutex;
    waits++;
    return 0;
}
int test_timedwait(pthread_cond_t *condition, pthread_mutex_t *mutex,
                  const struct timespec *timeout)
{
    (void)condition; (void)mutex; (void)timeout;
    timed_waits++;
    return 0;
}
int main(void)
{
    t_data d;
    t_request request;
    int i;
    memset(&d, 0, sizeof(d));
    d.number_of_coders = 5;
    d.time_to_compile = 120;
    d.dongle_cooldown = 60;
    d.scheduler = FIFO;
    assert(init_all(&d) == 0);
    pthread_mutex_lock(&d.scheduler_mutex);
    request.coder = &d.coders[1];
    request.sequence = 5;
    request.deadline = LONG_MAX;
    assert(heap_push(&d, request) == 0);
    reserve_dongles(&d.coders[0]);
    pthread_mutex_unlock(&d.scheduler_mutex);
    release_dongles(&d.coders[0]);
    pthread_mutex_lock(&d.scheduler_mutex);
    assert(!is_coder_turn(&d.coders[1]));
    now_us += 60001;
    wait_for_turn(&d.coders[1]);
    assert(is_coder_turn(&d.coders[1]));
    assert(waits == 0 && timed_waits == 0);
    reserve_dongles(&d.coders[0]);
    wait_for_turn(&d.coders[1]);
    assert(waits == 1 && timed_waits == 0);
    pthread_mutex_unlock(&d.scheduler_mutex);
    release_dongles(&d.coders[0]);
    pthread_mutex_lock(&d.scheduler_mutex);
    wait_for_turn(&d.coders[1]);
    assert(waits == 1 && timed_waits == 1);
    for (i = 0; i < 5; i++) set_dongle_state(&d.dongles[i], 0, 0);
    heap_remove(&d, heap_find(&d, &d.coders[1]));
    request.sequence = 1;
    assert(heap_push(&d, request) == 0);
    d.start_time = get_time_ms();
    d.dongle_cooldown = 0;
    assert(!is_coder_turn(&d.coders[1]));
    now_us += 60000;
    wait_for_turn(&d.coders[1]);
    assert(is_coder_turn(&d.coders[1]));
    assert(waits == 1 && timed_waits == 1);
    pthread_mutex_unlock(&d.scheduler_mutex);
    cleanup_all(&d);
    return 0;
}
''')
exe = root / 'test'
code, out, err = execute(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                          '-I' + str(ROOT / 'include'),
                          '-Dclock_gettime=test_clock_gettime',
                          '-Dpthread_cond_wait=test_wait',
                          '-Dpthread_cond_timedwait=test_timedwait',
                          *[str(p) for p in (ROOT / 'src').rglob('*.c') if p.name != 'main.c'],
                          str(helper), '-o', str(exe)])
assert code == 0, out + err
code, out, err = execute([str(exe)])
assert code == 0, out + err
print('PASS: expired cooldown/startup do not wait; busy resources wait; future cooldown uses a timer')
print('Reports:', root)
