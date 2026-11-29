#!/usr/bin/env python3
'''Focused stdlib checks of tests/operation_receipt_identity.py.

Covers:
- stable identities across truthful full, reuse and recovery execution telemetry;
- changed identities for changed semantic inputs, outputs and profile fields;
- refusals for missing, invalid, stale or altered evidence;
- the location-independent /2 kinds: equal identities at two checkout roots, changed identities for changed sources,
  products and codegen sources, an unchanged identity for a changed codegen executable alone, and refusals for a
  missing root or any absolute path outside it.

Run with: python -I tests/test_operation_receipt_identity.py. It writes only inside its own temporary directory.
'''
import hashlib
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

HELPER = Path(__file__).resolve().with_name('operation_receipt_identity.py')
_SPEC = importlib.util.spec_from_file_location('operation_receipt_identity_under_test', HELPER)
owner = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(owner)


def digest(data):
    return hashlib.sha256(data if isinstance(data, bytes) else data.encode('utf-8')).hexdigest()


def encode(value):
    return json.dumps(value, indent=2).encode('utf-8')


def role_records(compiled):
    return {role: {'sha256': digest(role), 'frames': {role: 16}, 'compiled': compiled} for role in owner.IMAGE_ROLES}


def image_receipt(compiled=True, reused=False):
    outputs = {name: digest(name) for name in owner.IMAGE_OUTPUTS}
    outputs.update({'link.log': digest(f'log {compiled}'), 'RAW_BINDING.json': digest(f'raw {compiled}'),
                    'MODEL_UNQUALIFIED_LINK.json': digest(f'link {compiled}')})
    return {'scope': 'Mechanically checked composition', 'image_bytes': 4, 'bk_pipeline': True,
            'objects': {'music_gain': {'definitions': ['func_80025ED0'], 'compiled': compiled,
                                       'inputs': {'/src/patches/music_gain.c': digest('owner')}},
                        'unselected': None},
            'backpack621_object': {'sha256': digest('backpack621'), 'definitions': [], 'compiled': compiled},
            'lifecycle_object': {'sha256': digest('lifecycle'), 'frames': {'lifecycle': 24}, 'compiled': compiled},
            'shared_objects': role_records(compiled), 'actor_root_objects': role_records(compiled),
            'inputs': {'/src/patches/music_gain.c': digest('owner')}, 'outputs': outputs,
            'link_codegen_reused': reused}


CODEGEN = {'executable': 'build/windows-dev/baseline/codegen-fp/build/upstream/N64Recomp',
           'base_revision': 'ffb39cdad1da5de07eaaa48bd1db4a89a7986771',
           'patch': 'patches/codegen/fp-condition-bit.patch', 'owner': 'tools/baseline/prepare_codegen_fp.py',
           'driver': 'tools/baseline/codegen-fp/CMakeLists.txt'}


def native(root):
    # The producer's wslpath -w spelling of a /mnt/<drive>/... or forward-slash drive root.
    drive, rest = (root[5], root[6:]) if root.startswith('/mnt/') else (root[0], root[2:])
    return drive.upper() + ':' + rest.replace('/', chr(92))


def located(record, root, executable='executable'):
    # The record as a producer at checkout root writes it: absolute inputs, compile argv and dependency rows, plus
    # the native tool argv that names the same checkout by its Windows spelling.
    record = json.loads(json.dumps(record))
    record['checkout_root'] = root
    record['checkout_native_root'] = native(root)
    alias = native(root)
    record['native_argv'] = ['clang.exe', '-I' + alias + chr(92) + 'include', alias + chr(92) + 'patches' + chr(92) + 'x.c']
    record['inputs'] = {f'{root}/src/patches/music_gain.c': digest('owner')}
    record.setdefault('objects', {})
    if 'outputs' in record:
        codegen = dict(CODEGEN, executable_sha256=digest(executable), patch_sha256=digest('patch'),
                       owner_sha256=digest('codegen owner'), driver_sha256=digest('driver'))
        record['codegen_fp'] = codegen
        for name in ('executable', 'patch', 'owner', 'driver'):
            record['inputs'][f'{root}/{codegen[name]}'] = codegen[f'{name}_sha256' if name != 'executable'
                                                                  else 'executable_sha256']
        record['objects']['music_gain']['inputs'] = {f'{root}/src/patches/music_gain.c': digest('owner')}
        record['objects']['music_gain']['compile_argv'] = ['clang', f'-I{root}/patches', f'{root}/patches/music_gain.c']
        record['dependencies'] = [f'{root}/patches/music_gain.c', f'{root}/{CODEGEN["executable"]}']
    return record


def link_record(compiled=True, raw='raw'):
    record = {'scope': 'MODEL_UNQUALIFIED linked candidate', 'image_sha256': digest('image'), 'image_bytes': 4,
              'elf_sha256': digest('elf'), 'inputs': {'/src/a.c': digest('a')},
              'generated': {'boot.c': digest('boot.c')}, 'raw_binding_sha256': digest(raw),
              'model': {'force': ['func_800DE498']},
              'cutscene_object': {'sha256': digest('cutscene'), 'compiled': compiled},
              'retired_selected_shadow_owner': {'helper': 'tooie_shadow_de498', 'shadow_object': None}}
    for name in owner.LINK_OBJECTS:
        record[name] = {'sha256': digest(name), 'compiled': compiled}
    return record


class IdentityTest(unittest.TestCase):
    def identity(self, kind, value):
        return owner.identity(kind, value if isinstance(value, bytes) else encode(value))

    def refuses(self, kind, value):
        with self.assertRaises(owner.IdentityError):
            self.identity(kind, value)

    def test_stable_across_execution_telemetry(self):
        full = self.identity(owner.KIND_IMAGE, image_receipt(True, False))
        self.assertRegex(full, '^[0-9a-f]{64}$')
        for compiled, reused in ((False, True), (False, False), (True, True)):
            self.assertEqual(self.identity(owner.KIND_IMAGE, image_receipt(compiled, reused)), full)
        self.assertNotEqual(digest(encode(image_receipt(True, False))), digest(encode(image_receipt(False, True))))
        link = self.identity(owner.KIND_LINK, link_record())
        self.assertEqual(self.identity(owner.KIND_LINK, link_record(False, 'other raw telemetry')), link)
        self.assertNotEqual(link, full)

    def test_envelope_spelling_does_not_matter(self):
        value = image_receipt()
        compact = json.dumps(value, separators=(',', ':'), sort_keys=True).encode('utf-8')
        self.assertEqual(self.identity(owner.KIND_IMAGE, compact), self.identity(owner.KIND_IMAGE, value))

    def test_semantic_changes_change_identity(self):
        base = self.identity(owner.KIND_IMAGE, image_receipt())
        changes = (lambda r: r['inputs'].update({'/src/patches/music_gain.c': digest('edited')}),
                   lambda r: r['shared_objects']['bone'].update(sha256=digest('other bone object')),
                   lambda r: r['actor_root_objects']['actor'].update(frames={'actor': 32}),
                   lambda r: r['lifecycle_object'].update(sha256=digest('other lifecycle object')),
                   lambda r: r['backpack621_object'].update(definitions=['extra']),
                   lambda r: r['shared_objects'].update(hand={'sha256': digest('hand')}),
                   lambda r: r['outputs'].update({'boot.bin': digest('other image')}),
                   lambda r: r['outputs'].update({'camera_identity_layout.h': digest('other layout')}),
                   lambda r: r.update(bk_pipeline=False),
                   lambda r: r['objects']['music_gain']['definitions'].append('extra'),
                   lambda r: r.update(image_bytes=8))
        for change in changes:
            receipt = image_receipt()
            change(receipt)
            self.assertNotEqual(self.identity(owner.KIND_IMAGE, receipt), base)
        link = self.identity(owner.KIND_LINK, link_record())
        changes = (lambda r: r.update(elf_sha256=digest('metadata-changed elf')),
                   lambda r: r['generated'].update({'boot.c': digest('edited')}),
                   lambda r: r['object'].update(sha256=digest('other object')),
                   lambda r: r['inputs'].update({'/src/b.c': digest('b')}),
                   lambda r: r['model'].update(force=[]))
        for change in changes:
            record = link_record()
            change(record)
            self.assertNotEqual(self.identity(owner.KIND_LINK, record), link)

    def test_actor_root_objects_optional(self):
        receipt = image_receipt()
        receipt.pop('actor_root_objects')
        without = self.identity(owner.KIND_IMAGE, receipt)
        self.assertRegex(without, '^[0-9a-f]{64}$')
        self.assertNotEqual(without, self.identity(owner.KIND_IMAGE, image_receipt()))

    def test_shape_and_kind_refusals(self):
        self.refuses('unknown/1', image_receipt())
        self.refuses(owner.KIND_LINK, image_receipt())
        self.refuses(owner.KIND_IMAGE, link_record())
        mutations = (lambda r: r.pop('link_codegen_reused'), lambda r: r.update(link_codegen_reused='yes'),
                     lambda r: r['outputs'].pop('boot.elf'), lambda r: r['objects']['music_gain'].update(compiled=1),
                     lambda r: r.update(model={'object': {'compiled': True}}),
                     lambda r: r['inputs'].update({'/src/x.c': 'pending'}), lambda r: r.update(objects={}),
                     lambda r: r.update(semantic_outputs={}), lambda r: r.update(image_bytes=0),
                     lambda r: r.pop('backpack621_object'), lambda r: r.update(lifecycle_object=None),
                     lambda r: r['lifecycle_object'].update(compiled='yes'), lambda r: r['shared_objects'].pop('bk'),
                     lambda r: r['shared_objects'].update(bone=None), lambda r: r.update(actor_root_objects=None),
                     lambda r: r['shared_objects'].update(hand={'compiled': True}),
                     lambda r: r['actor_root_objects']['pair'].update(nested={'compiled': False}))
        for mutate in mutations:
            receipt = image_receipt()
            mutate(receipt)
            self.refuses(owner.KIND_IMAGE, receipt)
        mutations = (lambda r: r.pop('object'), lambda r: r.update(scope='other'),
                     lambda r: r.update(raw_binding_sha256='pending'),
                     lambda r: r['retired_selected_shadow_owner'].pop('shadow_object'),
                     lambda r: r['model'].update(compiled=False), lambda r: r.update(cull_object=None))
        for mutate in mutations:
            record = link_record()
            mutate(record)
            self.refuses(owner.KIND_LINK, record)
        self.refuses(owner.KIND_IMAGE, b'{"scope": 1, "scope": 2}')
        self.refuses(owner.KIND_IMAGE, b'{"image_bytes": NaN}')
        self.refuses(owner.KIND_IMAGE, b'[]')
        self.refuses(owner.KIND_IMAGE, b'\xff')


class AuthenticateTest(unittest.TestCase):
    def composition(self, root):
        composition = root / 'composition-v2'
        composition.mkdir()
        source = root / 'a.c'
        source.write_bytes(b'int a;')
        files = {name: name.encode('utf-8') for name in owner.IMAGE_OUTPUTS}
        files.update({'boot.bin': bytes(4), 'boot.elf': b'ELF', 'RAW_BINDING.json': b'{}', 'link.log': b'log'})
        for name, data in files.items():
            (composition / name).write_bytes(data)
        inputs = {source.as_posix(): digest(source.read_bytes())}
        codegen = {}
        for name in ('executable', 'patch', 'owner', 'driver'):
            path = root / CODEGEN[name]
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(name.encode('utf-8'))
            inputs[path.as_posix()] = codegen['executable_sha256' if name == 'executable' else f'{name}_sha256'] = \
                digest(path.read_bytes())
        receipt = image_receipt()
        receipt['inputs'] = dict(inputs)
        receipt['objects']['music_gain']['inputs'] = {source.as_posix(): digest(source.read_bytes())}
        receipt['outputs'] = {name: digest(data) for name, data in files.items()}
        receipt['checkout_root'] = root.as_posix()
        receipt['checkout_native_root'] = native(root.as_posix())
        receipt['codegen_fp'] = dict(CODEGEN, **codegen)
        (composition / 'receipt.json').write_bytes(encode(receipt))
        link = link_record()
        link.update(inputs=dict(inputs), image_sha256=digest(files['boot.bin']), elf_sha256=digest(files['boot.elf']),
                    raw_binding_sha256=digest(files['RAW_BINDING.json']), generated={'boot.c': digest(files['boot.c'])},
                    checkout_root=root.as_posix(), checkout_native_root=native(root.as_posix()))
        (composition / 'MODEL_UNQUALIFIED_LINK.json').write_bytes(encode(link))
        return composition, source

    def authenticate(self, composition, kind):
        return owner.authenticate_current(kind, composition / dict(owner.ENVELOPES)[kind], composition)

    def refused(self, composition, kind):
        with self.assertRaises(owner.IdentityError):
            self.authenticate(composition, kind)

    def test_current_evidence_passes(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, _ = self.composition(Path(temporary))
            for kind, name in owner.ENVELOPES:
                result = self.authenticate(composition, kind)
                data = (composition / name).read_bytes()
                self.assertEqual(result['identity'], owner.identity(kind, data))
                self.assertEqual(result['envelope_sha256'], digest(data))

    def test_stale_input_refuses(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, source = self.composition(Path(temporary))
            source.write_bytes(b'int b;')
            for kind, _ in owner.ENVELOPES:
                self.refused(composition, kind)

    def test_missing_input_refuses(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, source = self.composition(Path(temporary))
            source.unlink()
            for kind, _ in owner.ENVELOPES:
                self.refused(composition, kind)

    def test_altered_declared_output_refuses(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, _ = self.composition(Path(temporary))
            (composition / 'camera_identity_layout.h').write_bytes(b'altered')
            self.refused(composition, owner.KIND_IMAGE)
            (composition / 'boot.c').write_bytes(b'altered')
            self.refused(composition, owner.KIND_LINK)

    def test_altered_raw_binding_indirection_refuses(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, _ = self.composition(Path(temporary))
            (composition / 'RAW_BINDING.json').write_bytes(b'{"compiled": true}')
            for kind, _ in owner.ENVELOPES:
                self.refused(composition, kind)

    def test_wrong_envelope_name_refuses(self):
        with tempfile.TemporaryDirectory() as temporary:
            composition, _ = self.composition(Path(temporary))
            with self.assertRaises(owner.IdentityError):
                owner.authenticate_current(owner.KIND_LINK, composition / 'receipt.json', composition)


class LocationIndependentTest(unittest.TestCase):
    ROOTS = ('/mnt/c/work/a/repo', '/mnt/d/work/fork')

    def identity(self, kind, value):
        return owner.identity(kind, encode(value))

    def refuses(self, kind, value):
        with self.assertRaises(owner.IdentityError):
            self.identity(kind, value)

    def both(self):
        return ((owner.KIND_IMAGE_V2, image_receipt()), (owner.KIND_LINK_V2, link_record()))

    def test_equal_at_two_checkout_roots(self):
        for kind, record in self.both():
            first, second = (self.identity(kind, located(record, root)) for root in self.ROOTS)
            self.assertEqual(first, second)
            # The /1 kinds keep their exact meaning: the recorded root still changes them.
            base = owner.BASE_KINDS[kind]
            self.assertNotEqual(*(self.identity(base, located(record, root)) for root in self.ROOTS))
        # A drive-form root (native test hosts) relocates the same way.
        self.assertEqual(self.identity(owner.KIND_IMAGE_V2, located(image_receipt(), 'C:/work/repo')),
                         self.identity(owner.KIND_IMAGE_V2, located(image_receipt(), self.ROOTS[0])))
        # Checkout paths with regular spaces are ordinary checkouts.
        for kind, record in self.both():
            spaced = [self.identity(kind, located(record, root)) for root in
                      ('/mnt/c/work/A B/my repo', '/mnt/e/c d/fork copy', 'C:/work/E F/repo')]
            self.assertEqual(len(set(spaced)), 1)
            self.assertEqual(spaced[0], self.identity(kind, located(record, self.ROOTS[0])))

    def test_codegen_executable_bound_by_source(self):
        root = self.ROOTS[0]
        base = self.identity(owner.KIND_IMAGE_V2, located(image_receipt(), root))
        self.assertEqual(self.identity(owner.KIND_IMAGE_V2, located(image_receipt(), root, 'rebuilt elsewhere')), base)
        changed = located(image_receipt(), root)
        changed['codegen_fp']['patch_sha256'] = changed['inputs'][f'{root}/{CODEGEN["patch"]}'] = digest('other patch')
        self.assertNotEqual(self.identity(owner.KIND_IMAGE_V2, changed), base)
        changed = located(image_receipt(), root)
        changed['codegen_fp']['base_revision'] = '0' * 40
        self.assertNotEqual(self.identity(owner.KIND_IMAGE_V2, changed), base)

    def test_semantic_changes_change_identity(self):
        root = self.ROOTS[1]
        for kind, record, mutate in (
                (owner.KIND_IMAGE_V2, image_receipt(), lambda r: r['inputs'].update({f'{root}/src/patches/music_gain.c': digest('x')})),
                (owner.KIND_IMAGE_V2, image_receipt(), lambda r: r['outputs'].update({'boot.c': digest('x')})),
                (owner.KIND_IMAGE_V2, image_receipt(), lambda r: r['outputs'].update({'boot.toml': digest('x')})),
                (owner.KIND_IMAGE_V2, image_receipt(), lambda r: r['objects']['music_gain']['compile_argv'].append('-O3')),
                (owner.KIND_IMAGE_V2, image_receipt(), lambda r: r['inputs'].update({f'{root}/src/other.c': digest('x')})),
                (owner.KIND_LINK_V2, link_record(), lambda r: r['generated'].update({'boot.c': digest('x')})),
                (owner.KIND_LINK_V2, link_record(), lambda r: r.update(image_sha256=digest('x')))):
            before = located(record, root)
            after = located(record, root)
            mutate(after)
            self.assertNotEqual(self.identity(kind, before), self.identity(kind, after))

    def test_root_refusals(self):
        root = self.ROOTS[0]
        for kind, record in self.both():
            missing = located(record, root)
            missing.pop('checkout_root')
            self.refuses(kind, missing)
            for bad in ('', 'repo', 'mnt/c/repo', '/', root + '/', root + '/.', '/mnt/c/work/./a/repo',
                        '/mnt/c/work/../a/repo', '/mnt/c//work/a/repo', '/mnt/c/work/a/<checkout>',
                        'C:\\work\\a\\repo', 'C:repo', '/mnt/c/work/a/my\trepo', '/mnt/c/work/a/my\nrepo',
                        '/mnt/c/work/a/\x7frepo', '/mnt/c/work/a/repo/..', 7):
                self.refuses(kind, dict(located(record, root), checkout_root=bad))

    def test_path_refusals(self):
        root = self.ROOTS[0]
        for kind, record in self.both():
            for mutate in (
                    # Unrelated host paths, in keys, values and compiler flags.
                    lambda r: r['inputs'].update({'/opt/host/tool': digest('tool')}),
                    lambda r: r.update(scope='built at C:\\work\\other'),
                    lambda r: r.update(scope='-I/usr/include'),
                    # Root lookalikes and embedded roots stay absolute and refuse.
                    lambda r: r['inputs'].update({f'{root}2/src/x.c': digest('x')}),
                    lambda r: r['inputs'].update({f'{root}-old/src/x.c': digest('x')}),
                    lambda r: r['inputs'].update({f'/opt{root}/src/x.c': digest('x')}),
                    # Escapes out of the checkout and dot or empty segments.
                    lambda r: r['inputs'].update({f'{root}/../outside.c': digest('x')}),
                    lambda r: r['inputs'].update({f'{root}/src/./x.c': digest('x')}),
                    lambda r: r['inputs'].update({f'{root}//x.c': digest('x')}),
                    lambda r: r.update(scope=f'copied from {root}/'),
                    # A pre-existing marker can never be confused with a relocated path.
                    lambda r: r['inputs'].update({'<checkout>/src/x.c': digest('x')}),
                    lambda r: r.update(scope='see <checkout>')):
                value = located(record, root)
                mutate(value)
                self.refuses(kind, value)
            other = located(record, '/mnt/c/work/other/repo')
            other['checkout_root'] = root
            self.refuses(kind, other)
        flag = located(image_receipt(), root)
        flag['objects']['music_gain']['compile_argv'].append('-I/usr/include')
        self.refuses(owner.KIND_IMAGE_V2, flag)

    def test_codegen_refusals(self):
        root = self.ROOTS[0]
        for mutate in (lambda r: r.pop('codegen_fp'),
                       lambda r: r['codegen_fp'].update(owner_sha256=digest('unrecorded')),
                       lambda r: r['codegen_fp'].update(base_revision='main'),
                       lambda r: r['codegen_fp'].update(executable='build/other/N64Recomp'),
                       lambda r: r['codegen_fp'].update(executable_sha256=digest('unrecorded')),
                       lambda r: r['codegen_fp'].update(executable='C:/tools/N64Recomp'),
                       lambda r: r['codegen_fp'].update(executable='../outside/N64Recomp'),
                       lambda r: r['codegen_fp'].update(executable=f'{root}/{CODEGEN["executable"]}'),
                       lambda r: r['codegen_fp'].update(patch='..\\patches\\codegen\\fp-condition-bit.patch'),
                       lambda r: r['codegen_fp'].update(driver='tools/../tools/baseline/codegen-fp/CMakeLists.txt'),
                       lambda r: r['codegen_fp'].pop('driver_sha256')):
            receipt = located(image_receipt(), root)
            mutate(receipt)
            self.refuses(owner.KIND_IMAGE_V2, receipt)

    def test_relocated_key_collision_refuses(self):
        # Two spellings of one recorded root location cannot be built without a marker or an escape, so the collision
        # guard is exercised directly through the private relocation with a deliberately broad pattern.
        pattern = owner.re.compile(r'(^)()(?:/a|/b)(?=/|$)')
        with self.assertRaises(owner.IdentityError):
            owner._relocated({'/a/x': 1, '/b/x': 2}, (pattern,), [], [])


class NativeAliasTest(unittest.TestCase):
    ROOT = '/mnt/c/work/a/repo'

    def identity(self, kind, value):
        return owner.identity(kind, encode(value))

    def refuses(self, kind, value):
        with self.assertRaises(owner.IdentityError):
            self.identity(kind, value)

    def test_native_paths_relocate_with_their_checkout(self):
        for kind, record in ((owner.KIND_IMAGE_V2, image_receipt()), (owner.KIND_LINK_V2, link_record())):
            base = self.identity(kind, located(record, self.ROOT))
            self.assertEqual(self.identity(kind, located(record, '/mnt/d/work/fork copy')), base)
            changed = located(record, self.ROOT)
            changed['native_argv'].append('-O2')
            self.assertNotEqual(self.identity(kind, changed), base)

    def test_native_root_refusals(self):
        root = self.ROOT
        for kind, record in ((owner.KIND_IMAGE_V2, image_receipt()), (owner.KIND_LINK_V2, link_record())):
            missing = located(record, root)
            missing.pop('checkout_native_root')
            self.refuses(kind, missing)
            for bad in ('D:\\work\\a\\repo', 'C:/work/a/repo', 'c:\\work\\a\\repo', 'C:\\work\\a\\repo\\',
                        'C:\\work\\a\\..\\a\\repo', 'C:\\work\\a\\repo2', 'C:\\work\\a', '\\\\wsl$\\Ubuntu\\repo',
                        'C:\\work\\a\\re|po', 'C:\\work\\a\\re\tpo', 7):
                self.refuses(kind, dict(located(record, root), checkout_native_root=bad))
            home = located(record, '/srv/work/fork')
            home['checkout_native_root'] = 'C:\\srv\\work\\fork'
            self.refuses(kind, home)

    def test_native_path_refusals(self):
        root, alias = self.ROOT, native(self.ROOT)
        for kind, record in ((owner.KIND_IMAGE_V2, image_receipt()), (owner.KIND_LINK_V2, link_record())):
            for path in (f'{alias}\\sub/../outside.h', f'{alias}\\sub\\../outside.h', f'{alias}2\\src\\x.c', f'D:{alias[2:]}\\src\\x.c', f'{alias}\\..\\outside.h',
                         f'{alias}\\\\x.c', f'{alias}\\.\\x.c', f'-I{alias}\\', '\\\\server\\share\\x.c',
                         'E:\\other\\x.c', f'-IC:\\work\\other\\repo\\x'):
                value = located(record, root)
                value['native_argv'].append(path)
                self.refuses(kind, value)


if __name__ == '__main__':
    unittest.main()
