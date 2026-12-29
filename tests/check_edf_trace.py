#!/usr/bin/env python3
"""Trace a temporary four-coder build; never instrument submission sources.

Each worker writes only its own memory buffer. Traces are printed after join.
Independent assertions check each grant against all pending requests.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(command, env=None):
    p = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                         text=True, start_new_session=True, env=env)
    try:
        out, err = p.communicate(timeout=30)
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        out, err = p.communicate()
        raise AssertionError('30-second timeout')
    return p.returncode, out, err


def replace(path, old, new):
    text = path.read_text()
    assert old in text, f'instrumentation marker missing: {path}: {old}'
    path.write_text(text.replace(old, new))


def build(root):
    shutil.copytree(ROOT / 'src', root / 'src')
    shutil.copytree(ROOT / 'include', root / 'include')
    header = root / 'include/codexion.h'
    replace(header, '\tint\t\t\tid;', '''
    int trace_n;
    struct { long time; long value; char event; } trace_events[256];
\tint\t\t\tid;''')
    with header.open('a') as f:
        f.write('\nvoid trace_event(t_coder *, char, long);\n'
                'void trace_grant(t_coder *);\n'
                'void trace_dump(t_data *);\n'
                'void trace_delay(t_coder *);\n')
    replace(root / 'src/coders/coders.c', '\t\tdata->coders[i].id = i + 1;',
            '\t\tdata->coders[i].trace_n = 0;\n\t\tdata->coders[i].id = i + 1;')
    replace(root / 'src/simulation/init.c', 'void\tcleanup_all(t_data *data)\n{',
            'void\tcleanup_all(t_data *data)\n{\n\ttrace_dump(data);')
    coder = root / 'src/coders/coder.c'
    replace(coder, '\tlog_action(coder, "has taken a dongle");\n\tlog_action',
            '\ttrace_event(coder, \'C\', start);\n\tlog_action(coder, "has taken a dongle");\n\tlog_action')
    replace(coder, '\tif (result == 0)\n', '\ttrace_event(coder, \'c\', result);\n\tif (result == 0)\n')
    replace(coder, '\tlog_action(coder, "is debugging");',
            '\ttrace_event(coder, \'D\', start);\n\tlog_action(coder, "is debugging");')
    replace(coder, '\tstart = get_time_us();\n\tlog_action(coder, "is refactoring");',
            '\ttrace_event(coder, \'d\', 0);\n\ttrace_delay(coder);\n'
            '\tstart = get_time_us();\n\ttrace_event(coder, \'F\', start);\n\tlog_action(coder, "is refactoring");')
    replace(coder, '\treturn (0);\n}\n\nstatic void\tsingle_coder',
            '\ttrace_event(coder, \'f\', 0);\n\treturn (0);\n}\n\nstatic void\tsingle_coder')
    # Attribute delays to the phase wait, sleep wake-up, or serialized logging.
    replace(header, 'simulation_sleep_until(t_data *data, long deadline)',
            'simulation_sleep_until(t_coder *coder, long deadline)')
    replace(coder, 'simulation_sleep_until(data,', 'simulation_sleep_until(coder,')
    timing = root / 'src/utils/timing.c'
    replace(timing, 'simulation_sleep_until(t_data *data, long deadline)',
            'simulation_sleep_until(t_coder *coder, long deadline)')
    replace(timing, '\tlong\tremaining;',
            '\tt_data *data = coder->data;\n\tlong before, elapsed;\n\tlong\tremaining;')
    replace(timing, '\twhile (!simulation_stopped(data))',
            "\ttrace_event(coder, 'W', deadline);\n\twhile (!simulation_stopped(data))")
    replace(timing, '\t\t\tusleep(delay);',
            "\t\t\tbefore = get_time_us();\n\t\t\tusleep(delay);\n"
            "\t\t\telapsed = get_time_us() - before;\n"
            "\t\t\tif (elapsed > delay + 2000) trace_event(coder, 'O', elapsed - delay);")
    replace(timing, '\treturn (1);\n}\n\nint\tupdate_compile_time',
            "\ttrace_event(coder, 'X', deadline);\n\treturn (1);\n}\n\nint\tupdate_compile_time")
    logger = root / 'src/utils/log.c'
    replace(logger, '\tdata = coder->data;',
            "\ttrace_event(coder, 'L', 0);\n\tdata = coder->data;")
    replace(logger, '\tpthread_mutex_unlock(&data->state_mutex);',
            "\tpthread_mutex_unlock(&data->state_mutex);\n\ttrace_event(coder, 'l', 0);")
    scheduler = root / 'src/scheduler/scheduler_request.c'
    replace(scheduler, '\tpthread_mutex_lock(&data->scheduler_mutex);',
            '\ttrace_event(coder, \'Q\', 0);\n\tpthread_mutex_lock(&data->scheduler_mutex);\n\ttrace_event(coder, \'K\', 0);')
    replace(scheduler, '\treturn (heap_push(data, request));',
            '\ttrace_event(coder, \'E\', request.deadline * 1000);\n\treturn (heap_push(data, request));')
    replace(scheduler, '\theap_remove(data, heap_find(data, coder));',
            '\ttrace_grant(coder);\n\theap_remove(data, heap_find(data, coder));')
    replace(root / 'src/dongles/dongle_access.c', '\tpthread_cond_broadcast(&data->scheduler_cond);',
            '\ttrace_event(coder, \'R\', available);\n\tpthread_cond_broadcast(&data->scheduler_cond);')
    helper = root / 'trace.c'
    helper.write_text(r'''
#include "codexion.h"
#include <assert.h>
void trace_event(t_coder *c, char event, long value)
{
    int n = c->trace_n++;
    assert(n < 256);
    c->trace_events[n].time = get_time_us();
    c->trace_events[n].event = event;
    c->trace_events[n].value = value;
}
void trace_grant(t_coder *c)
{
    t_data *d = c->data;
    t_request *self = NULL;
    int i, overlap, earlier;
    for (i = 0; i < d->heap.size; i++)
        if (d->heap.requests[i].coder == c) self = &d->heap.requests[i];
    assert(self);
    assert(!c->left_dongle->in_use && !c->right_dongle->in_use);
    assert(get_time_us() >= c->left_dongle->available_at_us);
    assert(get_time_us() >= c->right_dongle->available_at_us);
    for (i = 0; i < d->heap.size; i++) {
        t_request *r = &d->heap.requests[i];
        t_coder *o = r->coder;
        if (o == c) continue;
        overlap = o->left_dongle == c->left_dongle
            || o->left_dongle == c->right_dongle
            || o->right_dongle == c->left_dongle
            || o->right_dongle == c->right_dongle;
        earlier = r->deadline < self->deadline
            || (r->deadline == self->deadline && r->sequence < self->sequence);
        assert(!(overlap && earlier));
    }
    trace_event(c, 'G', self->deadline * 1000);
}
void trace_delay(t_coder *c)
{
    char *delay = getenv("EDF_DELAY_US");
    if (c->id == 2 && delay && c->compiles_done == 1) {
        trace_event(c, 'I', atoi(delay));
        usleep(atoi(delay));
        trace_event(c, 'J', 0);
    }
}
void trace_dump(t_data *d)
{
    int i, j;
    for (i = 0; i < d->number_of_coders; i++) {
        t_coder *c = &d->coders[i];
        fprintf(stderr, "COUNT %d %d\n", c->id, c->compiles_done);
        for (j = 0; j < c->trace_n; j++)
            fprintf(stderr, "TRACE %d %ld %c %ld\n", c->id,
                c->trace_events[j].time - d->start_time * 1000,
                c->trace_events[j].event, c->trace_events[j].value);
    }
}
''')
    exe = root / 'codexion'
    code, out, err = run(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                         '-I' + str(root / 'include'),
                         *map(str, sorted((root / 'src').rglob('*.c'))),
                         str(helper), '-o', str(exe)])
    assert code == 0, out + err
    return exe



def summarize(out, err):
    events = {i: [] for i in range(1, 5)}
    deaths = [line for line in out.splitlines() if line.endswith('burned out')]
    for line in err.splitlines():
        if line.startswith('TRACE '):
            _, coder, timestamp, event, value = line.split()
            events[int(coder)].append((int(timestamp), event, int(value)))
    summary = {'burnout': bool(deaths),
               'max_sleep_overshoot_us': max(
                   (value for group in events.values() for _, event, value in group
                    if event == 'O'), default=0)}
    if deaths:
        timestamp, coder = map(int, deaths[0].split()[:2])
        summary['burnout_ms'] = timestamp
        summary['coder'] = coder
        summary['last_events'] = events[coder][-12:]
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runs', type=int, default=30)
    options = parser.parse_args()
    root = Path(tempfile.mkdtemp(prefix='codexion-edf-trace-'))
    exe = build(root)
    results = []
    for n in range(options.runs + 1):
        injected = n == options.runs
        env = os.environ.copy()
        env.pop('EDF_DELAY_US', None)
        if injected:
            env['EDF_DELAY_US'] = '12000'
        code, out, err = run([str(exe), '4', '410', '200', '100', '100', '5', '0', 'edf'], env)
        name = 'injected-12ms' if injected else f'normal-{n + 1}'
        (root / (name + '.log')).write_text(out + '\n' + err)
        assert code == 0, err
        death = 'burned out' in out
        if not death:
            counts = [int(x.split()[2]) for x in err.splitlines() if x.startswith('COUNT ')]
            assert len(counts) == 4 and min(counts) >= 5
        results.append({'run': name, **summarize(out, err)})
        print(name, 'BURNOUT' if death else 'COMPLETED', flush=True)
    (root / 'results.json').write_text(json.dumps(results, indent=2))
    print('Reports:', root, flush=True)
    print('All observed grants respected priority and availability.', flush=True)


if __name__ == '__main__':
    main()
