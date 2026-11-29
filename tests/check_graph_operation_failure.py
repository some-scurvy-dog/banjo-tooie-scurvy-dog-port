#!/usr/bin/env python3
'''Strict process check of the two existing negative graph runner modes.

    semantic-route EXE     runs EXE --negative-route (BaselineGraphOperationTest)
    runtime-unloaded EXE   runs EXE --unloaded (BaselineGraphRuntimeMappingTest)

Exit 0 only when both of these hold:
  - the child exits nonzero;
  - its captured output carries the expected diagnostic.

Anything else fails with exit 1: a zero exit, a timeout, a missing diagnostic, or a different failure such as
another ABI/state assertion, an unknown exception or a crash. The runners own every assertion, registry and
expected state. This wrapper checks only the process outcome.
'''

import subprocess
import sys

TIMEOUT_SECONDS = 300
# mode: (existing runner argument, captured stream, diagnostics that must appear in that stream, in order)
MODES = {
    'semantic-route': ('--negative-route', 'stdout',
                       ('negative-route: route assertion fired as required:', 'events DC740')),
    'runtime-unloaded': ('--unloaded', 'stderr', ('Failed to find function at 0x800DE2A4',)),
}


def _tail(label, text, count=12):
    lines = text.splitlines()[-count:]
    return ''.join(f'  {label}: {line}\n' for line in lines)


def main(argv):
    if len(argv) != 3 or argv[1] not in MODES:
        print('usage: check_graph_operation_failure.py {semantic-route|runtime-unloaded} EXE', file=sys.stderr)
        return 1
    mode, executable = argv[1], argv[2]
    option, stream, diagnostics = MODES[mode]
    try:
        child = subprocess.run([executable, option], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, timeout=TIMEOUT_SECONDS, check=False)
    except subprocess.TimeoutExpired:
        print(f'check_graph_operation_failure: FAIL: {mode}: {option} did not finish within {TIMEOUT_SECONDS} s',
              file=sys.stderr)
        return 1
    except OSError as error:
        print(f'check_graph_operation_failure: FAIL: {mode}: cannot run {executable}: {error}', file=sys.stderr)
        return 1
    stdout = child.stdout.decode('utf-8', 'replace')
    stderr = child.stderr.decode('utf-8', 'replace')
    text = stdout if stream == 'stdout' else stderr
    missing, position = [], 0
    for diagnostic in diagnostics:
        found = text.find(diagnostic, position)
        if found < 0:
            missing.append(diagnostic)
        else:
            position = found + len(diagnostic)
    if child.returncode == 0 or missing:
        reasons = ['the child exited 0'] if child.returncode == 0 else []
        reasons += [f'{stream} lacks {diagnostic!r}' for diagnostic in missing]
        print(f'check_graph_operation_failure: FAIL: {mode}: exit {child.returncode}; ' + '; '.join(reasons) + '\n'
              + _tail('stdout', stdout) + _tail('stderr', stderr), end='', file=sys.stderr)
        return 1
    print(f'check_graph_operation_failure: PASS: {mode}: exit {child.returncode} with the expected {stream} diagnostic')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
