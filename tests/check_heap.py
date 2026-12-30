#!/usr/bin/env python3
"""Check two-entry heaps against independent FIFO/EDF priority expectations."""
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
    if (d->scheduler == EDF && a->deadline_us != b->deadline_us)
        return a->deadline_us < b->deadline_us;
    return a->sequence < b->sequence;
}
int main(void)
{
    t_data d;
    t_heap heap;
    t_request a, b, extra;
    t_request *first, *second;
    int policy, n;
    unsigned int random = 1234567;
    memset(&d, 0, sizeof(d));
    memset(&heap, 0, sizeof(heap));
    memset(&extra, 0, sizeof(extra));
    for (policy = FIFO; policy <= EDF; policy++) {
        d.scheduler = policy;
        for (n = 0; n < 3000; n++) {
            random = random * 1664525u + 1013904223u;
            a.deadline_us = (random >> 16) % 17;
            b.deadline_us = (random >> 8) % 17;
            a.sequence = random % 2;
            b.sequence = 1 - a.sequence;
            first = before(&d, &a, &b) ? &a : &b;
            second = first == &a ? &b : &a;
            assert(heap_peek(&heap) == NULL);
            assert(heap_push(&d, &heap, &a) == 0);
            assert(heap_peek(&heap) == &a);
            assert(heap_push(&d, &heap, &b) == 0);
            assert(heap_peek(&heap) == first);
            assert(heap_push(&d, &heap, &extra) == 1);
            assert(heap.size == 2 && heap_peek(&heap) == first);
            heap_pop(&heap);
            assert(heap_peek(&heap) == second);
            heap_pop(&heap);
            assert(heap_peek(&heap) == NULL && heap.size == 0);
            heap_pop(&heap);
            assert(heap.size == 0);
        }
    }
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
print('PASS: 6,000 FIFO/EDF queue cycles; root ordering, ties, capacity and empty pops')
print('Reports:', root)
