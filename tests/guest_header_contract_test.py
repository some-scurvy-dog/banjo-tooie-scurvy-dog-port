#!/usr/bin/env python3
"""B2 header contract (P3b): the declared include roots, the shadowing rule, the named A7 supplement views and the
reconciled A7 declaration obligations of tools/baseline/guest_build_inputs.py, checked against the sources.

Source facts only. Reads the verified A7 header view and the authored guest sources; compiles nothing, writes nothing and
needs no build directory. The object bytes of the headers the contract touches are proven separately (the P3b
RESPONSE records the object-identity runs).

    python -I tests/guest_header_contract_test.py <repo>
"""
import argparse
import re
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

FAILURES = []


def need(condition, message):
    if not condition:
        FAILURES.append(message)
    return bool(condition)


# ---------------------------------------------------------------- a small C declaration scanner
_COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)
_STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"')
_BODY = re.compile(r'(\)\s*)?\{[^{}]*\}')
_QUALIFIERS = re.compile(r'\b(?:extern|static|inline|const|volatile|register)\b')
_ARRAY = re.compile(r'((?:\[[^\]]*\])+)\s*$')
_NOT_NAMES = ('sizeof', '__attribute__', '__builtin_offsetof', '_Alignof', 'defined')
_TYPE_WORDS = re.compile(r'^(?:struct|union|enum|unsigned|signed|long|short|int|char)$')


def _statements(text):
    """The file-scope statements of a header: comments, strings, preprocessor lines and brace bodies removed."""
    newline = chr(10)
    text = _STRING.sub('""', _COMMENT.sub(' ', text))
    kept, continued = [], False
    for line in text.split(newline):
        if continued or line.lstrip().startswith('#'):
            continued = line.rstrip().endswith(chr(92))
            continue
        kept.append(line)
    text = newline.join(kept)
    previous = None
    while previous != text:
        previous, text = text, _BODY.sub(lambda match: ') ;' if match.group(1) else '  ', text)
    return [' '.join(part.split()) for part in text.split(';') if part.strip()]


def _split_commas(text):
    parts, depth, current = [], 0, ''
    for character in text:
        depth += (character in '([') - (character in ')]')
        if character == ',' and depth == 0:
            parts.append(current)
            current = ''
        else:
            current += character
    parts.append(current)
    return parts


def _type(text):
    return re.sub(r'\s*\*\s*', '*', ' '.join(_QUALIFIERS.sub(' ', text).split())).strip()


def _parameter(parameter):
    parameter = _QUALIFIERS.sub(' ', ' '.join(parameter.split()))
    dimensions = []
    array = _ARRAY.search(parameter)
    if array:
        dimensions = re.findall(r'\[[^\]]*\]', array.group(1))
        parameter = parameter[:array.start()]
    if '(*' in parameter or not parameter.strip():
        return parameter.strip()
    named = re.match(r'^(.*?[\s*])([A-Za-z_]\w*)$', parameter.strip())
    if named and named.group(1).strip() and not _TYPE_WORDS.match(named.group(2)):
        parameter = named.group(1)
    parameter = re.sub(r'\s*\*\s*', '*', parameter.strip())
    if dimensions:
        parameter += '*' if len(dimensions) == 1 else '(*)' + ''.join(dimensions[1:])
    return parameter.strip()


def _signature(base, declarator):
    match = re.match(r'^(\**)\s*([A-Za-z_]\w*)\s*\((.*)\)$', declarator.strip())
    if not match:
        return None
    stars, name, parameters = match.groups()
    parameters = ' '.join(parameters.split())
    if parameters == '':
        arguments = ('?',)           # unprototyped: the parameters are unspecified
    elif parameters == 'void':
        arguments = ()
    else:
        arguments = tuple(_parameter(part) for part in _split_commas(parameters))
    return name, _type(base + stars) + '(' + ','.join(arguments) + ')'


def declarations(text):
    """name -> sorted normalized 'return(parameters)' of each function declared or defined at file scope.

    Parameter names, qualifiers and array parameters (which decay) are normalized away; an empty parameter list is
    '?' (unprototyped) and differs from (void)."""
    found = {}
    for statement in _statements(text):
        if statement.startswith(('typedef', '_Static_assert', 'static_assert')):
            continue
        segments = _split_commas(statement)
        head = re.match(r'^(.*?)([A-Za-z_]\w*)\s*\(', segments[0])
        if not head or head.group(2) in _NOT_NAMES or '(*' in segments[0].split('(')[0] + '(':
            continue
        base_text = head.group(1)
        base = re.sub(r'\*+\s*$', '', base_text).strip()
        stars = re.search(r'(\*+)\s*$', base_text)
        first = (stars.group(1) if stars else '') + segments[0][len(head.group(1)):]
        for declarator in [first] + segments[1:]:
            parsed = _signature(base, declarator)
            if parsed:
                found.setdefault(parsed[0], set()).add(parsed[1])
    return {name: sorted(signatures) for name, signatures in found.items()}


# ---------------------------------------------------------------- the checks
def read(path):
    return Path(path).read_text(encoding='utf-8', errors='replace')


def a7_declarations(headers):
    """name -> {view-relative A7 header: [signatures]} over the whole verified header view."""
    found = {}
    for top in (headers.include, headers.src, headers.ultralib_include):
        for path in sorted(Path(top).rglob('*.h')):
            relative = path.relative_to(headers.checkout).as_posix()
            for name, signatures in declarations(read(path)).items():
                found.setdefault(name, {})[relative] = signatures
    return found


def authored_files(root, G, suffixes):
    files = {}
    for directory in G.AUTHORED_SOURCE_DIRS:
        for path in sorted((root / directory).rglob('*')):
            if path.is_file() and path.suffix in suffixes:
                files[path.relative_to(root).as_posix()] = path
    return files


def check_views(root, G, a7):
    headers = authored_files(root, G, G.HEADER_SUFFIXES)
    overlaps = {}
    for relative, path in headers.items():
        if relative in G.NATIVE_ONLY_HEADERS:
            continue
        local = declarations(read(path))
        found = {name: sigs for name, sigs in local.items() if name in a7}
        if found:
            overlaps[relative] = found
    for relative, found in sorted(overlaps.items()):
        if not need(relative in G.SUPPLEMENT_VIEWS,
                    f'{relative} declares A7 functions {sorted(found)} outside SUPPLEMENT_VIEWS'):
            continue
        listed = {declaration.name: declaration for declaration in G.SUPPLEMENT_VIEWS[relative].declarations}
        need(set(found) == set(listed),
             f'{relative}: declares {sorted(set(found) - set(listed))} unlisted and lists {sorted(set(listed) - set(found))} '
             'it does not declare')
        for name, declaration in listed.items():
            if name not in found:
                continue
            theirs = a7[name].get(declaration.a7_header)
            if not need(theirs is not None, f'{relative}: {name} is not declared by {declaration.a7_header}'):
                continue
            same = all(signature in theirs for signature in found[name])
            need(same == (declaration.status == 'identical'),
                 f'{relative}: {name} is listed {declaration.status} but its comparison with '
                 f'{declaration.a7_header} is {"identical" if same else "different"} '
                 f'(view {found[name]}, A7 {theirs})')
    for relative in G.SUPPLEMENT_VIEWS:
        need(relative in headers, f'{relative}: listed supplement view is not an authored header')
    for relative in G.PRIVATE_LAYOUTS:
        need(relative in headers, f'{relative}: listed private layout is not an authored header')
        need(relative not in overlaps, f'{relative}: a private layout declares A7 functions {sorted(overlaps.get(relative, {}))}')
    return headers, overlaps


def includes_of(text):
    return re.findall(r'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', text, re.M)


def check_obligations(root, G, a7):
    # 1. DF944: the definition in ui_model_patches.c is exactly A7's prototype.
    theirs = a7.get('func_800DF944', {}).get('include/core2/1EB5E70.h')
    source = read(root / 'patches/ui_model_patches.c').replace('RECOMP_FORCE_PATCH ', '')
    mine = declarations(source).get('func_800DF944')
    need(theirs and mine and mine[0] in theirs,
         f'DF944: ui_model_patches.c defines {mine}, A7 1EB5E70.h declares {theirs}')
    need('core2/1EB5E70.h' in includes_of(read(root / 'patches/ui_model_patches.c')),
         'DF944: ui_model_patches.c does not include core2/1EB5E70.h')
    need('func_800DF944(' not in re.sub(r'/\*.*?\*/', '', read(root / 'patches/transition_patches.c'), flags=re.S),
         'DF944: the transition unit calls func_800DF944')
    # 2. 1E66990.h: three includers; only func_8008E39C is named by an authored source.
    sources = authored_files(root, G, ('.c', '.h', '.inc'))
    includers = sorted(rel for rel, path in sources.items() if 'core2/1E66990.h' in includes_of(read(path)))
    need(includers == ['patches/first_person_patches.c', 'patches/flap_flip_landing.c', 'patches/talon_trot_toggle.c'],
         f'1E66990.h: includers {includers} differ from the three reconciled units')
    integers = [name for name, by_header in a7.items()
                if any(header == 'include/core2/1E66990.h' and any(s.startswith('int(') for s in sigs)
                       for header, sigs in by_header.items())]
    need(sorted(integers) == ['func_8008D0E0', 'func_8008D3B0', 'func_8008D790', 'func_8008DF18', 'func_8008DF8C',
                              'func_8008E0E8', 'func_8008E39C'],
         f'1E66990.h: int-returning functions are {sorted(integers)}')
    for name in integers:
        if name == 'func_8008E39C':
            continue
        users = sorted(rel for rel, path in sources.items() if re.search(r'\b' + name + r'\b', read(path)))
        need(not users, f'1E66990.h: {name} (int return) is named by {users}; reconcile int against s32 first')
    trot = read(root / 'patches/talon_trot_toggle.c')
    need(re.search(r'\bfunc_8008E39C\s*\(', trot) and 'sizeof(int) == 4' in trot,
         '1E66990.h: talon_trot_toggle.c must call func_8008E39C and assert sizeof(int) == 4')
    need(not re.search(r'\bs32\s+func_8008E39C\b', trot), '1E66990.h: talon_trot_toggle.c redeclares func_8008E39C as s32')
    # 3. newoption 41/_41: no authored source names either function or includes gc/newoption.h.
    for relative, path in sources.items():
        text = read(path)
        need('gcnewoption_entrypoint_41' not in text, f'newoption: {relative} names gcnewoption_entrypoint_41')
        need('gc/newoption.h' not in includes_of(text), f'newoption: {relative} includes gc/newoption.h')


def check_shadow_includers(root, G):
    """Every includer of a declared shadow reaches its own sibling or a qualified path, never a bare -I lookup."""
    used = []
    for name, (roots, _) in G.DECLARED_SHADOWS.items():
        holders = [r for r in roots if (root / r / name).is_file()]
        if len(holders) == len(roots):
            used.append(name)
        for relative, path in authored_files(root, G, ('.c', '.h', '.inc')).items():
            for target in includes_of(read(path)):
                if Path(target).name != name:
                    continue
                if '/' in target:
                    continue
                need((path.parent / name).is_file(),
                     f'{relative}: includes the shadowed header {name} by its bare name without a sibling copy')
    return used


def build_rows(G, root, headers):
    win = str
    out = root / 'build' / 'not-written'
    image = G.camera_image_flags(root, win, True, True, True, True, True, True, headers)
    carrier = G.camera_flags(root, win, True, True, True, True, True, headers)
    silo = G.silo_flags(root, win, True, True, True, True, True, True, headers)
    standalone = G.silo_flags(root, win, True, True, True, True, False, True, headers)
    rows = []
    for unit_id, unit in G.UNITS.items():
        rows.append(G.compile_row(root, out, unit_id, image, win, {n: True for n in unit.selection_defines}))
    for role_id, unit in G.CAMERA_ROLES.items():
        selection = {name: True for name in unit.selection_defines}
        if unit.profile == G.CAMERA_PROFILE:
            rows.append(G.camera_row(root, out, role_id, image, win, selection, headers))
            rows.append(G.camera_row(root, out, role_id, carrier, win, selection, headers))
        elif unit.profile == G.SILO_PROFILE:
            selection['TOOIE_HAND862'] = False
            rows.append(G.silo_row(root, out, role_id, silo, win, selection))
            rows.append(G.silo_row(root, out, role_id, standalone, win, selection))
    rows.append(G.honey_row(root, out, win, True, True, True, True, True, headers))
    for stage in G.STAGE_ROLES:
        rows.extend(G.role_rows(root, out, stage, G.guest_compiler(root), win, headers))
    return rows


def check_roots(G, root, headers):
    rows = build_rows(G, root, headers)
    try:
        G.check_header_roots(root, rows, headers)
    except G.GuestInputError as error:
        need(False, f'a real compile row is refused by the root rule: {error}')
    return len(rows)


def check_root_rule_refuses(G):
    """The root rule refuses an undeclared root, an A7 path collision and an undeclared authored collision."""
    with tempfile.TemporaryDirectory() as scratch:
        base = Path(scratch).resolve()
        root = base / 'tree'
        a7 = base / 'a7'
        view = {'include': a7 / 'include', 'src': a7 / 'src', 'ultralib_include': a7 / 'lib/ultralib/include'}
        for directory in (*(root / r for r in G.AUTHORED_INCLUDE_ROOTS), *view.values(),
                          *(root / r for _, r in (*G.RT64_ROOTS, *G.RUNTIME_ROOTS))):
            directory.mkdir(parents=True, exist_ok=True)
        headers = G.PatchHeaders(checkout=a7, **view)

        def row(*directories):
            return SimpleNamespace(unit=SimpleNamespace(id='probe'), argv=['clang', *('-I' + str(d) for d in directories),
                                                                           '-c', 'x.c'])

        def refused(*directories):
            try:
                G.check_header_roots(root, [row(*directories)], headers)
            except G.GuestInputError as error:
                return str(error)
            return None

        guest, silo = root / G.AUTHORED_INCLUDE_ROOTS[0], root / G.AUTHORED_INCLUDE_ROOTS[1]
        patches = root / 'patches'
        need(refused(guest, silo, view['include']) is None, 'root rule: empty declared roots are refused')
        stray = base / 'stray'
        stray.mkdir()
        need(refused(stray) and 'not a declared header root' in refused(stray), 'root rule: an undeclared root is accepted')
        (patches / 'only_authored.h').write_text('', encoding='utf-8')
        (view['include'] / 'common_probe.h').write_text('', encoding='utf-8')
        (patches / 'common_probe.h').write_text('', encoding='utf-8')
        need(refused(patches, view['include']), 'root rule: an authored header shadowing an A7 header is accepted')
        need(refused(patches) is None, 'root rule: a path held by one root of the command is refused')
        (guest / 'twin_probe.h').write_text('', encoding='utf-8')
        (silo / 'twin_probe.h').write_text('', encoding='utf-8')
        need(refused(guest, silo), 'root rule: an undeclared authored shadow is accepted')
        need(refused(guest) is None and refused(silo) is None, 'root rule: a collision outside one command is refused')
        (guest / 'twin_probe.h').unlink()
        (silo / 'twin_probe.h').unlink()
        name, (roots, _) = next(iter(G.DECLARED_SHADOWS.items()))
        for relative in roots:
            (root / relative / name).write_text('', encoding='utf-8')
        need(refused(*(root / relative for relative in roots)) is None, 'root rule: a declared shadow is refused')
        (a7 / 'include' / name).write_text('', encoding='utf-8')
        need(refused(root / roots[0], view['include']), 'root rule: a declared shadow name also held by A7 is accepted')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('repo', type=Path)
    root = parser.parse_args().repo.resolve()
    sys.path.insert(0, str(root / 'tools' / 'baseline'))
    import guest_build_inputs as G

    headers = G.patch_headers(root)
    a7 = a7_declarations(headers)
    need(len(a7) > 1000, f'A7 declarations: only {len(a7)} functions scanned')
    scanned, overlaps = check_views(root, G, a7)
    check_obligations(root, G, a7)
    shadows = check_shadow_includers(root, G)
    rows = check_roots(G, root, headers)
    check_root_rule_refuses(G)
    if FAILURES:
        print('\n'.join('FAIL ' + failure for failure in FAILURES))
        print(f'guest header contract: {len(FAILURES)} failure(s)')
        return 1
    entries = sum(len(view.declarations) for view in G.SUPPLEMENT_VIEWS.values())
    print(f'guest header contract: {len(scanned)} authored headers, {len(a7)} A7 functions, {len(G.SUPPLEMENT_VIEWS)} '
          f'supplement views ({entries} entries), {len(G.PRIVATE_LAYOUTS)} private layouts, {rows} compile rows, '
          f'declared shadows in use {shadows}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
