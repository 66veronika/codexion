#!/usr/bin/env python3
"""Check four-coder eligibility decisions without relying on OS timing."""
from pathlib import Path
import shutil
import tempfile
from check import ROOT, execute as run

root = Path(tempfile.mkdtemp(prefix='codexion-edf-decisions-'))
shutil.copytree(ROOT / 'src', root / 'src')
shutil.copytree(ROOT / 'include', root / 'include')
source = root / 'src/scheduler.c'
with source.open('a') as f:
    f.write('\nint test_turn(t_coder *c) { return can_take_dongles(c, get_time_us()); }\n')
helper = root / 'test.c'
helper.write_text(r'''
#include "codexion.h"
#include <assert.h>
int test_turn(t_coder *);
int main(void)
{
    t_data d;
    int a, b, c, e, ranks[4], mode, pending, busy, i, j, expected;
    long checked = 0;
    t_request *r;
    memset(&d, 0, sizeof(d));
    d.num_coders = 4;
    d.time_to_burnout = 410;
    d.scheduler = EDF;
    assert(init_data(&d) == 0);
    pthread_mutex_lock(&d.mutex);
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++)
    for (c = 0; c < 4; c++) for (e = 0; e < 4; e++) {
        if (a == b || a == c || a == e || b == c || b == e || c == e) continue;
        ranks[0] = a; ranks[1] = b; ranks[2] = c; ranks[3] = e;
        for (mode = 0; mode < 2; mode++)
        for (pending = 0; pending < 16; pending++)
        for (busy = 0; busy < 16; busy++) {
            for (i = 0; i < 4; i++) {
                d.dongles[i].heap.size = 0;
                d.coders[i].queued = 0;
            }
            for (i = 0; i < 4; i++) {
                d.dongles[i].in_use = !!(busy & (1 << i));
                d.dongles[i].available_at_us = 0;
                if (pending & (1 << i)) {
                    r = &d.coders[i].request;
                    d.coders[i].queued = 1;
                    r->coder = &d.coders[i];
                    r->deadline_us = 1000 + (mode == 0 ? ranks[i] : 0);
                    r->sequence = mode == 0 ? 3 - ranks[i] : ranks[i];
                    assert(heap_push(&d, &d.coders[i].left->heap, r) == 0);
                    assert(heap_push(&d, &d.coders[i].right->heap, r) == 0);
                }
            }
            for (i = 0; i < 4; i++) {
                /* Ring neighbours share a dongle; opposite coders do not. */
                expected = !!(pending & (1 << i));
                if (d.coders[i].left->in_use
                    || d.coders[i].right->in_use) expected = 0;
                for (j = 0; j < 4; j++)
                    if (j != i && j != (i + 2) % 4
                        && (pending & (1 << j)) && ranks[j] < ranks[i])
                        expected = 0;
                assert(test_turn(&d.coders[i]) == expected);
                checked++;
            }
        }
    }
    pthread_mutex_unlock(&d.mutex);
    cleanup_data(&d);
    printf("PASS: %ld four-coder decisions (all request subsets, busy masks, "
        "priority orders, distinct deadlines and equal-deadline ties)\n", checked);
    return (0);
}
''')
exe = root / 'test'
code, out, err = run(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                     '-I' + str(root / 'include'),
                     *[str(p) for p in sorted((root / 'src').rglob('*.c'))
                       if p.name != 'main.c'], str(helper), '-o', str(exe)])
assert code == 0, out + err
code, out, err = run([str(exe)])
assert code == 0, out + err
print(out.strip())
print('Reports:', root)
