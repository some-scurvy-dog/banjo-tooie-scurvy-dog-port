"""Shared render-bridge helpers and the command-line entry of the selected camera composition.

Run with the existing .venv-codegen under WSL. --camera with --raw and/or --image prepares the selected
composition through prepare_camera_bridge; the non-camera image and its derived raw are retired.
The camera and Silo stages and the owner preparers read this module's bridge, bone and pair names, its raw
body reader and its registry table check. N64Recomp exclusively writes guest C.
"""
import argparse
import hashlib
import re
import subprocess
from pathlib import Path

from elftools.elf.elffile import ELFFile

import guest_build_inputs
import prepare_codegen_fp

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
# The bridge's original identities (one declaration, guest_build_inputs.BRIDGE_ORIGINALS), then the bone and pair
# definitions from their standalone owner rows, in link order after the heap image's.
BRIDGE_FUNCTIONS = list(guest_build_inputs.BRIDGE_ORIGINALS)
FUNCTIONS = (['boot_osInitialize', 'tooie_core1_osInitialize', 'heap_realloc']
             + BRIDGE_FUNCTIONS
             + [name for role_id in guest_build_inputs.STANDALONE_ROLES
                for name in guest_build_inputs.role_definitions(role_id)])
BONE_CALLEES = {'func_800ADE2C', 'func_80019AA0', 'mlMtxApply', 'func_800DE2A4', 'mlMtxPop'}


def authenticate_function_table(elf_path, overlay_path, section_name, expected_names, local_rom_base=None):
    """Authenticate one declared table against actual ELF offsets and extents; the generated text stays as emitted.

    local_rom_base is an optional, narrow normalization. When set, this section's STB_LOCAL functions are expected
    under the names codegen emits: ELF name + '_' + uppercase 8-hex ROM address, where ROM = st_value -
    local_rom_base. Other names stay exact. Membership, offsets, extents and emitted rows are checked as before."""
    local_names={}
    with elf_path.open('rb') as stream:
        elf=ELFFile(stream);index=elf.get_section_index(section_name);section=elf.get_section(index)
        symbols={s.name:s for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
        if local_rom_base is not None:
            symbols={}
            for s in elf.get_section_by_name('.symtab').iter_symbols():
                if not (s.name and s['st_info']['type']=='STT_FUNC' and s['st_shndx']==index):
                    continue
                name=s.name
                if s['st_info']['bind']=='STB_LOCAL':
                    assert s['st_value']>=local_rom_base
                    name='%s_%08X'%(s.name,s['st_value']-local_rom_base);local_names[name]=s.name
                assert name not in symbols, ('duplicate generated function name',name)
                symbols[name]=s
        expected={name:(symbols[name]['st_value']-section['sh_addr'],symbols[name]['st_size']) for name in expected_names}
        assert len(expected)==len(expected_names)>0
        assert {name for name,s in symbols.items() if s['st_info']['type']=='STT_FUNC' and s['st_shndx']==index}==set(expected)
        ordered=sorted(expected,key=lambda name:expected[name][0]);end=0
        for name in ordered:
            offset,size=expected[name];assert size>0 and offset>=end and offset+size<=section['sh_size'];end=offset+size
    text=overlay_path.read_text();table='section_%d_%s_funcs'%(index,section_name.lstrip('.'))
    pattern=r'(static FuncEntry '+re.escape(table)+r'\[\] = \{\n)(.*?)(\n\};)'
    matches=list(re.finditer(pattern,text,re.S));assert len(matches)==1;match=matches[0]
    lines=match[2].splitlines();rows={}
    for line in lines:
        parsed=re.fullmatch(r'    \{ \.func = (\w+), \.offset = (0x[0-9A-Fa-f]+), \.rom_size = (0x[0-9A-Fa-f]+) \},',line)
        assert parsed and parsed[1] not in rows
        name=parsed[1];assert name in expected and (int(parsed[2],16),int(parsed[3],16))==expected[name];rows[name]=line
    assert set(rows)==set(expected) and len(lines)==len(expected)
    # N64Recomp's traversal order is kept: the runtime lookups and the registry validators are order-independent.
    result=dict(section=section_name,index=index,elf_sha256=sha(elf_path),overlay_sha256=sha(overlay_path),generated_order=list(rows),members=[dict(name=name,offset=expected[name][0],bytes=expected[name][1]) for name in ordered],rows_rewritten=False)
    if local_rom_base is not None:
        result['local_names']=local_names
    return result
PAIR_FUNCTIONS = list(guest_build_inputs.role_definitions(guest_build_inputs.STANDALONE_PAIR_ROLE))
PAIR_CALLEES = {'func_800DF47C', 'func_801027F4', 'func_801018D8', 'func_8010347C',
                'func_800A7180', 'func_800DE498'}


def win(path):
    return subprocess.check_output(['wslpath', '-w', str(path)], text=True).strip()


def bodies(directory):
    result = {}
    for path in sorted(directory.glob('funcs_*.c')):
        text = path.read_text()
        matches = list(re.finditer(r'^RECOMP_FUNC void (\w+)\(', text, re.M))
        for i, match in enumerate(matches):
            end = matches[i + 1].start() if i + 1 < len(matches) else len(text)
            assert match[1] not in result
            result[match[1]] = text[match.start():end].rstrip() + '\n'
    return result


def main():
    if not __debug__:  # also false when PYTHONOPTIMIZE is set
        raise SystemExit('prepare_render_bridge.py: required validation uses assert; run without -O and with PYTHONOPTIMIZE unset')
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=Path.cwd())
    parser.add_argument('--raw',action='store_true');parser.add_argument('--image',action='store_true');parser.add_argument('--camera',action='store_true')
    parser.add_argument('--pre-background',action='store_true',help='Guest-owned bounded PRE projection/model slots; accepted demo and paletteOFF only')
    parser.add_argument('--shadow-fix',action='store_true',help='Bounded guest fallback shadow projection and compositor; demo carrier and paletteOFF only')
    parser.add_argument('--demo-timing',action='store_true',help='Guest-owned recorded replay wait divisor; camera carrier only')
    parser.add_argument('--minimum-host',action='store_true',help='Explicit typed cutscene/G07 minimum host guest composition')
    parser.add_argument('--npc665',action='store_true',help='Explicit reviewed NPC665 original-pose owner; actor/PRE camera carrier only')
    parser.add_argument('--backpack621',action='store_true',help='Explicit finite621 owner; existing CPU625 transports required')
    parser.add_argument('--cpu625',action='store_true',help='Explicit reviewed CPU625 owner; actor/PRE carrier only')
    parser.add_argument('--actor-palette',action='store_true',help='Explicit held engineering actor route; camera image only')
    parser.add_argument('--shadow-coefficients',action='store_true',help='Player-accepted shadow route coefficient policy; 621 camera image only')
    parser.add_argument('--flap-flip-landing',action='store_true',help='Guest Flap Flip grounded landing correction')
    parser.add_argument('--first-person-aim',action='store_true',help='Five-body optional modern FPS component; selected HOST/621/Trot composition')
    parser.add_argument('--player-boundary',type=int,choices=(0,1),default=0,help='Explicit guest player-boundary compile profile (TOOIE_PLAYER_BOUNDARY 0/1); BK graphics camera image only, matched by CMake to native TOOIE_BASELINE_PLAYER_BOUNDARY')
    parser.add_argument('--codegen-cmake',type=Path,default=None,help='Linux CMake that builds the source-owned corrected codegen for the BK camera composition; a host build prerequisite, not an N64Recomp choice')
    args=parser.parse_args();assert args.raw or args.image
    # The non-camera image and its derived raw are retired; --camera is the only route.
    if not args.camera:
        parser.error('--raw/--image without --camera are retired: only the camera composition is prepared')
    assert args.codegen_cmake is None or args.camera, 'The corrected codegen CMake prerequisite belongs to the camera composition'
    assert not args.player_boundary or (args.camera and args.image), 'The player-boundary guest profile belongs to the camera image'
    assert not args.flap_flip_landing or (args.camera and args.first_person_aim), 'Landing correction requires the qualified player composition'
    assert not args.minimum_host or (args.camera and args.actor_palette and args.pre_background), "HOST requires actor/PRE camera carrier"
    assert not args.npc665 or (args.camera and args.actor_palette and args.pre_background), "NPC665 requires actor/PRE camera carrier"
    assert not args.cpu625 or (args.camera and args.actor_palette and args.pre_background), "CPU625 requires actor/PRE camera carrier"
    assert not args.backpack621 or args.cpu625, "Backpack621 requires selected CPU625 transports"
    assert not args.pre_background or (args.camera and args.demo_timing and args.shadow_fix), 'PRE requires accepted demo and shadow carrier'
    assert not args.shadow_fix or (args.camera and args.demo_timing), 'Shadow fix requires accepted demo carrier'
    assert not (args.shadow_fix and args.actor_palette) or args.pre_background, 'Combined actor/shadow requires reviewed PRE condition'
    assert not args.demo_timing or args.camera, 'Demo timing requires camera carrier'
    assert not args.actor_palette or (args.camera and args.image), 'Actor selection requires camera image'
    assert not args.shadow_coefficients or (args.camera and args.image and args.shadow_fix and args.backpack621), 'Shadow coefficient policy requires the 621 camera image'
    # P4b: --camera prepares only the BK pipeline composition; the former non-BK camera image is retired.
    if args.camera and not (args.cpu625 and args.flap_flip_landing):
        parser.error('--camera prepares only the BK pipeline composition: select --cpu625 and --flap-flip-landing '
                     '(the non-BK camera composition is retired)')
    root = args.root.resolve()
    output = root / 'build/windows-dev/baseline/render-bridge-camera-candidate/composition-v2'
    output.mkdir(exist_ok=True, parents=True)
    generator=root/'deps/N64Recomp-codegen/build/N64Recomp'
    # Clean pinned source and build-tree identity plus the stages' product pins; not a proof of binary origin.
    if prepare_codegen_fp.verify_generator(root)['executable']!=str(generator.resolve()):
        raise ValueError(f'the original generator is not {generator}')
    def run(command, label):
        with (output / label).open('w') as log:
            subprocess.run(list(map(str, command)), cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    import prepare_camera_bridge
    prepare_camera_bridge.prepare(
        root,
        output,
        run,
        args.raw,
        args.image,
        actor_palette=args.actor_palette,
        shadow_observer=False,
        demo_timing=args.demo_timing,
        shadow_fix=args.shadow_fix,
        pre_background=args.pre_background,
        cpu625=args.cpu625,
        minimum_host=args.minimum_host,
        npc665=args.npc665,
        backpack621=args.backpack621,
        shadow_coefficients=args.shadow_coefficients,
        first_person_aim=args.first_person_aim,
        flap_flip_landing=args.flap_flip_landing,
        player_boundary=bool(args.player_boundary),
        codegen_cmake=args.codegen_cmake,
    )


if __name__=='__main__':main()
