#!/usr/bin/env python3
'''Strict process check of the player runner's negative distance-ABI mode.

    check_player_model_operation_failure.py EXE

EXE is BaselinePlayerModelOperationNegativeDistanceAbiTest. That is the unchanged player runner built with
PLAYER_FIXTURE_NEGATIVE_DISTANCE_ABI=1. In that mode EEAD4 answers in f2 instead of f0 in the readiness-false
selection case, so that family's literal pending-resource assertion must fail.

The runner exits 1 for ANY failed case family, so a nonzero exit proves nothing on its own. This check exits 0 only
when all of these hold:
  - the child exits exactly 1;
  - its stderr is empty;
  - its stdout is exactly the fixture-scope banner, then the negative-mode banner, then the eleven case results in
    runner order: ten PASS lines and the single expected readiness-false selection FAIL line.

Anything else fails with exit 1. That includes a launch error, a timeout, exit 0, any other exit code or crash,
stderr output, a missing, duplicated, reordered, extra or unknown line, another failed family or a different
failure message. The runner owns every assertion and expected state. This wrapper checks only the process outcome.
'''

import subprocess
import sys

PROGRAM = 'check_player_model_operation_failure'
TIMEOUT_SECONDS = 300
EXPECTED_EXIT_CODE = 1

SCOPE_BANNER = (
    'Player model operation fixture: actual six source42 owners, four BK policy roots, actual DE448 '
    'begin/end helpers and their measured closure; original services are recording doubles; DE448 and '
    'the backpack are recording component forwarders (no DE448/model/graph/backpack body ran); '
    'synthetic RAM; no original-callee, player, visual or renderer claim.'
)
NEGATIVE_BANNER = 'NEGATIVE MODE: EEAD4 answers in f2 in the readiness-false selection case.'

# The runner's eleven case families, in its order.
CASE_NAMES = (
    '93F30 form lookup',
    '93FD4 initial selector',
    '941C8 install',
    '942D0 heap decision',
    '94070 distance update',
    '94070 BK fixed distance',
    '94070 readiness-false selection',
    '92444 draw gates',
    '92444 action and vectors',
    '92444 first and repeated draw',
    '92444 body and backpack ownership',
)

# The seventh family is the only one the deliberate mutation may fail, and only with this exact line.
MUTATED_CASE = '94070 readiness-false selection'
EXPECTED_FAILURE_LINE = (
    'FAIL 94070 readiness-false selection: readiness-false selection: pending resource is not the tier 0 form 0x62A'
)


def _expected_lines():
    lines = [SCOPE_BANNER, NEGATIVE_BANNER]
    for name in CASE_NAMES:
        if name == MUTATED_CASE:
            lines.append(EXPECTED_FAILURE_LINE)
        else:
            lines.append(f'PASS {name}')
    return lines


def _first_difference(actual_lines, expected_lines):
    for index, expected in enumerate(expected_lines):
        if index >= len(actual_lines):
            return f'stdout ends after {len(actual_lines)} lines; line {index + 1} should be {expected!r}'
        if actual_lines[index] != expected:
            return f'stdout line {index + 1} is {actual_lines[index]!r}, expected {expected!r}'
    if len(actual_lines) > len(expected_lines):
        extra = actual_lines[len(expected_lines)]
        return f'stdout has unexpected line {len(expected_lines) + 1} {extra!r} after the eleven case results'
    return None


def _tail(label, text, count=16):
    lines = text.splitlines()[-count:]
    return ''.join(f'  {label}: {line}\n' for line in lines)


def _fail(reasons, stdout_text, stderr_text):
    message = f'{PROGRAM}: FAIL: negative distance ABI: ' + '; '.join(reasons) + '\n'
    message += _tail('stdout', stdout_text)
    message += _tail('stderr', stderr_text)
    print(message, end='', file=sys.stderr)
    return 1


def main(argv):
    if len(argv) != 2:
        print(f'usage: {PROGRAM}.py EXE', file=sys.stderr)
        return 1
    executable = argv[1]

    try:
        child = subprocess.run([executable], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, timeout=TIMEOUT_SECONDS, check=False)
    except subprocess.TimeoutExpired:
        print(f'{PROGRAM}: FAIL: negative distance ABI: {executable} did not finish within {TIMEOUT_SECONDS} s',
              file=sys.stderr)
        return 1
    except OSError as error:
        print(f'{PROGRAM}: FAIL: negative distance ABI: cannot run {executable}: {error}', file=sys.stderr)
        return 1

    stdout_text = child.stdout.decode('utf-8', 'replace')
    stderr_text = child.stderr.decode('utf-8', 'replace')
    actual_lines = stdout_text.splitlines()
    expected_lines = _expected_lines()

    reasons = []
    if child.returncode == 0:
        reasons.append('the child exited 0, so no case family failed')
    elif child.returncode != EXPECTED_EXIT_CODE:
        reasons.append(f'the child exited {child.returncode}, not {EXPECTED_EXIT_CODE} (crash or abnormal exit)')

    if child.stderr:
        reasons.append(f'stderr is not empty ({len(child.stderr)} bytes)')

    if EXPECTED_FAILURE_LINE not in actual_lines:
        reasons.append('the deliberate EEAD4 f2 mutation was not detected: stdout lacks the expected '
                       'readiness-false selection FAIL line')

    difference = _first_difference(actual_lines, expected_lines)
    if difference is not None:
        reasons.append(difference)

    if reasons:
        return _fail(reasons, stdout_text, stderr_text)

    print(f'{PROGRAM}: PASS: negative distance ABI: exit {child.returncode}; the deliberate EEAD4 f2 mutation was '
          f'detected as the sole failure ({EXPECTED_FAILURE_LINE!r}) and the other ten families passed')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
