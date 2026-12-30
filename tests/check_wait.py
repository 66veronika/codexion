#!/usr/bin/env python3
"""Deterministically check expiry between eligibility testing and waiting."""
from pathlib import Path
import shutil
import tempfile
from check import ROOT, execute

root = Path(tempfile.mkdtemp(prefix='codexion-wait-regression-'))
shutil.copytree(ROOT / 'src', root / 'src')
shutil.copytree(ROOT / 'include', root / 'include')
with (root / 'src/scheduler.c').open('a') as f:
    f.write('\nvoid test_wait_for_dongles(t_coder *c) { wait_for_dongles(c); }\n')
helper = root / 'test.c'
helper.write_text(r'''
#undef clock_gettime
#undef pthread_cond_wait
#undef pthread_cond_timedwait
#include "codexion.h"
#include <assert.h>
void test_wait_for_dongles(t_coder *c);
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
    (void)condition; (void)mutex;
    assert(timeout->tv_sec * 1000000 + timeout->tv_nsec / 1000
        == now_us + 1000);
    timed_waits++;
    return 0;
}
int main(void)
{
    t_data d;
    int i;
    memset(&d, 0, sizeof(d));
    d.num_coders = 5;
    d.time_to_compile = 120;
    d.dongle_cooldown = 60;
    d.scheduler = FIFO;
    assert(init_data(&d) == 0);
    pthread_mutex_lock(&d.mutex);
    assert(queue_request(&d.coders[1], LONG_MAX) == 0);
    d.coders[0].left->in_use = 1;
    d.coders[0].right->in_use = 1;
    pthread_mutex_unlock(&d.mutex);
    release_dongles(&d.coders[0]);
    pthread_mutex_lock(&d.mutex);
    assert(!can_take_dongles(&d.coders[1], get_time_us()));
    now_us += 60001;
    test_wait_for_dongles(&d.coders[1]);
    assert(can_take_dongles(&d.coders[1], get_time_us()));
    assert(waits == 0 && timed_waits == 1);
    d.coders[0].left->in_use = 1;
    d.coders[0].right->in_use = 1;
    test_wait_for_dongles(&d.coders[1]);
    assert(waits == 1 && timed_waits == 1);
    pthread_mutex_unlock(&d.mutex);
    release_dongles(&d.coders[0]);
    pthread_mutex_lock(&d.mutex);
    test_wait_for_dongles(&d.coders[1]);
    assert(waits == 1 && timed_waits == 2);
    for (i = 0; i < 5; i++) {
        d.dongles[i].in_use = 0;
        d.dongles[i].available_at_us = 0;
    }
    d.coders[1].ready_at_us = get_time_us() + 60000;
    assert(!can_take_dongles(&d.coders[1], get_time_us()));
    now_us += 60000;
    test_wait_for_dongles(&d.coders[1]);
    assert(can_take_dongles(&d.coders[1], get_time_us()));
    assert(waits == 1 && timed_waits == 3);
    pthread_mutex_unlock(&d.mutex);
    cleanup_data(&d);
    return 0;
}
''')
exe = root / 'test'
code, out, err = execute(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                          '-I' + str(root / 'include'),
                          '-Dclock_gettime=test_clock_gettime',
                          '-Dpthread_cond_wait=test_wait',
                          '-Dpthread_cond_timedwait=test_timedwait',
                          *[str(p) for p in (root / 'src').rglob('*.c') if p.name != 'main.c'],
                          str(helper), '-o', str(exe)])
assert code == 0, out + err
code, out, err = execute([str(exe)])
assert code == 0, out + err
print('PASS: cooldown/startup expiry use a 1 ms timer; only occupied resources use a release-notification wait')
print('Reports:', root)
