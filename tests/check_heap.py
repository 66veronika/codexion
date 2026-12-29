#!/usr/bin/env python3
"""Check heap order, indexed lookup and conflict pruning after mixed mutations."""
from pathlib import Path
import tempfile
from check import ROOT, execute

root = Path(tempfile.mkdtemp(prefix='codexion-heap-'))
helper = root / 'test.c'
helper.write_text(r'''
#include "codexion.h"
#include <assert.h>
static int before(t_data *d, t_request *a, t_request *b)
{
    if (d->scheduler == EDF && a->deadline != b->deadline)
        return a->deadline < b->deadline;
    return a->sequence < b->sequence;
}
static void verify(t_data *d, int *present)
{
    int i, j, at, expected, other;
    t_request *a, *b;
    for (i = 1; i < d->heap.size; i++)
        assert(!before(d, &d->heap.requests[i], &d->heap.requests[(i - 1) / 2]));
    for (i = 0; i < 31; i++) {
        at = heap_find(d, &d->coders[i]);
        assert((at >= 0) == present[i]);
        assert(d->coders[i].heap_index == at);
        if (at < 0) continue;
        a = &d->heap.requests[at];
        expected = 0;
        for (j = 0; j < d->heap.size; j++) {
            b = &d->heap.requests[j];
            other = b->coder->id - 1;
            if ((other == (i + 1) % 31 || other == (i + 30) % 31)
                && before(d, b, a)) expected = 1;
        }
        assert(has_conflicting_priority(d, a) == expected);
    }
}
int main(void)
{
    t_data d;
    t_request request;
    int present[31] = {0};
    int policy, n, id, i;
    unsigned int random = 1234567;
    memset(&d, 0, sizeof(d));
    d.number_of_coders = 31;
    assert(init_all(&d) == 0);
    pthread_mutex_lock(&d.scheduler_mutex);
    for (policy = FIFO; policy <= EDF; policy++) {
        d.scheduler = policy;
        for (n = 0; n < 3000; n++) {
            random = random * 1664525u + 1013904223u;
            id = (random >> 8) % 31;
            if (present[id]) heap_remove(&d, heap_find(&d, &d.coders[id]));
            else {
                request.coder = &d.coders[id];
                request.deadline = (random >> 16) % 17;
                request.sequence = n;
                assert(heap_push(&d, request) == 0);
            }
            present[id] = !present[id];
            verify(&d, present);
        }
        for (i = 0; i < 31; i++) {
            if (present[i]) heap_remove(&d, heap_find(&d, &d.coders[i]));
            present[i] = 0;
            verify(&d, present);
        }
    }
    pthread_mutex_unlock(&d.scheduler_mutex);
    cleanup_all(&d);
    return 0;
}
''')
exe = root / 'test'
code, out, err = execute(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                          '-fsanitize=address,undefined', '-I' + str(ROOT / 'include'),
                          *[str(p) for p in (ROOT / 'src').rglob('*.c') if p.name != 'main.c'],
                          str(helper), '-o', str(exe)])
assert code == 0, out + err
code, out, err = execute([str(exe)])
assert code == 0 and not err, out + err
print('PASS: 6,000 mixed FIFO/EDF mutations plus drains; heap order, indices, and independent conflict oracle')
print('Reports:', root)
