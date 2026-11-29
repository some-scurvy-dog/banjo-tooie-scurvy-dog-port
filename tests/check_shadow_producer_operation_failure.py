#!/usr/bin/env python3
'''Strict process check of the shadow producer runner's designated negative expectation.

usage: check_shadow_producer_operation_failure.py EXECUTABLE

EXECUTABLE is BaselineShadowProducerOperationTest. This runs exactly EXECUTABLE --negative-expectation, with no
shell and stdin closed, and captures stdout and stderr separately. In that mode the unchanged runner reruns its
A5EC4 composite mode case with only the expected gEXPushOtherMode word0 changed from 64000019 to 64000018. Its
designated ModeWordMismatch branch prints the one refusal line below and exits 1.

The runner exits 1 for every failure in this mode, so a nonzero exit proves nothing on its own. This check exits 0
only when all of these hold:
  - the child exits with exactly 1;
  - its stderr is empty;
  - its stdout is exactly one line, the designated refusal (an LF or CRLF terminator is accepted):
      shadow producer negative expectation refused: expected mode word mismatch: actual 64000019 expected 64000018

Anything else fails with exit 1, even when the refusal text appears somewhere. That includes:
  - a wrong command line, a launch error or a timeout;
  - exit 0, exit 2 or any other code, a signal or a crash;
  - any stderr output;
  - a missing, duplicated, reordered, altered or extra stdout line.
The runner owns every assertion and expected state. This wrapper checks only the process outcome.
'''

import subprocess
import sys

PROGRAM = 'check_shadow_producer_operation_failure'
OPTION = '--negative-expectation'
TIMEOUT_SECONDS = 300
EXPECTED_EXIT_CODE = 1
# The runner's hex_word is uppercase %08X without 0x. Only the designated ModeWordMismatch branch prints this line.
EXPECTED_LINE = ('shadow producer negative expectation refused: expected mode word mismatch: '
                 'actual 64000019 expected 64000018')
TAIL_LINES = 12
TAIL_WIDTH = 240


def _decode(data):
    return data.decode('utf-8', 'replace') if data else ''


def _lines(text):
    '''Split stdout into lines. Only LF ends a line, and one CR directly before an LF is part of a CRLF terminator.
    A bare CR, an unterminated CR or a blank line stays visible as a difference.'''
    if not text:
        return []
    terminated = text.endswith('\n')
    pieces = text.split('\n')
    if terminated:
        pieces.pop()
    lines = []
    for index, piece in enumerate(pieces):
        ends_line = terminated or index < len(pieces) - 1
        lines.append(piece[:-1] if ends_line and piece.endswith('\r') else piece)
    return lines


def _clip(text):
    return text if len(text) <= TAIL_WIDTH else text[:TAIL_WIDTH] + '...'


def _tail(label, text):
    return [f'  {label}: {_clip(line)!r}' for line in text.splitlines()[-TAIL_LINES:]]


def _exit_reason(code):
    if code == 0:
        return 'the child exited 0, so the altered mode word was not refused'
    if code == 2:
        return 'the child exited 2 (its usage refusal: the negative option was not accepted)'
    if code < 0:
        return f'the child was terminated by signal {-code}'
    return (f'the child exited {code} (0x{code & 0xFFFFFFFF:08X}), not exactly {EXPECTED_EXIT_CODE} '
            '(crash or abnormal exit)')


def _stdout_reason(lines):
    if lines == [EXPECTED_LINE]:
        return None
    if not lines:
        return 'stdout is empty: the designated refusal line is missing'
    count = lines.count(EXPECTED_LINE)
    if count == 0:
        return f'stdout lacks the designated refusal line (line 1 is {_clip(lines[0])!r})'
    if count > 1:
        return f'stdout repeats the designated refusal line {count} times'
    return f'stdout has {len(lines)} lines; the designated refusal must be its only line'


def _fail(reasons, stdout_text='', stderr_text=''):
    print(f'{PROGRAM}: FAIL: ' + '; '.join(reasons), file=sys.stderr)
    for line in _tail('stdout', stdout_text) + _tail('stderr', stderr_text):
        print(line, file=sys.stderr)
    return 1


def main(argv):
    if len(argv) != 2 or not argv[1]:
        print(f'usage: {PROGRAM}.py EXECUTABLE', file=sys.stderr)
        return 1
    executable = argv[1]
    try:
        child = subprocess.run([executable, OPTION], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, timeout=TIMEOUT_SECONDS, check=False)
    except subprocess.TimeoutExpired as error:
        return _fail([f'{executable} {OPTION} did not finish within {TIMEOUT_SECONDS} s'],
                     _decode(error.stdout), _decode(error.stderr))
    except (OSError, ValueError) as error:
        return _fail([f'cannot run {executable} {OPTION}: {error}'])

    stdout_text = _decode(child.stdout)
    stderr_text = _decode(child.stderr)
    reasons = []
    if child.returncode != EXPECTED_EXIT_CODE:
        reasons.append(_exit_reason(child.returncode))
    if child.stderr:
        reasons.append(f'stderr is not empty ({len(child.stderr)} bytes)')
    stdout_reason = _stdout_reason(_lines(stdout_text))
    if stdout_reason is not None:
        reasons.append(stdout_reason)
    if reasons:
        return _fail(reasons, stdout_text, stderr_text)

    print(f'{PROGRAM}: PASS: exit {EXPECTED_EXIT_CODE}, empty stderr and the sole designated mode-word refusal')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
