"""Prepare the fixed boot/core1 initializer objects for the one selected image link.

Maintained successor of the A-BOOT/A-CORE1-INIT/M2 preparation: the same authored
guest C and its validated objects. The selected camera image passes them, with the
accepted canonical heap object, straight to its one final link; this stage
links and generates nothing. Run under the existing WSL codegen environment after
tools/prepare_codegen.py and prepare_baseline_raw.py. The boot and core1 compile rows
are owned by guest_build_inputs; this preparer keeps their output custody and every
object validation. data_symbols() is the constant data reference of these objects.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import guest_build_inputs
import prepare_codegen_fp as codegen_fp

OUTPUT = 'build/windows-dev/baseline/heap-patch'
DATA = {'boot___osFinalrom': 0x80006F50, 'boot_osClockRate': 0x80004250,
        'boot_osViClock': 0x80004258, 'boot___Dom1SpeedParam': 0x80006F60,
        'boot___Dom2SpeedParam': 0x80006FD8, 'boot___osExceptionPreamble': 0x80001C90,
        'osTvType': 0x80000300, 'osResetType': 0x8000030C, 'osAppNMIBuffer': 0x8000031C}
CALLEES = {'boot___osSetFpcCsr'}
CORE1_DATA = {'__osFinalrom': 0x8007EAD0, 'osClockRate': 0x80041390,
              'osViClock': 0x80041398, '__Dom1SpeedParam': 0x8007EAE0,
              '__Dom2SpeedParam': 0x8007EB58, '__osExceptionPreamble': 0x80031FE0,
              **{n: DATA[n] for n in ('osTvType', 'osResetType', 'osAppNMIBuffer')}}
HEAP_DATA = {'D_8003F750': 0x8003F750}
# Each boot role's validated data imports, in link order; its source, compile and definitions are the role row's.
OBJECT_DATA = {guest_build_inputs.BOOT_INITIALIZE_ROLE: DATA, guest_build_inputs.CORE1_INITIALIZE_ROLE: CORE1_DATA}
# Linked image definitions in emission order: the boot roles, then the accepted canonical heap object.
FUNCTIONS = [name for role in guest_build_inputs.BOOT_IMAGE_ROLES for name in guest_build_inputs.role_definitions(role)]
PINS = {'deps/banjo-tooie/build/us/banjotooie_decompressed.elf': '331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f',
        'config/selected.syms.toml': '37998003f59c74676667c898ef960641f195bfdefb4b47181665e75a8aada395',
        'deps/LLVM-19.1.3-Windows-X64/bin/clang.exe': '6ac72dac3eb54eb7f807b0c4428c8a61cf73fe77d00be8aec8bc07ab94cdcf23',
        'deps/LLVM-19.1.3-Windows-X64/bin/ld.lld.exe': '91da6d00511f43b86c8f9800888e6c66939a864e860bfda6594c1c186fd97a77'}
# The original generator is the pinned checkout's own clean source build (prepare_codegen_fp.verify_generator); its
# host-built bytes are recorded in this stage's inputs. This stage links and generates nothing.
# Private freshness record of this stage under its explicit output; never acceptance or a receipt input.
STAGE_SUCCESS = 'boot-stage.success.json'
STAGE_SUCCESS_TEMP = STAGE_SUCCESS + '.tmp'
STAGE_SCHEMA = 'boot-stage-success/2'
# The only products that record binds: the two role objects the selected image links.
STAGE_PRODUCTS = ('boot.o', 'core1.o')
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()


def data_symbols():
    data = DATA | CORE1_DATA | HEAP_DATA
    return {'section': [dict(name='.absolute_boot_data', vram=0, size=0,
                             symbols=[dict(name=n, vram=a) for n, a in data.items()])]}


def win(path):
    path = Path(path).resolve()
    return str(path) if os.name == 'nt' else subprocess.check_output(['wslpath', '-w', str(path)], text=True).strip()


def write_text_if_changed(path, text):
    """Path.write_text(text), skipped when path already holds exactly the bytes that call would write."""
    try:
        with path.open(newline='') as stream:
            current = stream.read()
    except (FileNotFoundError, UnicodeDecodeError):
        current = None
    if current != text.replace('\n', os.linesep):
        path.write_text(text)


def publish_stage_success(path, temporary, record):
    """Publish record at path through its fixed sibling temporary and os.replace, unless path already holds it."""
    data = (json.dumps(record, indent=2) + '\n').encode('utf-8')
    try:
        current = path.read_bytes()
    except FileNotFoundError:
        current = None
    if current != data:
        temporary.write_bytes(data)
        os.replace(temporary, path)


def validate(path, data, functions, callees):
    with path.open('rb') as stream:
        elf = ELFFile(stream)
        if elf.elfclass != 32 or elf.little_endian or elf['e_machine'] != 'EM_MIPS':
            raise ValueError('expected big-endian MIPS32 ELF')
        symbols = list(elf.get_section_by_name('.symtab').iter_symbols())
        imports = {s.name for s in symbols if s.name and s['st_shndx'] == 'SHN_UNDEF'}
        if imports != callees | set(data):
            raise ValueError(f'unexpected imports: {sorted(imports)}')
        definitions = [s.name for s in symbols if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
        if set(definitions) != set(functions) or len(definitions) != len(functions):
            raise ValueError(f'function definition drift: {definitions}')
        code_index = next(i for i, s in enumerate(elf.iter_sections()) if s.name == '.recomp_patch')
        code = elf.get_section(code_index).data()
        allowed_sections = {'.recomp_patch', '.reginfo', '.MIPS.abiflags'}
        for section in elf.iter_sections():
            if section.name.startswith('.got') or (section['sh_flags'] & 2 and section['sh_size'] and section.name not in allowed_sections):
                raise ValueError(f'unexpected allocated storage: {section.name}')
            if isinstance(section, RelocationSection) and section['sh_info'] == code_index:
                table = elf.get_section(section['sh_link'])
                for reloc in section.iter_relocations():
                    symbol = table.get_symbol(reloc['r_info_sym'])
                    name, kind = symbol.name, reloc['r_info_type']
                    if kind == 4 and symbol['st_info']['type'] == 'STT_SECTION' and symbol['st_shndx'] == code_index:
                        offset = reloc['r_offset']
                        target = (int.from_bytes(code[offset:offset+4], 'big') & 0x03FFFFFF) << 2
                        if not 0 <= target < len(code):
                            raise ValueError('local jump leaves patch')
                    elif name not in callees | set(data) or kind not in {4, 5, 6} or (kind == 4 and name not in callees):
                        raise ValueError(f'unsupported relocation: {name} type {kind}')
        for offset in range(0, len(code), 4):
            word = int.from_bytes(code[offset:offset+4], 'big')
            if word >> 26 not in {2, 3} and (28 in {(word >> 21) & 31, (word >> 16) & 31} or (word >> 26 == 0 and (word >> 11) & 31 == 28)):
                raise ValueError(f'GP dependency at {offset:x}')


def prepare(root, output):
    """Run the boot/core1 preparation into output and return its written receipt; every validation is enforced.

    It compiles and validates the two role objects only. The selected camera image links them in its one final link,
    and data_symbols() is their constant data reference."""
    root, output = Path(root).resolve(), Path(output).resolve()
    codegen_fp.verify_generator(root)
    for name, digest in PINS.items():
        if sha(root / name) != digest:
            raise ValueError(f'pinned heap image input changed: {name}')
    original = root / 'deps/banjo-tooie/build/us/banjotooie_decompressed.elf'
    selected = root / 'config/selected.syms.toml'
    heap_object = root / 'generated/heap-patch-products/heap.o'
    generator = root / 'deps/N64Recomp-codegen/build/N64Recomp'
    compiler = root / 'deps/LLVM-19.1.3-Windows-X64/bin/clang.exe'
    linker = compiler.parent / 'ld.lld.exe'
    raw_header = root / 'build/windows-dev/baseline/raw/funcs.h'
    data = DATA | CORE1_DATA | HEAP_DATA
    with original.open('rb') as stream:
        symbols = {s.name: s for s in ELFFile(stream).get_section_by_name('.symtab').iter_symbols() if s.name}
        if any(symbols[n]['st_value'] != address for n, address in data.items()):
            raise ValueError('ELF data address drift')
        for name, identity in [('boot_osInitialize', (0x800016F0, 0x2A8)), ('osInitialize', (0x8002D7B0, 0x2A8))]:
            if (symbols[name]['st_value'], symbols[name]['st_size']) != identity:
                raise ValueError(f'original initializer identity drift: {name}')
    with heap_object.open('rb') as stream:
        heap_imports = {s.name for s in ELFFile(stream).get_section_by_name('.symtab').iter_symbols()
                        if s.name and s['st_shndx'] == 'SHN_UNDEF'}
    if not set(HEAP_DATA) <= heap_imports:
        raise ValueError('accepted heap object data import changed')
    # One declared A7 maintained-guest header domain; the original ELF/selected symbols above stay Wiseguy inputs.
    headers = guest_build_inputs.patch_headers(root)
    output.mkdir(parents=True, exist_ok=True)
    # The boot and core1 compile rows (source, flags, dependency target, include profile, object and log names)
    # come from their owner in link order; this preparer keeps output custody and the object validation.
    rows = guest_build_inputs.role_rows(root, output, guest_build_inputs.BOOT_STAGE, compiler, win, headers)
    if (tuple(row.unit.id for row in rows) != tuple(OBJECT_DATA)
            or any(row.object != row.link_object for row in rows)):
        raise ValueError('boot compile rows differ from the boot object validation rows')
    includes = list(dict.fromkeys(directory for row in rows for directory in row.include_roots))
    inputs = [original, selected, heap_object, generator, compiler, linker, raw_header, Path(__file__).resolve(),
              *(row.source for row in rows), *guest_build_inputs.provenance_paths(root)]
    for row in rows:
        for path in row.inputs:
            if path not in inputs:
                inputs.append(path)
    initial = {p.resolve(): sha(p) for p in inputs}
    initial.update({p.resolve(): sha(p) for directory in includes for p in directory.rglob('*.h')})
    commands = []
    success = output / STAGE_SUCCESS
    success_temp = output / STAGE_SUCCESS_TEMP
    def run(command, name):
        # Every actual compile command first retires this stage's success.
        success.unlink(missing_ok=True)
        commands.append([str(a) for a in command])
        with (output / name).open('w') as log:
            subprocess.run([str(a) for a in command], cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    compile_rows = []
    for row in rows:
        # The owned producer compiles row.object and its depfile unless they are its current success; a hit runs no
        # compiler and records no command, and the object validation below runs either way.
        (result,) = guest_build_inputs.produce_compiles(root, [row], run)
        validate(row.object, OBJECT_DATA[row.unit.id], list(row.unit.public_definitions), CALLEES)
        # Every true compile input must already be admitted and pre-hashed above; none is baselined here.
        unexpected = [str(path) for path in result['dependencies'] if path.resolve() not in initial]
        if unexpected:
            raise ValueError(f'unexpected compile inputs of {row.unit.id}: {unexpected}')
        inputs += [path for path in result['dependencies'] if path not in inputs]
        compile_rows.append(dict(unit=row.unit.id, source=str(row.source), object=str(row.object),
                                 depfile=str(row.depfile), compile_argv=[str(arg) for arg in row.argv],
                                 compiled=result['compiled'],
                                 dependencies=[str(path) for path in result['dependencies']]))
    # The selected camera image links these role objects, with the heap object, in its one final link;
    # this stage links and generates nothing. data_symbols() is their constant data reference.
    role_objects = [row.object for row in rows]
    own_names = [*STAGE_PRODUCTS, 'receipt.json', STAGE_SUCCESS, STAGE_SUCCESS_TEMP]
    own_outputs = {(output / name).resolve() for name in own_names}
    for row in rows:
        own_outputs.update(path.resolve() for path in (row.object, row.link_object, row.depfile, output / row.log))
    # Ordered semantic inputs and producer-returned compile prerequisites, never this stage's own outputs.
    dependencies = [path for path in dict.fromkeys(p.resolve() for p in inputs) if path not in own_outputs]
    stage_fields = dict(schema=STAGE_SCHEMA, root=str(root), output=str(output),
                        inputs={str(path): initial[path] for path in dependencies},
                        objects=[[str(path), sha(path)] for path in role_objects])
    # BaselineBootPatch force-includes raw funcs.h; the FCSR helper ABI must be declared there.
    if 'void boot___osSetFpcCsr(uint8_t* rdram, recomp_context* ctx);' not in raw_header.read_text():
        raise ValueError('raw corpus lacks the boot FCSR helper prototype')
    if any(sha(p) != initial[p.resolve()] for p in inputs):
        raise ValueError('preparation inputs changed')
    outputs = {p.name: sha(p) for p in sorted(output.iterdir())
               if p.is_file() and p.name not in ('receipt.json', STAGE_SUCCESS, STAGE_SUCCESS_TEMP)}
    receipt = dict(condition='BASELINE-BOOT-CORE1-M2/code-only', inputs={str(p): initial[p.resolve()] for p in inputs},
                   commands=commands, compile_rows=compile_rows, guest_header_domain=headers.record(),
                   outputs=outputs, dependencies=[str(path) for path in dependencies])
    write_text_if_changed(output / 'receipt.json', json.dumps(receipt, indent=2) + '\n')
    if all(name in outputs for name in STAGE_PRODUCTS):
        products = {name: outputs[name] for name in STAGE_PRODUCTS}
        publish_stage_success(success, success_temp, dict(stage_fields, products=products))
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path.cwd())
    root = parser.parse_args().root.resolve()
    output = root / OUTPUT
    if output.exists() and any(output.iterdir()):
        raise ValueError('heap image requires a fresh output; preserve prior evidence')
    prepare(root, output)


if __name__ == '__main__':
    main()
