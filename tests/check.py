#!/usr/bin/env python3
"""Build a temporary executable and check outcomes; 30-second limit per run."""
import argparse
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TIMEOUT = 30


def execute(command, env=None):
    process = subprocess.Popen(command, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, text=True,
                               start_new_session=True, env=env)
    try:
        out, err = process.communicate(timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        os.killpg(process.pid, signal.SIGKILL)
        out, err = process.communicate()
        raise AssertionError('timeout after 30 seconds')
    return process.returncode, out, err


def build(directory, sanitizer):
    shutil.copytree(ROOT / 'src', directory / 'src')
    shutil.copytree(ROOT / 'include', directory / 'include')
    # Inspect completed counters only after all threads have been joined.
    source = directory / 'src/simulation/init.c'
    text = source.read_text()
    marker = 'void\tcleanup_all(t_data *data)\n{'
    assert marker in text, 'Update test instrumentation for cleanup_all'
    text = text.replace(marker, marker + '''
    int test_i;
    for (test_i = 0; test_i < data->number_of_coders; test_i++)
        fprintf(stderr, "TEST_COUNT %d %d\\n", test_i + 1,
            data->coders[test_i].compiles_done);
''')
    source.write_text(text)
    flags = ['-Wall', '-Wextra', '-Werror', '-pthread', '-g']
    if sanitizer:
        flags += ['-O1', '-fsanitize=' + sanitizer]
    command = ['cc', *flags, '-I' + str(directory / 'include'),
               *map(str, sorted((directory / 'src').rglob('*.c'))),
               '-o', str(directory / 'codexion')]
    code, out, err = execute(command)
    assert code == 0, out + err
    return directory / 'codexion'


def cases(sanitizer):
    for policy in ('fifo', 'edf'):
        for count in (2, 3, 5, 6, 20):
            yield f'{policy}-{count}', [count, 3000, 20, 10, 10, 3, 5, policy], False
        for label, args, death in (
                ('single', [1, 200, 20, 10, 10, 3, 5], True),
                ('burnout', [4, 100, 200, 10, 10, 3, 5], True),
                ('zero-target', [6, 0, 20, 10, 10, 0, 5], False),
                ('zero-duration', [6, 3000, 0, 0, 0, 10, 0], False),
                ('cooldown', [5, 3000, 5, 0, 0, 3, 30], False)):
            yield policy + '-' + label, args + [policy], death
    if not sanitizer:
        for count in (5, 6, 101, 201):
            for attempt in range(3):
                args = ([count, 650, 200, 100, 100, 5, 50, 'edf']
                        if count < 100 else [count, 100, 20, 0, 0, 5, 0, 'edf'])
                yield f'EDF-tight-{count}-{attempt + 1}', args, False


def check(executable, args, expect_death, env, log_path=None):
    code, out, err = execute([str(executable), *map(str, args)], env)
    if log_path is not None:
        log_path.write_text(out + '\n' + err)
    assert code == 0, f'exit {code}: {err}'
    assert not any(word in err for word in
                   ('ThreadSanitizer', 'AddressSanitizer', 'runtime error:')), err
    lines = out.splitlines()
    assert all(re.fullmatch(r'\d+ \d+ (has taken a dongle|is compiling|'
                           r'is debugging|is refactoring|burned out)', line)
               for line in lines), 'invalid output format'
    for i, line in enumerate(lines):
        if line.endswith('is compiling'):
            coder = line.split()[1]
            assert i >= 2 and all(re.fullmatch(
                r'\d+ ' + coder + r' has taken a dongle', previous)
                for previous in lines[i - 2:i]), 'interrupted compilation log group'
    deaths = [line for line in lines if line.endswith('burned out')]
    assert bool(deaths) == expect_death, f'unexpected outcome: {deaths}'
    if deaths:
        assert len(deaths) == 1 and lines[-1] == deaths[0], 'logs after burnout'
    elif args[5] == 0:
        assert not out and not err, 'zero target should finish before initialization'
    else:
        counts = [int(line.split()[2]) for line in err.splitlines()
                  if line.startswith('TEST_COUNT ')]
        assert len(counts) == args[0] and min(counts) >= args[5], counts
    return out, err


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitizer', choices=['thread', 'address'])
    options = parser.parse_args()
    directory = Path(tempfile.mkdtemp(prefix='codexion-check-'))
    executable = build(directory, options.sanitizer)
    env = os.environ.copy()
    env['TSAN_OPTIONS'] = 'detect_deadlocks=1:second_deadlock_stack=1'
    failed = 0
    total = 0
    for name, args, death in cases(options.sanitizer):
        total += 1
        try:
            out, err = check(executable, args, death, env,
                            directory / (name + '.log'))
            (directory / (name + '.log')).write_text(out + '\n' + err)
            print('PASS', name, flush=True)
        except AssertionError as error:
            failed += 1
            (directory / (name + '.failure.txt')).write_text(str(error))
            print('FAIL', name, str(error)[:200], flush=True)
    print(f'{total - failed}/{total} passed. Reports: {directory}', flush=True)
    return bool(failed)


if __name__ == '__main__':
    raise SystemExit(main())
