#!/usr/bin/env python3
"""L03 focused gate: the selected BK menu text needs the RT64 pop_matrix_group_projection repair.

Executes the guard block extracted verbatim from cmake/Baseline.cmake under `cmake -P`: it must accept
the selected repair list and refuse generic fixes OFF or a list without the repair. The other checks are
source facts about the delta, the emitter words and (optionally) the materialized decoder; none of them
executes RT64 or observes runtime behaviour. Guard placement is a source fact too: a bounded CMake lexer
(comments, quoted and bracket text are not structure) proves the guard runs directly in the selected BK pipeline
TRUE arm after its ON assignment, and a source-only regression proves skippable placements are refused.

    python -I tests/baseline_pop_projection_guard_test.py <repo> [--cmake PATH]
        [--decoder <build>/baseline/rt64_generic/rt64_gbi_extended.cpp]
"""
import argparse
import hashlib
import json
import re
import subprocess
import tempfile
from pathlib import Path

BEGIN = '# BEGIN tooie-pop-projection-guard'
END = '# END tooie-pop-projection-guard'
REPAIR = 'pop_matrix_group_projection'
RT64_PIN = '6f1c2d99a4ea571c139f449c326fd176ba8f3496'
SELECTED_READ = '(*dl)->p1(8, 1)'
UPSTREAM_READ = '(*dl)->p0(8, 1)'
BK_TEXT = 'patches/silo/bk_text.inc'
SELECTED_IF = ['TOOIE_BASELINE_CPU625', 'AND', '_baseline_flap_flip', 'AND', '_baseline_bk_receipt']
PLACEMENT = 'guard placement: '
BLOCKS = {'if': 'endif', 'foreach': 'endforeach', 'while': 'endwhile', 'function': 'endfunction',
          'macro': 'endmacro', 'block': 'endblock'}
COMMAND = re.compile(r'([A-Za-z_][A-Za-z0-9_]*)[ \t]*\(')
BRACKET = re.compile(r'\[(=*)\[')
QUOTED = re.compile(r'"(?:[^"\\]|\\.)*"', re.S)
UNQUOTED = re.compile(r'(?:[^\s()#"\\]|\\.)+', re.S)


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


def cmake_commands(text):
    """Bounded CMake lexer, not a parser: (offset, lower-case name, argument tokens) per command and
    (offset, text) per comment. Comments, quoted and bracket text never count as commands or parentheses."""
    commands, comments, i = [], [], 0

    def bracket_end(start, what):
        opened = BRACKET.match(text, start)
        close = text.find(']' + opened.group(1) + ']', opened.end())
        need(close >= 0, 'closed CMake bracket %s at offset %d' % (what, start))
        return close + len(opened.group(1)) + 2

    def comment_end(start):
        if BRACKET.match(text, start + 1):
            end = bracket_end(start + 1, 'comment')
        else:
            end = text.find('\n', start)
            end = len(text) if end < 0 else end
        comments.append((start, text[start:end]))
        return end

    while i < len(text):
        if text[i].isspace():
            i += 1
        elif text[i] == '#':
            i = comment_end(i)
        else:
            command = COMMAND.match(text, i)
            need(command, 'CMake command at offset %d' % i)
            start, i, depth, args = i, command.end(), 0, []
            while True:
                need(i < len(text), 'closed CMake command at offset %d' % start)
                c = text[i]
                if c.isspace():
                    i += 1
                elif c == '#':
                    i = comment_end(i)
                elif c == ')' and depth == 0:
                    break
                elif c in '()':
                    depth += 1 if c == '(' else -1
                    args.append(c)
                    i += 1
                else:
                    if BRACKET.match(text, i):
                        end = bracket_end(i, 'argument')
                    else:
                        token = (QUOTED if c == '"' else UNQUOTED).match(text, i)
                        need(token, 'CMake argument at offset %d' % i)
                        end = token.end()
                    args.append(text[i:end])
                    i = end
            commands.append((start, command.group(1).lower(), args))
            i += 1
    return commands, comments


def cmake_scopes(commands):
    """(offset, name, args, open blocks after the command); a block is its (opening offset, arm index)."""
    closers = {end: name for name, end in BLOCKS.items()}
    stack, walked = [], []
    for offset, name, args in commands:
        if name in BLOCKS:
            stack.append([name, offset, 0])
        elif name in closers:
            need(stack and stack[-1][0] == closers[name], name + '() closes its own block at offset %d' % offset)
            stack.pop()
        elif name in ('elseif', 'else'):
            need(stack and stack[-1][0] == 'if', name + '() inside if() at offset %d' % offset)
            stack[-1][2] += 1
        walked.append((offset, name, args, tuple((frame, arm) for _, frame, arm in stack)))
    need(not stack, 'balanced CMake blocks')
    return walked


def selected_placement(text):
    """Return the guard marker offsets after proving the guard runs directly in the selected BK pipeline TRUE arm,
    after that arm's ON assignment. Completed blocks may intervene; another arm or a skipping conditional may not."""
    commands, comments = cmake_commands(text)
    begins = [offset for offset, body in comments if body.strip() == BEGIN]
    ends = [offset for offset, body in comments if body.strip() == END]
    need(len(begins) == 1 and len(ends) == 1 and begins[0] < ends[0], 'one ordered guard block of CMake comments')
    begin, end = begins[0], ends[0]
    walked = cmake_scopes(commands)

    def scope_at(offset):
        return ([inside for o, _, _, inside in walked if o < offset] or [()])[-1]

    arms = [inside for _, name, args, inside in walked if name == 'if' and args == SELECTED_IF]
    need(len(arms) == 1, 'one selected BK pipeline if()')
    selected = arms[0]
    on = [o for o, name, args, inside in walked
          if name == 'set' and args == ['_baseline_bk_pipeline', 'ON'] and inside == selected]
    need(len(on) == 1 and on[0] < begin, PLACEMENT + 'the selected TRUE arm sets _baseline_bk_pipeline ON before the guard')
    need(scope_at(begin) == selected and scope_at(end) == selected,
         PLACEMENT + 'the guard runs directly in the selected TRUE arm (no other arm or skipping conditional)')
    return begin, end


def placement_regression(guard):
    """Source-only regression: placement admits a completed intervening validation block and refuses a guard
    that another arm, an earlier or later position or an extra conditional could skip."""
    selected = 'if(%s)\n' % ' '.join(SELECTED_IF)
    on = '    set(_baseline_bk_pipeline ON)\n'
    head = 'set(_baseline_bk_pipeline OFF)\n' + selected + on
    check = ('    # validation; comments and quoted text are not structure: endif( else() )\n'
             '    if(NOT "${record}" STREQUAL "endif()") # )\n'
             '        message(FATAL_ERROR "else() [[ #")\n'
             '    endif()\n'
             '    foreach(input IN LISTS inputs)\n'
             '    endforeach()\n')
    tail = 'else()\n    message(STATUS "previous composition")\nendif()\n'
    selected_placement(head + check + guard + tail)
    for label, source in (('after the selected branch', head + tail + guard),
                          ('in the else arm', head + 'else()\n' + guard + 'endif()\n'),
                          ('in an elseif arm', head + 'elseif(other)\n' + guard + tail),
                          ('beneath a skipping conditional', head + check + 'if(skip)\n' + guard + 'endif()\n' + tail),
                          ('before the selected ON', selected + guard + on + tail),
                          ('in another branch after its own ON', head + tail + 'if(other)\n' + on + guard + 'endif()\n')):
        try:
            selected_placement(source)
        except SystemExit as refused:
            need(str(refused).startswith('FAIL: ' + PLACEMENT), label + ' refused by placement, not lexing: ' + str(refused))
        else:
            need(False, 'placement refuses a guard ' + label)


def guard_and_repairs(text):
    begins = [m.start() for m in re.finditer(re.escape(BEGIN), text)]
    ends = [m.start() for m in re.finditer(re.escape(END), text)]
    need(len(begins) == 1 and len(ends) == 1 and begins[0] < ends[0], 'one ordered guard block')
    need(selected_placement(text) == (begins[0], ends[0]), 'guard markers are the CMake comments placed in the selected branch')
    lists = list(re.finditer(r'^\s*set\(_baseline_generic_repairs ([^)\n]*)\)\s*$', text, re.M))
    need(len(lists) == 1 and lists[0].start() < begins[0], 'one generic repair list, defined before the guard')
    need(len(re.findall(r'foreach\(_repair IN LISTS _baseline_generic_repairs\)', text)) == 1,
         'the repair materialization loop consumes that list')
    return text[begins[0]:ends[0]], lists[0].group(1).split()


def run_guard(cmake, block, fixes, repairs):
    lines = ['cmake_minimum_required(VERSION 3.20)',
             'set(TOOIE_BASELINE_RT64_GENERIC_FIXES %s)' % ('ON' if fixes else 'OFF')]
    if repairs is not None:
        lines.append('set(_baseline_generic_repairs %s)' % ' '.join(repairs))
    with tempfile.TemporaryDirectory() as tmp:
        script = Path(tmp) / 'guard.cmake'
        script.write_text('\n'.join(lines) + '\n' + block + '\n')
        result = subprocess.run([cmake, '-P', str(script)], capture_output=True, text=True)
    return result.returncode, result.stdout + result.stderr


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    parser.add_argument('--cmake', default='cmake')
    parser.add_argument('--decoder', type=Path)
    args = parser.parse_args()
    repo = args.repo.resolve()

    # 1. Executed gate: the actual guard text under cmake -P.
    block, repairs = guard_and_repairs((repo / 'cmake/Baseline.cmake').read_text())
    placement_regression(block + END + '\n')  # source-only: wrong placements of the actual guard are refused
    need(REPAIR in repairs, 'selected generic repair list contains ' + REPAIR)
    code, output = run_guard(args.cmake, block, True, repairs)
    need(code == 0, 'selected configuration accepted:\n' + output)
    for label, fixes, listed in (('generic fixes OFF, list undefined', False, None),
                                 ('generic fixes OFF, list present', False, repairs),
                                 ('generic fixes ON, repair removed', True, [r for r in repairs if r != REPAIR])):
        code, output = run_guard(args.cmake, block, fixes, listed)
        need(code != 0 and REPAIR in output, label + ' refused:\n' + output)

    # 2. Source facts (not RT64 execution): the delta reads word 1 bit 8 and menu text needs exactly that.
    delta = json.loads((repo / 'dependency-patches/rt64' / (REPAIR + '.delta.json')).read_text())
    need(delta['upstream']['commit'] == RT64_PIN and delta['upstream']['path'] == 'src/gbi/rt64_gbi_extended.cpp',
         'delta targets the pinned RT64 decoder')
    operations = delta['operations']
    need(len(operations) == 1 and operations[0]['replacement_lines'] == ['            const uint8_t proj = %s;\n' % SELECTED_READ],
         'delta replaces only the selector read, with word 1 bit 8')
    bk_text = (repo / BK_TEXT).read_text(encoding='utf-8')

    def function_body(name):
        found = re.search(r'^SI void %s\([^)]*\)\s*\{\n(.*?)^\}' % name, bk_text, re.M | re.S)
        need(found, '%s defines %s' % (BK_TEXT, name))
        return found.group(1)

    opened, closed = function_body('bkt_open'), function_body('bkt_close_open')
    need(re.findall(r'^#define BKT_PROJECTION_ID (0x[0-9A-F]+)u\b', bk_text, re.M) == ['0x30230000'] and
         re.findall(r'^#define BKT_PROJECTION_ADJUST (0x[0-9A-F]+)u\b', bk_text, re.M) == ['0x00200003'],
         'bk_text.inc projection group id 0x30230000 and adjust 0x00200003')
    need(all(re.search(r'^\s*%s;$' % re.escape(word), opened, re.M) for word in
             ('w[28] = 0x6400000Cu', 'w[29] = BKT_PROJECTION_ID', 'w[30] = BKT_PROJECTION_ADJUST')),
         'bk_text.inc bkt_open() pushes that projection group')
    need(re.search(r'^\s*w\[2\] = 0x6400000Du;\n\s*w\[3\] = 1u \| \(1u << 8\);$', closed, re.M) and
         closed.count('0x6400000D') == 1, 'bk_text.inc bkt_close_open() pops that one projection group')
    word0, word1 = 0x6400000D, 1 | (1 << 8)
    need(((word0 >> 8) & 1) == 0 and ((word1 >> 8) & 1) == 1 and (word1 & 0xFF) == 1,
         'the selector exists only in word 1 bit 8; the unrepaired word 0 read yields MODELVIEW')

    # 3. Optional: the materialized decoder in the selected build is that recipe's exact output.
    if args.decoder:
        data = args.decoder.read_bytes()
        need(hashlib.sha256(data).hexdigest() == delta['output']['sha256'], 'materialized decoder hash')
        text = data.decode('utf-8')
        start = text.index('void popMatrixGroupV1(')
        body = text[start:text.index('}', start)]
        need(SELECTED_READ in body and UPSTREAM_READ not in body, 'materialized popMatrixGroupV1 reads word 1 bit 8')

    print('baseline_pop_projection_guard: ok (4 executed guard cases; source placement regression; source facts only, no RT64 execution)'
          + (' + materialized decoder' if args.decoder else ''))


if __name__ == '__main__':
    main()
