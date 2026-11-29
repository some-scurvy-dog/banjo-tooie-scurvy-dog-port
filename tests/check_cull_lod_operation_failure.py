#!/usr/bin/env python3
'''Strict process check of the designated cull/LOD negative expectation.

usage: check_cull_lod_operation_failure.py EXECUTABLE

Runs EXECUTABLE --negative-expectation (BaselineCullLodOperationTest). Stdin is closed, and stdout and stderr are
captured together as text.

Exit 0 only when both of these hold:
  - the child exits with exactly 1;
  - its captured output carries 'cull negative expectation refused:' and, later,
    'expected child count mismatch:'.
The runner emits both only on its designated ChildCountMismatch(actual 1, expected 2) branch.

Anything else fails with exit 1:
  - exit 0, exit 2 or any other code;
  - a signal or other abnormal termination;
  - a timeout or a launch failure;
  - missing or out-of-order diagnostics, such as another assertion, another refusal or an unknown exception.
The runner owns every assertion and expected state. This wrapper checks only the process outcome.
'''

import subprocess
import sys

NAME = 'check_cull_lod_operation_failure'
TIMEOUT_SECONDS = 300
OPTION = '--negative-expectation'
EXPECTED_RETURNCODE = 1
# The designated refusal marker, then the mismatch text it carries, in this order.
DIAGNOSTICS = ('cull negative expectation refused:', 'expected child count mismatch:')


def _tail(text, count=12):
    return [f'  output: {line}' for line in text.splitlines()[-count:]]


def _missing_diagnostics(text):
    missing, position = [], 0
    for diagnostic in DIAGNOSTICS:
        found = text.find(diagnostic, position)
        if found < 0:
            missing.append(diagnostic)
        else:
            position = found + len(diagnostic)
    return missing


def main(argv):
    if len(argv) != 2:
        print('usage: check_cull_lod_operation_failure.py EXECUTABLE', file=sys.stderr)
        return 1
    executable = argv[1]
    try:
        child = subprocess.run([executable, OPTION], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, encoding='utf-8', errors='replace',
                               timeout=TIMEOUT_SECONDS, check=False)
    except subprocess.TimeoutExpired:
        print(f'{NAME}: FAIL: {OPTION} did not finish within {TIMEOUT_SECONDS} s', file=sys.stderr)
        return 1
    except OSError as error:
        print(f'{NAME}: FAIL: cannot run {executable}: {error}', file=sys.stderr)
        return 1
    output = child.stdout or ''
    reasons = []
    if child.returncode != EXPECTED_RETURNCODE:
        reasons.append(f'exit {child.returncode}, not exactly {EXPECTED_RETURNCODE}')
    reasons += [f'output lacks {diagnostic!r} (in order)' for diagnostic in _missing_diagnostics(output)]
    if reasons:
        print(f'{NAME}: FAIL: ' + '; '.join(reasons), file=sys.stderr)
        for line in _tail(output):
            print(line, file=sys.stderr)
        return 1
    print(f'{NAME}: PASS: exit {EXPECTED_RETURNCODE} with the designated child-count refusal')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
