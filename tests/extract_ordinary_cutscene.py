#!/usr/bin/env python3
"""Extract the actual emitted ordinary glcut owner and its real instrumented setter for the operation fixture.

ordinary: SOURCE_DIR is the receipt-bound generated directory. The owner is the strict patch image's
heap_patch.c func_80800018_glcutDll; the setter is the instrumented funcs_*.c set_widescreen.
lifted: SOURCE_DIR is the build directory holding lift_persistent_continuations.py output. The owner is
persistent_heap_patch.c's lifted twin and the setter the lifted persistent_funcs_*.c body, both cross-checked
against persistent_continuation_coverage.json exactly as the HUD lifted fixture does.

Both bodies are copied exactly, in extract_heap_realloc.py's definition/brace pattern. The only rewrite is a
test seam: each whole-statement native transport call inside the owner, NAME(rdram, ctx);, becomes
cutscene_fixture_NAME(rdram, ctx); so the fixture can record the native call order around the real transport. No
other byte of either body changes. Contract facts (import slots, data addresses and header flag values) come from
tools/render_wrapper_contract.py, which itself refuses to load while any measured cutscene row is unsupplied.

Exactly two lifecycle poll sites are admitted: the owner's entry poll at the logical original entry 0x80800018
(instrument_continuous.py apply_ordinary_cutscene_entry_poll), first, before every other owner statement, and the
real instrumented setter's own entry poll.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from render_wrapper_contract import (  # noqa: E402  (the contract is the single source of these rows)
    CUTSCENE_FLAG_VALUES, CUTSCENE_IMPORT, CUTSCENE_MEASURED_REFERENCES, CUTSCENE_NATIVE_CALLS, CUTSCENE_PROVIDER)
from instrument_continuous import CUTSCENE_ENTRY_POLL_PC  # noqa: E402  (the entry stop boundary pass owns the PC)

SETTER = 'set_widescreen'
RETIRED = re.compile(r'\btooie_cutscene_state_command\b')
POLL_LINE = re.compile(r'^    tooie_continuous_poll\(rdram, ctx, 0x([0-9A-F]{8})u\);$', re.M)
NATIVE_TOKEN = re.compile(r'\b(tooie_\w+)\s*\(')
# Continuation hooks the lifter itself writes into every lifted body; they are not native contracts.
LIFT_HOOKS = re.compile(r'^tooie_persist(?:ent)?_\w+$')


def definition_pattern(function):
    return re.compile(r'(?m)^RECOMP_FUNC void ' + re.escape(function) +
                      r'\(uint8_t\* rdram, recomp_context\* ctx\) \{')


def extract(source, function):
    """The one complete definition of function, exactly as emitted (extract_heap_realloc.py's brace scan)."""
    matches = list(definition_pattern(function).finditer(source))
    if len(matches) != 1:
        raise RuntimeError(f'expected one {function} definition, found {len(matches)}')
    start = matches[0].start()
    cursor = matches[0].end() - 1
    depth = 0
    while cursor < len(source):
        if source[cursor] == '{':
            depth += 1
        elif source[cursor] == '}':
            depth -= 1
            if depth == 0:
                return source[start:cursor + 1] + '\n'
        cursor += 1
    raise RuntimeError(f'unterminated {function} definition')


def read(path):
    return path.read_bytes().decode('utf-8').replace('\r\n', '\n').replace('\r', '\n')


def semantic(body):
    return re.sub(r'//[^\n]*', '', body)


def natives(body):
    return {name for name in NATIVE_TOKEN.findall(semantic(body)) if not LIFT_HOOKS.match(name)}


def lifted_record(metadata, name, unit, body):
    """The lifter's one record of name, bound to its translation unit and to the extracted lifted body."""
    rows = [row for row in metadata['function_records'] if row['name'] == name]
    if len(rows) != 1 or rows[0]['translation_unit'] != unit:
        raise RuntimeError(f'{name}: lifted owner metadata drift')
    row = rows[0]
    entry = re.findall(r'tooie_persist_enter\((\d+)u, persistent_locals, (\d+)u\)', body)
    pcs = [point['pc'] for point in row['points']]
    guards = re.findall(r'tooie_persist_native_guard\("(\w+)"\)', body)
    if (entry != [(str(row['id']), str(len(row['locals'])))] or
            sorted(pcs) != sorted(map(int, re.findall(r'^persistent_resume_(\d+):', body, re.M))) or
            sorted(guards) != sorted(['INVALID_CONTINUATION_PC', *row['native_contracts_required']])):
        raise RuntimeError(f'{name}: lifted entry/schema/PC/native guard drift')
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', choices=('ordinary', 'lifted'), required=True)
    parser.add_argument('--source-dir', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    directory = args.source_dir
    prefix = 'persistent_' if args.mode == 'lifted' else ''
    owner_path = directory / f'{prefix}heap_patch.c'
    funcs = sorted(directory.glob(f'{prefix}funcs_*.c'))
    if not owner_path.is_file() or not funcs:
        raise RuntimeError(f'{directory}: {prefix}heap_patch.c or {prefix}funcs_*.c missing')
    owner_source = read(owner_path)
    texts = {path: read(path) for path in funcs}

    # Sole ownership, retirement and setter identity across the whole emitted corpus.
    for path, text in [(owner_path, owner_source), *texts.items()]:
        if RETIRED.search(text):
            raise RuntimeError(f'{path.name}: retired native cutscene command hook remains')
    if any(definition_pattern(CUTSCENE_PROVIDER).search(text) for text in texts.values()):
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: original body survives beside the ordinary owner')
    if definition_pattern(SETTER).search(owner_source):
        raise RuntimeError(f'{SETTER}: the patch image must not define the original setter')
    setter_files = [path for path, text in texts.items() if definition_pattern(SETTER).search(text)]
    if len(setter_files) != 1:
        raise RuntimeError(f'{SETTER}: expected one emitted definition, found {len(setter_files)}')
    owner = extract(owner_source, CUTSCENE_PROVIDER)
    setter = extract(texts[setter_files[0]], SETTER)

    # Owner: exactly the six transports and the raw wide getter, each only as a whole-statement call, plus its one
    # entry poll at the logical original entry.
    expected_natives = set(CUTSCENE_NATIVE_CALLS)
    owner_natives = expected_natives | {'tooie_continuous_poll'}
    if natives(owner) != owner_natives:
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: native call closure {sorted(natives(owner))} differs from '
                           f'{sorted(owner_natives)}')
    owner_polls = POLL_LINE.findall(owner)
    if owner_polls != [f'{CUTSCENE_ENTRY_POLL_PC:08X}'] or semantic(owner).count('tooie_continuous_poll(') != 1:
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: expected exactly one entry poll at 0x{CUTSCENE_ENTRY_POLL_PC:08X}')
    owner_lines = owner.splitlines()
    entry_poll = next(i for i, line in enumerate(owner_lines) if POLL_LINE.match(line))
    first_effect = next((i for i, line in enumerate(owner_lines) if line.startswith('    // 0x') or
                         any(re.search(r'\b' + re.escape(name) + r'\s*\(', line) for name in expected_natives)),
                        len(owner_lines))
    if args.mode == 'ordinary' and entry_poll != 1:
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: the entry poll is not the first statement')
    if entry_poll > first_effect:
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: an original instruction or transport precedes the entry poll')
    call_line = re.compile(r'^(?P<indent>\s*)(?P<name>' + '|'.join(map(re.escape, sorted(expected_natives))) +
                           r')\(rdram, ctx\);$', re.M)
    calls = [match['name'] for match in call_line.finditer(owner)]
    tokens = [name for name in NATIVE_TOKEN.findall(semantic(owner)) if name in expected_natives]
    if sorted(calls) != sorted(tokens) or set(calls) != expected_natives:
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: a native transport is not a whole-statement o32 call')

    # Setter: the real instrumented entry poll is its only native call; ordinary mode places it first.
    polls = POLL_LINE.findall(setter)
    if natives(setter) != {'tooie_continuous_poll'} or len(polls) != 1 or semantic(setter).count(
            'tooie_continuous_poll(') != 1:
        raise RuntimeError(f'{SETTER}: expected exactly one entry poll and no other native helper')
    setter_lines = setter.splitlines()
    poll_index = next(i for i, line in enumerate(setter_lines) if POLL_LINE.match(line))
    first_instruction = next((i for i, line in enumerate(setter_lines) if line.startswith('    // 0x')),
                             len(setter_lines))
    if args.mode == 'ordinary' and poll_index != 1:
        raise RuntimeError(f'{SETTER}: the continuous poll is not the first statement')
    if poll_index > first_instruction:
        raise RuntimeError(f'{SETTER}: an original instruction precedes the entry poll')
    if int(polls[0], 16) == CUTSCENE_ENTRY_POLL_PC:
        raise RuntimeError('the owner entry and setter poll sites are not distinct')

    lifted = ''
    if args.mode == 'lifted':
        metadata = json.loads((directory / 'persistent_continuation_coverage.json').read_text())
        generator = hashlib.sha256((ROOT / 'tools/lift_persistent_continuations.py').read_bytes()).hexdigest()
        outputs = {row['name']: row['sha256'] for row in metadata['outputs']}
        if (metadata['schema'] != 1 or metadata['generator_sha256'] != generator or
                outputs.get(owner_path.name) != hashlib.sha256(owner_source.encode()).hexdigest() or
                outputs.get(setter_files[0].name) != hashlib.sha256(texts[setter_files[0]].encode()).hexdigest()):
            raise RuntimeError('cutscene lifted output/lifter identity drift')
        owner_row = lifted_record(metadata, CUTSCENE_PROVIDER, 'heap_patch.c', owner)
        setter_row = lifted_record(metadata, SETTER, setter_files[0].name[len(prefix):], setter)
        if (owner_row['native_contracts_required'] != sorted(owner_natives) or
                setter_row['native_contracts_required'] != ['tooie_continuous_poll'] or not owner_row['points']):
            raise RuntimeError('cutscene lifted native contract drift')
        lifted = (f'constexpr uint32_t CUTSCENE_LIFTED_OWNER_ID={owner_row["id"]}u;\n'
                  f'constexpr uint32_t CUTSCENE_LIFTED_OWNER_POINTS={len(owner_row["points"])}u;\n'
                  f'constexpr uint32_t CUTSCENE_LIFTED_SETTER_ID={setter_row["id"]}u;\n')

    rewritten = call_line.sub(lambda match: f'{match["indent"]}cutscene_fixture_{match["name"]}(rdram, ctx);', owner)
    if call_line.search(rewritten) or rewritten.count('cutscene_fixture_') != len(calls):
        raise RuntimeError(f'{CUTSCENE_PROVIDER}: fixture call seam rewrite drift')

    info = CUTSCENE_MEASURED_REFERENCES['D_801275E8'][0]
    map_byte = CUTSCENE_MEASURED_REFERENCES['D_8012762C'][0]
    header = ('// Generated by tests/extract_ordinary_cutscene.py; the actual emitted owner and setter.\n'
              '#ifndef CUTSCENE_FIXTURE_CONSTANTS\n#define CUTSCENE_FIXTURE_CONSTANTS\n'
              f'constexpr uint32_t CUTSCENE_ENTRY_POLL_PC=0x{CUTSCENE_ENTRY_POLL_PC:08X}u;\n'
              f'constexpr uint32_t CUTSCENE_SETTER_POLL_PC=0x{polls[0]}u;\n'
              f'constexpr uint32_t CUTSCENE_DATA_INFO=0x{info:08X}u;\n'
              f'constexpr uint32_t CUTSCENE_DATA_MAP_BYTE=0x{map_byte:08X}u;\n'
              f'constexpr uint32_t CUTSCENE_FLAG3_A52_UNK={CUTSCENE_FLAG_VALUES["FLAG3_A52_UNK"]}u;\n'
              'constexpr uint32_t CUTSCENE_FLAG2_641_CUTSCENE_STORAGE_ACTIVE='
              f'{CUTSCENE_FLAG_VALUES["FLAG2_641_CUTSCENE_STORAGE_ACTIVE"]}u;\n'
              f'constexpr uint32_t CUTSCENE_NATIVE_CALL_SITES={len(calls)}u;\n'
              f'constexpr uint32_t CUTSCENE_TRANSPORT_SLOTS={len(CUTSCENE_IMPORT)}u;\n' + lifted + '#endif\n')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    # The test reads the constants before its doubles and transports are defined, and the emitted bodies after;
    # CUTSCENE_FIXTURE_CONSTANTS_ONLY selects the first part.
    args.output.write_text(header + '#ifndef CUTSCENE_FIXTURE_CONSTANTS_ONLY\n' + setter + '\n' + rewritten +
                           '#endif\n', encoding='utf-8', newline='\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
