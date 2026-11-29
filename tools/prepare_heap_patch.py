"""Prepare the qualified finite rendering replacements through one pipeline."""
from pathlib import Path
import json
import os
import re
import subprocess
import toml
from elftools.elf.elffile import ELFFile
from codegen_provenance import CPU_OUTPUT_DIRECTORIES, generated_directory, sha
from render_wrapper_contract import (
    CALLEES, HEAP_DATA, HUD_LITERALS, HUD_LINKED_LITERALS, REPLACEMENTS,
    RENDER_STORAGE, NATIVE_IMPORTS, ORIGINAL_REFERENCES, OBJECT_CONTRACTS,
    SOURCES, PATCH_INPUTS, LITERAL_SECTIONS, ORIGINAL_ELF_SHA256, UNSYMBOLIZED_DATA,
    object_parameters, linked_parameters, bundle_parameters,
    CANONICAL_BUNDLE, ORDINARY_ACTOR_BUNDLE, ACTOR_LITERAL_SECTION, MUSIC_STEM, music_selected,
    CAMERA_STEM, camera_selected, CUTSCENE_STEM, cutscene_selected,
    ORIGINAL_SECTIONS, OVERLAY_DATA, restoration_rows, original_replacements_inc)
from render_wrapper_validator import validate_heap_object
from verify_render_wrapper_image import verify as verify_image
from baseline.guest_build_inputs import (CANONICAL_STAGE, ORDINARY_STAGE, patch_headers, produce_compiles,
                                         provenance_paths, role_rows)


def windows_path(path):
    path = Path(path).resolve()
    if os.name == 'nt':
        return str(path)
    return subprocess.check_output(['wslpath', '-w', str(path)], text=True).strip()


STATE_DIRECTORY = 'heap-stage-state'
# The finite owned expensive phases in dependency order; dirtying one retires its success and every later one's.
STAGES = ('normalize', 'link', 'codegen')
STATE_SCHEMA = 1
CODEGEN_PRODUCTS = ('heap.c', 'heap.bin', 'funcs.h', 'recomp_overlays.inl')
RAW_PRODUCTS = ('model_nodes.o', 'heap.elf', *CODEGEN_PRODUCTS, 'data.syms.toml', 'heap.toml')
GENERATED_PRODUCTS = ('render_layout.h', 'render_patch_layout.h', 'heap_patch.c', 'original_replacements.inc')


def write_text_if_changed(path, text):
    """Path.write_text(text), skipped when path already holds exactly the bytes that call would write."""
    try:
        with path.open(newline='') as stream:
            current = stream.read()
    except (FileNotFoundError, UnicodeDecodeError):
        current = None
    if current != text.replace('\n', os.linesep):
        path.write_text(text)


def write_bytes_if_changed(path, data):
    """Path.write_bytes(data), skipped when path already holds exactly data."""
    try:
        current = path.read_bytes()
    except FileNotFoundError:
        current = None
    if current != data:
        path.write_bytes(data)


def private_state(generated, admitted):
    """The fixed (success, temporary) paths of each phase in generated/heap-stage-state, refused unless that is a
    plain directory confined there (outside outputs()' root-file and product-directory scan) holding no admitted
    input, product or log. Checked before the directory or any record is written or removed."""
    generated = Path(generated).resolve()
    state = generated / STATE_DIRECTORY
    if STATE_DIRECTORY in CPU_OUTPUT_DIRECTORIES:
        raise ValueError('private heap stage state would be scanned as a provenance output')
    resolved = {Path(path).resolve() for path in admitted}
    inside = sorted(str(path) for path in resolved if path == state or state in path.parents)
    if inside:
        raise ValueError(f'admitted heap patch inputs/products lie in the private stage state: {inside}')
    if state.is_symlink() or (state.exists() and not state.is_dir()):
        raise ValueError(f'private heap stage state is not a plain directory: {state}')
    state.mkdir(exist_ok=True)
    if state.resolve() != state:
        raise ValueError(f'private heap stage state resolves outside its fixed location: {state}')
    states = {}
    for name in STAGES:
        record = state / f'{name}.success.json'
        pair = (record, record.with_name(record.name + '.tmp'))
        for path in pair:
            if path.is_symlink() or (path.exists() and not path.is_file()) or path.resolve().parent != state:
                raise ValueError(f'private heap stage record is not a confined plain file: {path}')
            if path.resolve() in resolved:
                raise ValueError(f'private heap stage record aliases an admitted path: {path}')
            # A fixed record/temporary must solely own its inode: a hard link to any other file (an admitted input or
            # product included) has a distinct pathname but would be written through by the publish below.
            if path.exists() and path.lstat().st_nlink != 1:
                raise ValueError(f'private heap stage record is not a single-link owned file: {path}')
        states[name] = pair
    return states


def retire(states, stage):
    """Remove the success (and any leftover temporary) of stage and of every later phase."""
    for name in STAGES[STAGES.index(stage):]:
        for path in states[name]:
            path.unlink(missing_ok=True)


def stage_key(fields, files):
    """A phase's JSON-safe identity: its fixed fields plus each named consumed file's resolved path and current
    bytes, in order."""
    return dict(fields, files=[[name, str(Path(path).resolve()), sha(path)] for name, path in files])


def stage_success_holds(path, stage, key, products):
    """True only for a well-formed success record of exactly this phase and key whose named products still hold
    their recorded bytes. An absent, malformed or stale record, or a missing or changed product, is a miss."""
    try:
        record = json.loads(path.read_text(encoding='utf-8'))
    except (OSError, ValueError):
        return False
    if not isinstance(record, dict) or set(record) != {'schema', 'stage', 'key', 'products'}:
        return False
    if record['schema'] != STATE_SCHEMA or record['stage'] != stage or record['key'] != key:
        return False
    recorded = record['products']
    if not isinstance(recorded, dict) or set(recorded) != set(products):
        return False
    return all(product.is_file() and sha(product) == recorded[name] for name, product in products.items())


def publish_stage_success(path, temporary, stage, key, products):
    """Publish one phase's success through its fixed sibling temporary and os.replace, unless path already holds it."""
    data = (json.dumps(dict(schema=STATE_SCHEMA, stage=stage, key=key, products=products), indent=2,
                       sort_keys=True) + '\n').encode('utf-8')
    try:
        current = path.read_bytes()
    except FileNotFoundError:
        current = None
    if current != data:
        temporary.write_bytes(data)
        os.replace(temporary, path)


def data_references_text(original_data, selected):
    """The data reference TOML text. Absolute core, BSS and fresh patch data stay one ROM-less absolute row.
    Each declared original overlay data import gets its overlay section's ROM-keyed row instead, which must be a
    selected reference section: N64Recomp silently treats an unmatched ROM as absolute."""
    absolute = sorted((name, address) for name, address in original_data.items() if name not in OVERLAY_DATA)
    sections = [dict(name='.absolute_guest_data', vram=0, size=0,
                     symbols=[dict(name=name, vram=address) for name, address in absolute])]
    for section_name in sorted({OVERLAY_DATA[name] for name in original_data if name in OVERLAY_DATA}):
        section = ORIGINAL_SECTIONS[section_name]
        identity = (section.rom, section.base, section.size)
        if not any((row.get('rom'), row.get('vram'), row.get('size')) == identity for row in selected):
            raise ValueError(f'overlay data section is not a selected reference section: {section_name}')
        sections.append(dict(name=section_name, rom=section.rom, vram=section.base, size=section.size,
                             symbols=[dict(name=name, vram=address) for name, address in sorted(original_data.items())
                                      if OVERLAY_DATA.get(name) == section_name]))
    return toml.dumps({'section': sections})


def write_data_references(path, original_data, selected):
    """Write the data reference TOML text, stably: unchanged bytes are not rewritten."""
    write_text_if_changed(path, data_references_text(original_data, selected))


def prepare_heap_patch(app, executable, selected, elf_path, evidence, generated_dir=None,
                       bundle=CANONICAL_BUNDLE):
    # The default is the exact canonical eight-object image (--player-inputs and
    # every selected caller); only full ordinary generation and its replay pass
    # the ordinary actor-distance bundle.
    image = bundle_parameters(bundle)
    app = Path(app).resolve()
    generated = generated_directory(app, generated_dir)
    raw = generated / 'heap-patch-products'
    raw.mkdir(parents=True, exist_ok=True)
    log_dir = Path(evidence) / 'logs'
    log_dir.mkdir(parents=True, exist_ok=True)
    reference = generated.parent / 'config/selected.syms.toml'
    inputs = [app / name for name in PATCH_INPUTS] + [Path(executable).resolve(),
                                                   Path(elf_path).resolve(), reference]
    inputs += list(provenance_paths(app))
    # The executing producer source is the recipe every phase key binds. It is admitted, hashed, rechecked and
    # returned with the installed context, once per resolved identity (an installed run is already a PATCH_INPUTS row).
    recipe = Path(__file__).resolve()
    if recipe not in {path.resolve() for path in inputs}:
        inputs.append(recipe)
    # The ordinary glcut owner's entry stop boundary pass (instrument_continuous.py) is a consumed input.
    if cutscene_selected(image):
        boundary = app / 'tools/instrument_continuous.py'
        if boundary not in inputs:
            inputs.append(boundary)
    # Each LLVM tool is its own declared, consumed PATCH_INPUTS path; none is inferred from another tool's name.
    llvm = app / 'deps/LLVM-19.1.3-Windows-X64/bin'
    clang = llvm / 'clang.exe'
    linker = llvm / 'ld.lld.exe'
    objcopy = llvm / 'llvm-objcopy.exe'
    unadmitted = [str(path) for path in (clang, linker, objcopy) if path not in inputs]
    if unadmitted:
        raise ValueError(f'heap patch tools are not declared inputs: {unadmitted}')
    # One declared A7 maintained-guest header domain; ORIGINAL_ELF/reference rows stay the Wiseguy inputs.
    headers = patch_headers(app)
    # The eight canonical compile rows (source, flags, dependency target, include profile, object and log names)
    # come from their owner in link order. This preparer keeps output custody and every object/link/codegen check.
    rows = role_rows(app, raw, CANONICAL_STAGE, clang, windows_path, headers)
    if bundle == ORDINARY_ACTOR_BUNDLE:
        # The ordinary-only actor and HUD roles link after the eight canonical rows, in ORDINARY_ROLES order.
        rows += role_rows(app, raw, ORDINARY_STAGE, clang, windows_path, headers)
    if [compiled.unit.stem for compiled in rows] != [row['stem'] for row in image.objects]:
        raise ValueError('compile rows differ from the selected patch bundle object contracts')
    for compiled in rows:
        for path in compiled.inputs:
            if path not in inputs:
                inputs.append(path)
    includes = list(dict.fromkeys(directory for compiled in rows for directory in compiled.include_roots))
    # A missing true input refuses; it never becomes a new acceptance baseline.
    absent = [str(path) for path in inputs if not path.is_file()]
    if absent:
        raise ValueError(f'declared heap patch inputs are missing: {absent}')
    initial = {path.resolve(): sha(path) for path in inputs}
    initial.update({path.resolve(): sha(path) for directory in includes for path in directory.rglob('*.h')})
    # Fixed private stage state, validated before any write or removal: confined to generated/heap-stage-state
    # (outside outputs()' scan) and disjoint from every admitted input, compile/stage product and log.
    owned = [raw, log_dir, *(path for compiled in rows
                             for path in (compiled.object, compiled.depfile, compiled.link_object)),
             *(raw / name for name in (*RAW_PRODUCTS, 'module-semantic.json', 'syms.ld')),
             *(generated / name for name in GENERATED_PRODUCTS)]
    states = private_state(generated, [*inputs, *initial, *owned])
    contract = app / 'tools/render_wrapper_contract.py'
    # One complete selected-profile identity: canonical8 and ordinary11 share product paths, never stage success.
    profile = dict(bundle=image.name, objects=[row['stem'] for row in image.objects],
                   literal_sections=list(image.literal_sections), replacements=sorted(image.replacements))
    # Each provider's selected function row and its containing selected section are its declared restoration
    # identity; the overlay sections share RAM base 0x80800000 and differ by ROM.
    restorations = restoration_rows(image)
    functions = {f['name']: (section, f) for section in selected for f in section['functions']}
    for restoration in restorations:
        section, row = functions.get(restoration['provider'], ({}, {}))
        if ((row.get('vram'), row.get('size')) != (restoration['address'], restoration['size'])
                or (section.get('rom'), section.get('vram'), section.get('size')) !=
                (restoration['section_rom'], restoration['section_ram'], restoration['section_size'])):
            raise ValueError(f'original replacement identity changed: {restoration["provider"]}')
    if sha(Path(elf_path)) != ORIGINAL_ELF_SHA256:
        raise ValueError('original reference ELF identity changed')
    with Path(elf_path).open('rb') as stream:
        elf = ELFFile(stream)
        symbols = {symbol.name: symbol for symbol in elf.get_section_by_name('.symtab').iter_symbols()
                   if symbol.name}
        types = {0: 'STT_NOTYPE', 1: 'STT_OBJECT', 2: 'STT_FUNC'}
        for name, (address, size, kind) in {**ORIGINAL_REFERENCES, **image.references}.items():
            symbol = symbols.get(name)
            if symbol is None or (symbol['st_value'], symbol['st_size'], symbol['st_info']['type']) != (
                    address, size, types[kind]):
                raise ValueError(f'original reference row changed: {name}')
        # O15c (R25): an unsymbolized original datum (render_wrapper_contract.UNSYMBOLIZED_DATA: an address A7 C names but
        # this ELF gives no symbol) is admitted only while this pinned ELF still proves its reviewed neighbourhood. The
        # proof scans the whole .symtab sequence, never the name-keyed map above (a later same-name symbol could hide an
        # earlier one there), and (R25 FU1) every row of it, named or not: no symbol of its name anywhere; exactly one
        # symbol of each bound name, at its recorded address; no named symbol strictly between the bounds; and no sized
        # symbol, named or unnamed, over its extent. Its address reaches data.syms.toml from the contract's
        # REFERENCE_ADDRESSES, exactly as a measured row's does.
        sequence = [(symbol.name, symbol['st_value'], symbol['st_size'])
                    for symbol in elf.get_section_by_name('.symtab').iter_symbols()]
        for name, datum in UNSYMBOLIZED_DATA.items():
            bounds = [[value for named, value, _ in sequence if named == bound] for bound, _ in (datum.below, datum.above)]
            if (any(named == name for named, _, _ in sequence)
                    or bounds != [[datum.below[1]], [datum.above[1]]]
                    or any(named and datum.below[1] < value < datum.above[1] for named, value, _ in sequence)
                    or any(size and value < datum.address + datum.extent and datum.address < value + size
                           for _, value, size in sequence)):
                raise ValueError(f'unsymbolized original datum changed: {name}')
        # Each restoration's original symbol, offset and size lie in its declared original ELF section.
        for restoration in restorations:
            section = ORIGINAL_SECTIONS[restoration['section']]
            header = elf.get_section(section.elf_index)
            symbol = symbols.get(restoration['original_symbol'])
            if (header.name != restoration['section']
                    or (header['sh_addr'], header['sh_size']) != (section.base, section.size)
                    or symbol is None
                    or (symbol['st_value'], symbol['st_size'], symbol['st_info']['type'], symbol['st_shndx'])
                    != (restoration['address'], restoration['size'], 'STT_FUNC', section.elf_index)):
                raise ValueError(f'original restoration provider changed: {restoration["provider"]}')

    data, definitions, callees = linked_parameters(bundle)
    # Original exception preambles are function-typed ELF symbols consumed as
    # data by the authored initializer. Preserve that declared import use.
    original_data = {name: address for name, address in data.items() if address is not None}
    # Validate the reference semantics now; only the final alias-bearing serialization is published, after the
    # strict link below, so an unchanged repeat never churns codegen's data input.
    data_references_text(original_data, selected)
    patch_config = {'input': dict(elf_path='heap.elf', output_func_path='.', single_file_output=True,
        func_reference_syms_file=str(reference),
        data_reference_syms_files=['data.syms.toml'], output_binary_path='heap.bin',
        strict_patch_mode=True, use_absolute_symbols=True, unpaired_lo16_warnings=False,
        recomp_include='#include "recomp.h"\n#include "boot_hooks.h"\n'
        '#define osGetThreadId osGetThreadId_recomp')}
    # The alias is fresh linked data; append it after strict linking below. heap.toml is published with it.
    config_text = toml.dumps(patch_config)
    (raw / 'syms.ld').unlink(missing_ok=True)

    commands = []
    def run(command, name):
        command = [str(arg) for arg in command]
        commands.append(dict(name=name, argv=command))
        with (log_dir / name).open('w') as output:
            subprocess.run(command, cwd=app, stdout=output, stderr=subprocess.STDOUT, check=True)

    # One owned expensive phase: a current success skips only its command. Any other state retires this phase and
    # every later one before the real command runs; success is republished only at the end, after every validator,
    # the strict verifier and the input/product recheck. Validation never depends on this decision.
    entries = []
    def stage(name, fields, files, products, argv, log):
        key = stage_key(fields, files)
        ran = not stage_success_holds(states[name][0], name, key, products)
        if ran:
            retire(states, name)
            run(argv, log)
            missing = [str(path) for path in products.values() if not path.is_file()]
            if missing:
                raise ValueError(f'heap patch {name} wrote no {missing}')
        entries.append((name, fields, files, key, products,
                        {product: sha(path) for product, path in products.items()}, ran))
        return ran

    object_facts = []
    for row, compiled in zip(image.objects, rows):
        stem = row['stem']
        # The compiler writes compiled.object; the image links compiled.link_object. Only model_nodes keeps them
        # distinct: model_nodes.raw.o is normalized into model_nodes.o below.
        raw_output, output = compiled.object, compiled.link_object
        if (raw_output != output) != (stem == 'model_nodes'):
            raise ValueError(f'canonical compile row object custody changed: {stem}')
        # The owned producer compiles compiled.object and its depfile unless they are its current success; a hit runs
        # no compiler and records no command, and every object validation below runs either way.
        # A real compile of this owned row retires the phases its object feeds before the compiler runs: the raw
        # model_nodes object feeds normalization onward, every other object the link onward.
        def compile_run(argv, log, first=('normalize' if stem == 'model_nodes' else 'link')):
            retire(states, first)
            run(argv, log)
        (result,) = produce_compiles(app, [compiled], compile_run)
        local_data, local_functions, local_calls, storage, native = object_parameters(row)
        kwargs = dict(storage=storage, native=native, literals=stem == 'hud_projection',
                      wrapper_literals=stem == 'model_nodes',
                      aspect_literals=stem == 'native_aspect_projection',
                      actor_literals=stem == 'actor_distance',
                      counter_literals=stem == 'hud_counters',
                      egg_cursor_literals=stem == 'egg_cursor',
                      music_literals=stem == MUSIC_STEM,
                      camera_literals=stem == CAMERA_STEM,
                      cutscene_owner=stem == CUTSCENE_STEM)
        validate_heap_object(raw_output, local_data, local_functions, local_calls,
                             raw_wrapper_literal=stem == 'model_nodes', **kwargs)
        if stem == 'model_nodes':
            # The raw wrapper validation above always precedes the reuse decision; the normalized one always follows.
            normalize = [str(objcopy), '--redefine-sym', '$CPI0_0=$WRP0_0',
                         windows_path(raw_output), windows_path(output)]
            stage('normalize', dict(stage='normalize', argv=normalize, output=str(output.resolve()), profile=profile),
                  [('llvm-objcopy', objcopy), ('raw', raw_output), ('recipe', recipe)],
                  {'model_nodes.o': output}, normalize, 'model-nodes-literal-normalize.log')
            validate_heap_object(output, local_data, local_functions, local_calls, **kwargs)
        object_facts.append(dict(stem=stem, source=compiled.unit.source, raw_sha256=sha(raw_output),
                                 sha256=sha(output), functions=row['functions'],
                                 imports=row['imports'], compile_argv=[str(arg) for arg in compiled.argv],
                                 compiled=result['compiled'],
                                 dependencies=[str(path) for path in result['dependencies']]))
        # Every true compile input must already be admitted and pre-hashed above; none is baselined here.
        unexpected = [str(path) for path in result['dependencies'] if path.resolve() not in initial]
        if unexpected:
            raise ValueError(f'unexpected guest compile inputs of {stem}: {unexpected}')
        inputs += [path for path in result['dependencies'] if path not in inputs]

    link = [str(arg) for arg in (linker, '-m', 'elf32btsmip', '-T', windows_path(app / 'patches/game/heap.ld'),
            '--unresolved-symbols=ignore-all', '--emit-relocs', '--orphan-handling=error',
            *[windows_path(compiled.link_object) for compiled in rows],
            '-o', windows_path(raw / 'heap.elf'))]
    # The key binds the ordered link objects' paths and bytes. heap.elf is reopened and fully validated below either
    # way; its alias and layout are never taken from state.
    stage('link', dict(stage='link', argv=link, profile=profile),
          [('ld.lld', linker), ('script', app / 'patches/game/heap.ld'), ('recipe', recipe), ('contract', contract),
           *[('object:' + compiled.unit.stem, compiled.link_object) for compiled in rows]],
          {'heap.elf': raw / 'heap.elf'}, link, 'heap-link.log')
    with (raw / 'heap.elf').open('rb') as stream:
        elf = ELFFile(stream)
        symbol = elf.get_section_by_name('.symtab').get_symbol_by_name('tooie_family_birth_state')[0]
        alias = symbol['st_value'] + 804
    # Each HUD literal pool is selected by its actual image role plus both of its declared literal sections; a
    # role lacking either section, or a section without its role, is refused rather than silently unvalidated.
    roles = {row['stem'] for row in image.objects}
    declared = set(image.literal_sections)
    hud_pools = {}
    for role, pool in (('hud_projection', ('.tooie_hud_literals', '.tooie_hud_literals8')),
                       ('hud_counters', ('.tooie_counter_literals8', '.tooie_counter_literals4')),
                       ('egg_cursor', ('.tooie_egg_cursor_literals4', '.tooie_egg_cursor_literals8'))):
        present = [name in declared for name in pool]
        if (role in roles) != all(present) or any(present) != all(present):
            raise ValueError(f'HUD literal pool selection differs from the image role: {role}')
        hud_pools[role] = role in roles
    layout = validate_heap_object(raw / 'heap.elf', data, definitions, callees, linked=True,
        storage=image.storage, native=image.native_imports, literals=hud_pools['hud_projection'],
        wrapper_literals=True, aspect_literals=True, aliases={'tooie_wrapper_state': alias},
        actor_literals=ACTOR_LITERAL_SECTION in image.literal_sections,
        counter_literals=hud_pools['hud_counters'], egg_cursor_literals=hud_pools['egg_cursor'],
        music_literals=music_selected(image), camera_literals=camera_selected(image),
        cutscene_owner=cutscene_selected(image),
        extra_file_symbols=('model_nodes.c', 'player_release.c', 'native_aspect_projection.c',
                            *image.file_symbols))
    original_data['tooie_wrapper_state'] = alias
    # The final serialization only, from the alias just read out of the validated strict-linked heap.elf.
    data_text = data_references_text(original_data, selected)
    write_text_if_changed(raw / 'data.syms.toml', data_text)
    write_text_if_changed(raw / 'heap.toml', config_text)
    codegen = [str(executable), str(raw / 'heap.toml')]
    stage('codegen', dict(stage='codegen', argv=codegen, config=config_text, data=data_text, profile=profile),
          [('N64Recomp', Path(executable)), ('heap.toml', raw / 'heap.toml'),
           ('data.syms.toml', raw / 'data.syms.toml'), ('heap.elf', raw / 'heap.elf'), ('reference', reference),
           ('recipe', recipe), ('contract', contract)],
          {name: raw / name for name in CODEGEN_PRODUCTS}, codegen, 'heap-codegen.log')
    source = (raw / 'heap.c').read_text()
    # Reference symbols retain the SDK name; bind its declared host shim ABI.
    # Retire this alias when reference emission itself supplies the shim name.
    host_alias = '#define osGetThreadId osGetThreadId_recomp'
    reference_calls = re.findall(r'\bosGetThreadId\(rdram,\s*ctx\);', source)
    shim_declaration = re.search(
        r'void\s+osGetThreadId_recomp\(uint8_t\*\s*rdram,\s*recomp_context\*\s*ctx\);',
        (raw / 'funcs.h').read_text())
    if source.count(host_alias) != 1 or len(reference_calls) != 4 or not shim_declaration:
        raise ValueError('heap SDK reference host-name/prototype contract changed')
    emitted = re.findall(r'^RECOMP_FUNC void (\w+)\(', source, re.M)
    # Whole replacements plus exactly the declared patch-only operations; nothing else may be emitted.
    expected_definitions = set(image.replacements) | set(image.operations)
    if len(emitted) != len(expected_definitions) or set(emitted) != expected_definitions:
        raise ValueError(f'patch image emitted unexpected definitions: {emitted}')
    gfx, gfx_size = layout['tooie_gfx_pools']
    family, family_size = layout['tooie_family_birth_state']
    write_text_if_changed(generated / 'render_layout.h', '#pragma once\n'
        f'#define TOOIE_GFX_POOLS_VRAM 0x{gfx:08X}u\n'
        f'#define TOOIE_GFX_POOLS_END_VRAM 0x{gfx + gfx_size:08X}u\n'
        f'#define TOOIE_RENDER_BIRTH_VRAM 0x{family:08X}u\n')
    write_text_if_changed(generated / 'render_patch_layout.h', '#pragma once\n'
        f'#define TOOIE_RENDER_FAMILY_VRAM 0x{family:08X}u\n'
        f'#define TOOIE_RENDER_FAMILY_BYTES {family_size}u\n'
        f'#define TOOIE_RENDER_GFX_VRAM 0x{gfx:08X}u\n'
        f'#define TOOIE_RENDER_GFX_BYTES {gfx_size}u\n')
    if cutscene_selected(image):
        # The ordinary glcut owner keeps its pre-merge entry stop boundary: one entry poll, before any effect.
        from instrument_continuous import apply_ordinary_cutscene_entry_poll
        source, _ = apply_ordinary_cutscene_entry_poll(source, str(raw / 'heap.c'))
    write_text_if_changed(generated / 'heap_patch.c', source)
    # Plain finite initializer rows for the native restoration consumers, from the same restoration rows.
    write_bytes_if_changed(generated / 'original_replacements.inc', original_replacements_inc(restorations).encode('utf-8'))
    facts = dict(schema=1, objects=object_facts, definitions=sorted(definitions),
                 replacements={name:list(identity) for name,identity in image.replacements.items()},
                 native_imports=image.native_imports,
                 host_reference_aliases={'osGetThreadId': 'osGetThreadId_recomp'},
                 layout={name:list(value) for name,value in layout.items()},
                 wrapper_alias=alias, original_elf_sha256=ORIGINAL_ELF_SHA256, commands=commands,
                 restorations=restorations, operation_sections=image.operation_sections)
    # Semantic subrecord only. codegen_provenance owns the sole top-level receipt.
    write_text_if_changed(raw / 'module-semantic.json', json.dumps(facts, indent=2, sort_keys=True) + '\n')
    verify_image(generated, require_receipt=False, bundle=bundle)
    if any(sha(path) != initial[path.resolve()] for path in inputs):
        raise ValueError('heap patch inputs changed during preparation')
    # Every phase, hit or run, must still hold the inputs, ordered objects and derived config/data it was decided on
    # and the product bytes every validator above saw; only then does a phase that ran publish its success.
    for name, fields, files, key, products, hashes, ran in entries:
        if (stage_key(fields, files) != key
                or {product: sha(path) for product, path in products.items()} != hashes):
            raise ValueError(f'heap patch {name} stage inputs or products changed during preparation')
    for name, fields, files, key, products, hashes, ran in entries:
        if ran:
            publish_stage_success(*states[name], name, key, hashes)
    return inputs
