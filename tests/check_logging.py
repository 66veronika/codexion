#!/usr/bin/env python3
"""Check log formatting and error handling."""
from pathlib import Path
import tempfile
import subprocess

r = Path(tempfile.mkdtemp(prefix='codexion-log-check-'))
(r / 'test.c').write_text('''#include "codexion.h"
#include <assert.h>
int main(void)
{
    t_data d;
    memset(&d, 0, sizeof(d));
    d.start_time_us = 1000000;
    print_compile(&d, 1, 1005000);
    print_log(&d, 1, "is debugging", 1010000);
    print_log(&d, 1, "is refactoring", 1020000);
    print_log(&d, 1, "burned out", 1030000);
    assert(d.stopped == 0);
    return (0);
}
''')
p = subprocess.run(['cc', '-Wall', '-Wextra', '-Werror', '-pthread', '-Iinclude',
                    'src/utils.c', 'src/monitor.c', str(r / 'test.c'), '-o', str(r / 'test')],
                   capture_output=True, text=True, timeout=30)
assert p.returncode == 0, p.stderr
p = subprocess.run([str(r / 'test')], capture_output=True, text=True, timeout=30)
assert p.returncode == 0, p.stderr
expected = [
    '5 1 has taken a dongle',
    '5 1 has taken a dongle',
    '5 1 is compiling',
    '10 1 is debugging',
    '20 1 is refactoring',
    '30 1 burned out',
]
assert p.stdout.splitlines() == expected, p.stdout
print('PASS: all five log messages and 3-line compile group formatted correctly')
print('Reports:', r)
