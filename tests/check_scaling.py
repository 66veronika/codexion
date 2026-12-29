#!/usr/bin/env python3
"""Report timing-sensitive cases on this machine; 30-second limit per run."""
import argparse
import json
from pathlib import Path
import shutil
import tempfile
from check import build, execute


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runs', type=int, default=3)
    parser.add_argument('--compare-startup', action='store_true')
    args = parser.parse_args()
    root = Path(tempfile.mkdtemp(prefix='codexion-scaling-'))
    current = root / 'current'
    current.mkdir()
    exe = build(current, None)
    cases = [(f'edf-{n}', exe, [n, 2000, 200, 200, 200, 3, 0, 'edf'])
             for n in (500, 1000)]
    cases += [(f'tight-4-{policy}', exe, [4, 410, 200, 100, 100, 5, 0, policy])
              for policy in ('fifo', 'edf')]
    if args.compare_startup:
        altered = root / 'no-startup-spacing'
        shutil.copytree(current, altered)
        source = altered / 'src/scheduler/scheduler_start.c'
        text = source.read_text()
        begin = text.index('long\tinitial_request_wait')
        end = text.index('\nint\tinitial_request_ready', begin)
        source.write_text(text[:begin] + '''long initial_request_wait(t_data *data,
                t_request *request)
{
    (void)data;
    (void)request;
    return (0);
}
''' + text[end:])
        altered_exe = altered / 'codexion'
        code, out, err = execute(['cc', '-Wall', '-Wextra', '-Werror', '-pthread',
                                 '-I' + str(altered / 'include'),
                                 *map(str, (altered / 'src').rglob('*.c')),
                                 '-o', str(altered_exe)])
        assert code == 0, out + err
        for label, binary in [('spaced-5', exe), ('unspaced-5', altered_exe)]:
            cases.append((label, binary, [5, 650, 200, 100, 100, 5, 50, 'edf']))
    results = []
    for name, binary, values in cases:
        for trial in range(1, args.runs + 1):
            code, out, err = execute([str(binary), *map(str, values)])
            (root / f'{name}-{trial}.log').write_text(out + '\n' + err)
            counts = [int(x.split()[2]) for x in err.splitlines()
                      if x.startswith('TEST_COUNT ')]
            outcome = 'error'
            if code == 0 and 'burned out' in out:
                outcome = 'burnout'
            elif code == 0 and len(counts) == values[0] and min(counts) >= values[5]:
                outcome = 'completed'
            row = dict(case=name, trial=trial, outcome=outcome, exit_code=code)
            results.append(row)
            print(row, flush=True)
    (root / 'results.json').write_text(json.dumps(results, indent=2))
    print('Reports:', root, flush=True)
    print('Timing outcomes are observations, not universal liveness guarantees.')


if __name__ == '__main__':
    main()
