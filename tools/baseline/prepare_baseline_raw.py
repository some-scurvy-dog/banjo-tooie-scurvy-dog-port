"""Generate the selected baseline raw corpus from the maintained raw condition.

Maintained successor of the S0-G generator: one N64Recomp run over the canonical
selected symbols/overlay ids and the validated decompressed ROM, with the reviewed
baseline patch set (ignored providers, hooks, instruction edits). Run under the
existing WSL codegen environment after tools/prepare_codegen.py.

prepare(root, output_base=None) is the reusable stage. raw-receipt.json remains its sole
success record. raw-generation-dirty.json claims this stage's generated namespace before
any dirty write, so a failed or interrupted run is redone, never reused. main keeps its
fresh-output refusal.
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
from pathlib import Path

import toml
import prepare_codegen_fp as codegen_fp

CONDITION = 'tools/baseline/baseline_raw_condition.toml'
CONFIG = 'build/windows-dev/baseline/raw-condition.toml'
RAW = 'build/windows-dev/baseline/raw'
GENERATOR = 'deps/N64Recomp-codegen/build/N64Recomp'
PATHS = {'symbols_file_path': 'config/selected.syms.toml',
         'rom_file_path': 'deps/banjo-tooie/decompressed.us.z64',
         'relocatable_sections_path': 'config/overlay-ids.txt'}
# The original generator is accepted as the pinned checkout's own clean source build (prepare_codegen_fp.verify_generator);
# its host-built bytes are recorded input provenance. The retired legacy owner recorded this host build's digest.
LEGACY_GENERATOR_SHA256 = '34958d6ae8c047adb772090c75fdcc051036646a1db58595694f814c3a4a09b6'
PINS = {'config/selected.syms.toml': '37998003f59c74676667c898ef960641f195bfdefb4b47181665e75a8aada395',
        'deps/banjo-tooie/decompressed.us.z64': '8c9d316b2edca686ec8393ddf95d480a7dfd9879ef434dbcfc4ea3000f2ffe89'}
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
# Reusable stage custody: fixed names under one checked base, outside raw. raw-receipt.json is the sole
# success; the dirty journal only claims in-progress ownership and never admits a hit.
BASE = Path(CONFIG).parent
FILES = {'raw': Path(RAW).name, 'config': Path(CONFIG).name, 'log': 'raw-codegen.log',
         'receipt': 'raw-receipt.json', 'receipt_temp': 'raw-receipt.json.tmp',
         'journal': 'raw-generation-dirty.json', 'journal_temp': 'raw-generation-dirty.json.tmp'}
RECEIPT_SCHEMA = 'tooie-baseline-raw-receipt/2'
JOURNAL_SCHEMA = 'tooie-baseline-raw-dirty/1'
# Pinned N64Recomp ffb39cda with an entrypoint, grouped units and no single-file/binary output writes exactly
# funcs.h, recomp_overlays.inl, lookup.cpp and contiguous funcs_0.c..funcs_N.c (the last may hold only its header).
PROFILE = 'n64recomp-grouped-entrypoint'
FIXED = ('funcs.h', 'recomp_overlays.inl', 'lookup.cpp')
UNIT = re.compile(r'funcs_(?:0|[1-9][0-9]*)\.c')
DIGEST = re.compile(r'[0-9a-f]{64}')
OWNER_KEYS = ('schema', 'root', 'base', 'raw', 'config', 'profile', 'condition', 'command')
# The old owner's exact five-field receipt may establish its previous roster only; it is never a hit.
LEGACY_FIELDS = {'condition', 'config_sha256', 'command', 'inputs', 'outputs'}
LEGACY_OWNER = 'tools/baseline/prepare_baseline_raw.py'
LEGACY_OWNER_SHA256 = '727cfb82d8fedabfc69315dfcb50c464430c8b4feb123f88680a65a2da1581c0'


def condition(root):
    """The maintained path-free condition bound to this checkout's inputs and raw output."""
    config = toml.loads((root / CONDITION).read_text())
    if set(config) != {'input', 'patches'}:
        raise ValueError('raw condition holds only generator settings and patches')
    if set(config['input']) != {'entrypoint', 'functions_per_output_file', 'recomp_include'}:
        raise ValueError('raw condition paths are bound per checkout')
    config['input'].update({key: str(root / name) for key, name in PATHS.items()})
    config['input']['output_func_path'] = str(root / RAW)
    return config


def anchored(anchor, relative):
    """anchor/relative at anchor's resolved location; refuses a descendant that escapes or aliases elsewhere."""
    path = anchor
    resolved = anchor.resolve()
    for part in relative.parts:
        path = path / part
        resolved = resolved / part
        if part == '..' or path.is_symlink() or path.resolve() != resolved:
            raise ValueError(f'raw output path escapes or aliases its anchor: {path}')
    return resolved


def output_layout(root, output_base):
    """Declared fixed paths and resolved identities of the default base or an approved root/.codegen child.

    The default is named by its published root/BASE spelling or by its exact location under the resolved root/build
    anchor. Either way it keeps the root/BASE spelling for the condition and command. Only root/build may be an
    established mapping, and no descendant may alias elsewhere. An explicit base lies under the direct, unmapped
    root/.codegen and is its real resolved location."""
    explicit = None if output_base is None else Path(output_base)
    default_identity = (root / 'build').resolve() / BASE.relative_to('build')
    if explicit is None or explicit in (root / BASE, default_identity):
        declared = root / BASE
        resolved = anchored(root / 'build', BASE.relative_to('build'))
    else:
        codegen = root / '.codegen'
        if not explicit.is_absolute() or codegen not in explicit.parents:
            raise ValueError('explicit raw output base must be a strict descendant of root/.codegen')
        if codegen.is_symlink() or codegen.resolve() != codegen:
            raise ValueError('root/.codegen must be the root\'s own directory, not a mapping elsewhere')
        resolved = anchored(codegen, explicit.relative_to(codegen))
        declared = resolved
    layout = {'base': declared}
    for key, name in FILES.items():
        path = declared / name
        if path.is_symlink() or path.resolve() != resolved / name:
            raise ValueError(f'raw output path aliases another location: {path}')
        expected_type = path.is_dir() if key == 'raw' else path.is_file()
        if path.exists() and not expected_type:
            raise ValueError(f'raw output path has the wrong type: {path}')
        layout[key] = path
    identity = dict(root=str(root), base=str(resolved), raw=str(resolved / FILES['raw']),
                    config=str(resolved / FILES['config']), profile=PROFILE)
    return layout, identity


def bound_condition(root, layout):
    """condition(root) with only output_func_path bound to layout's raw; refuses an unsupported naming mode."""
    config = condition(root)
    config['input']['output_func_path'] = str(layout['raw'])
    settings = config['input']
    per_file = settings['functions_per_output_file']
    if type(settings['entrypoint']) is not int or type(per_file) is not int or per_file < 2:
        raise ValueError('raw generation supports only the grouped entrypoint output namespace')
    return config


def is_digest(value):
    return type(value) is str and DIGEST.fullmatch(value) is not None


def generated_name(name):
    """True for a name N64Recomp writes in this profile's generated namespace."""
    return name in FIXED or UNIT.fullmatch(name) is not None


def complete_roster(names):
    """Refuse unless names are exactly the fixed files and contiguous decimal funcs_0.c..funcs_N.c."""
    names = list(names)
    units = len(names) - len(FIXED)
    if units < 1 or not all(type(name) is str for name in names):
        raise ValueError('raw registry/guest corpus missing')
    expected = {*FIXED, *(f'funcs_{index}.c' for index in range(units))}
    if set(names) != expected:
        raise ValueError('raw registry/guest corpus is not the complete grouped namespace')


def raw_entries(raw):
    """Direct raw entries by name; True only for a regular file that is not a link."""
    if not raw.exists():
        return {}
    return {entry.name: entry.is_file() and not entry.is_symlink() for entry in raw.iterdir()}


def check_owned(present, owned):
    """Refuse, and preserve, raw entries that are not regular files owned by the current claim."""
    foreign = sorted(name for name, regular in present.items() if not (regular and owned(name)))
    if foreign:
        raise ValueError(f'raw output holds entries this stage does not own; preserve prior corpora: {foreign}')


def read_json(path):
    """A fixed control file's JSON, or None when it is absent."""
    if not path.exists():
        return None
    return json.loads(path.read_text(encoding='utf-8'))


def publish(path, temporary, record):
    """Replace path with record through its fixed sibling temporary."""
    temporary.write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    os.replace(temporary, path)


def check_legacy_inputs(root, record):
    """The old owner's six input identities, its frozen source digest and the literal pins."""
    pinned = {str(root / CONDITION): None,
              str(root / PATHS['relocatable_sections_path']): None,
              str(root / LEGACY_OWNER): LEGACY_OWNER_SHA256}
    pinned[str(root / GENERATOR)] = LEGACY_GENERATOR_SHA256
    pinned.update({str(root / name): digest for name, digest in PINS.items()})
    inputs = record['inputs']
    if not is_digest(record['config_sha256']) or not isinstance(inputs, dict) or list(inputs) != list(pinned):
        raise ValueError('legacy raw receipt inputs are malformed')
    for key, digest in pinned.items():
        if not is_digest(inputs[key]):
            raise ValueError(f'legacy raw receipt digest is malformed: {key}')
        if digest is not None and inputs[key] != digest:
            raise ValueError(f'legacy raw receipt input is not the old owner pin: {key}')


def receipt_roster(root, record, fields):
    """Owned roster of a current-schema receipt or the old owner's exact five-field receipt; others refuse."""
    if not isinstance(record, dict):
        raise ValueError('raw receipt is not a record')
    if set(record) == LEGACY_FIELDS:
        check_legacy_inputs(root, record)
        owner_keys = ('condition', 'command')
    elif set(record) == {*fields, 'outputs'}:
        owner_keys = OWNER_KEYS
    else:
        raise ValueError('raw receipt has an unsupported shape')
    if any(record[key] != fields[key] for key in owner_keys):
        raise ValueError('raw receipt belongs to another producer, output or profile')
    outputs = record['outputs']
    if not isinstance(outputs, dict) or not all(is_digest(digest) for digest in outputs.values()):
        raise ValueError('raw receipt outputs are malformed')
    complete_roster(outputs)
    return sorted(outputs)


def prior_ownership(root, layout, fields, present):
    """The previous receipt and its owned roster. An invalid receipt is set aside only beside an empty raw."""
    try:
        record = read_json(layout['receipt'])
        previous = [] if record is None else receipt_roster(root, record, fields)
    except ValueError:
        if present:
            raise
        return None, []
    return record, previous


def read_journal(layout, identity):
    """The active dirty claim for this output, or None; a malformed or foreign journal refuses and is kept."""
    record = read_json(layout['journal'])
    if record is None:
        return None
    expected = dict(schema=JOURNAL_SCHEMA, **identity)
    if not isinstance(record, dict) or set(record) != {*expected, 'previous_outputs'}:
        raise ValueError('raw generation journal is malformed; preserve it')
    if any(record[key] != value for key, value in expected.items()):
        raise ValueError('raw generation journal belongs to another output or profile; preserve it')
    previous = record['previous_outputs']
    if not isinstance(previous, list):
        raise ValueError('raw generation journal roster is malformed; preserve it')
    if previous:
        complete_roster(previous)
    return record


def current_success(record, fields, layout, present):
    """True only for an exact current receipt whose config and every named raw product still hold their bytes."""
    if record is None:
        return False
    if {key: value for key, value in record.items() if key != 'outputs'} != fields:
        return False
    outputs = record['outputs']
    if set(present) != set(outputs) or not all(present.values()):
        return False
    if not layout['config'].is_file() or sha(layout['config']) != fields['config_sha256']:
        return False
    return all(sha(layout['raw'] / name) == digest for name, digest in outputs.items())


def generated_outputs(raw):
    """Hashes of the complete namespace the producer emitted; any other entry refuses and is preserved."""
    present = raw_entries(raw)
    check_owned(present, generated_name)
    complete_roster(present)
    return {name: sha(raw / name) for name in sorted(present)}


def prepare(root, output_base=None):
    """Prepare the baseline raw corpus under output_base and return its receipt; generated is in memory only.

    Reuse needs no dirty journal and an exact current receipt, config and raw product set. Otherwise the journal
    claims this stage's generated namespace before success is retired or raw is touched, and stays active until a
    complete validated success is published, so a failed or interrupted run is redone, never reused."""
    root = Path(root).resolve()
    layout, identity = output_layout(root, output_base)
    codegen_fp.verify_generator(root)
    for name, digest in PINS.items():
        if sha(root / name) != digest:
            raise ValueError(f'pinned raw input changed: {name}')
    inputs = [root / CONDITION, root / PATHS['relocatable_sections_path'], Path(__file__).resolve()]
    inputs += [root / GENERATOR, *(root / name for name in PINS)]
    dependencies = list(dict.fromkeys(inputs))
    initial = {str(path): sha(path) for path in dependencies}
    config = bound_condition(root, layout)
    serialized = toml.dumps(config)
    if toml.loads(serialized) != config:
        raise ValueError('raw condition does not round-trip')
    data = serialized.encode('utf-8')
    command = [str(root / GENERATOR), str(layout['config'])]
    fields = dict(schema=RECEIPT_SCHEMA, **identity, condition=CONDITION,
                  config_sha256=hashlib.sha256(data).hexdigest(), command=command,
                  inputs=initial, dependencies=list(initial))
    journal = read_journal(layout, identity)
    present = raw_entries(layout['raw'])
    if journal is None:
        record, previous = prior_ownership(root, layout, fields, present)
        if current_success(record, fields, layout, present):
            return dict(record, generated=False)
        check_owned(present, lambda name: name in previous)
        # Claim ownership, copying the previous roster, before success retirement or any raw change.
        claim = dict(schema=JOURNAL_SCHEMA, **identity, previous_outputs=previous)
        layout['base'].mkdir(parents=True, exist_ok=True)
        publish(layout['journal'], layout['journal_temp'], claim)
    else:
        # Resuming the earlier claim: its namespace covers partial funcs_N.c absent from the previous roster.
        check_owned(present, generated_name)
    layout['receipt'].unlink(missing_ok=True)
    for name in sorted(present):
        (layout['raw'] / name).unlink()
    layout['raw'].mkdir(parents=True, exist_ok=True)
    if not layout['config'].is_file() or layout['config'].read_bytes() != data:
        layout['config'].write_bytes(data)
    if toml.loads(layout['config'].read_text()) != config:
        raise ValueError('raw condition does not round-trip')
    with layout['log'].open('w') as log:
        subprocess.run(command, cwd=layout['base'], stdout=log, stderr=subprocess.STDOUT, check=True)
    if {str(path): sha(path) for path in dependencies} != initial:
        raise ValueError('raw inputs changed during generation')
    receipt = dict(fields, outputs=generated_outputs(layout['raw']))
    publish(layout['receipt'], layout['receipt_temp'], receipt)
    layout['journal'].unlink()
    return dict(receipt, generated=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path.cwd())
    root = parser.parse_args().root.resolve()
    raw = root / RAW
    if raw.exists() and any(raw.iterdir()):
        raise ValueError('raw generation requires a fresh output; preserve prior corpora')
    receipt = prepare(root)
    print(json.dumps({'raw_files': len(receipt['outputs'])}))


if __name__ == '__main__':
    main()
