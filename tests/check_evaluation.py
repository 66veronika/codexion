#!/usr/bin/env python3
"""Run the evaluation-sheet cases with counter, priority and ownership checks.

All instrumentation is applied to temporary copies. Each process has a
30-second timeout. Compilation log groups are checked by check.check().
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import tempfile
from check import ROOT, execute, check

CASES = {
    'single': ([1, 800, 200, 200, 200, 10, 0, 'fifo'], True),
    'easy-fifo': ([5, 2000, 200, 200, 200, 10, 0, 'fifo'], False),
    'easy-edf': ([5, 2000, 200, 200, 200, 7, 0, 'edf'], False),
    'burnout': ([5, 500, 200, 200, 200, 10, 0, 'fifo'], True),
    'cooldown-400-fifo': ([5, 3000, 200, 200, 200, 10, 400, 'fifo'], False),
    'cooldown-800-fifo': ([5, 3000, 200, 200, 200, 10, 800, 'fifo'], False),
    'cooldown-800-edf': ([5, 3000, 200, 200, 200, 10, 800, 'edf'], False),
    'log-groups-200': ([200, 5000, 200, 200, 200, 1, 0, 'edf'], False),
}


def build(root, sanitizer):
    shutil.copytree(ROOT / 'src', root / 'src')
    shutil.copytree(ROOT / 'include', root / 'include')
    source = root / 'src/init.c'
    text = source.read_text()
    marker = 'void\tcleanup_data(t_data *data)\n{'
    assert marker in text
    source.write_text(text.replace(marker, marker + '''
    int test_i;
    for (test_i = 0; test_i < data->num_coders; test_i++)
        fprintf(stderr, "TEST_COUNT %d %d\\n", test_i + 1,
            data->coders[test_i].compiles_done);
'''))
    source = root / 'src/scheduler.c'
    text = source.read_text()
    helper = r'''
static void audit_grant(t_coder *c)
{
    t_data *d = c->data;
    t_request *self = &c->request;
    int i, overlap, earlier;
    assert(!c->left->in_use && !c->right->in_use);
    assert(get_time_us() >= c->left->available_at_us);
    assert(get_time_us() >= c->right->available_at_us);
    for (i = 0; i < d->num_coders; i++) {
        if (!d->coders[i].queued) continue;
        t_request *other = &d->coders[i].request;
        t_coder *o = other->coder;
        if (o == c) continue;
        overlap = o->left == c->left
            || o->left == c->right
            || o->right == c->left
            || o->right == c->right;
        earlier = other->sequence < self->sequence;
        if (d->scheduler == EDF && other->deadline_us != self->deadline_us)
            earlier = other->deadline_us < self->deadline_us;
        assert(!(overlap && earlier));
    }
}
'''
    text = text.replace('#include "codexion.h"', '#include "codexion.h"\n#include <assert.h>\n' + helper)
    marker = '\t\t\ttake_dongles(coder, now);'
    assert marker in text
    source.write_text(text.replace(marker, '\t\t\taudit_grant(coder);\n' + marker))
    flags = ['-Wall', '-Wextra', '-Werror', '-pthread', '-g']
    if sanitizer:
        flags += ['-O1', '-fsanitize=' + sanitizer]
    exe = root / 'codexion'
    code, out, err = execute(['cc', *flags, '-I' + str(root / 'include'),
                              *map(str, sorted((root / 'src').rglob('*.c'))),
                              '-o', str(exe)])
    assert code == 0, out + err
    return exe


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runs', type=int, default=3)
    parser.add_argument('--case', choices=CASES, action='append')
    parser.add_argument('--sanitizer', choices=['thread', 'address'])
    args = parser.parse_args()
    if args.runs < 1:
        parser.error('--runs must be positive')
    root = Path(tempfile.mkdtemp(prefix='codexion-evaluation-'))
    exe = build(root, args.sanitizer)
    env = os.environ.copy()
    env['TSAN_OPTIONS'] = 'detect_deadlocks=1:second_deadlock_stack=1'
    results = []
    for name in args.case or CASES:
        values, death = CASES[name]
        for trial in range(1, args.runs + 1):
            row = dict(case=name, trial=trial, passed=False)
            try:
                out, err = check(exe, values, death, env,
                                 root / f'{name}-{trial}.log')
                if death:
                    timestamp = int(out.splitlines()[-1].split()[0])
                    assert values[1] <= timestamp <= values[1] + 10, timestamp
                row['passed'] = True
            except AssertionError as error:
                row['error'] = str(error)
            results.append(row)
            (root / 'results.json').write_text(json.dumps(results, indent=2))
            print(row, flush=True)
    passed = sum(row['passed'] for row in results)
    print(f'{passed}/{len(results)} passed. Reports: {root}', flush=True)
    return passed != len(results)


if __name__ == '__main__':
    raise SystemExit(main())
