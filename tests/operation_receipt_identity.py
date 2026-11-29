#!/usr/bin/env python3
'''Shared read-only semantic identity of the two fixture-consumed selected composition receipt envelopes.

Kinds (fixed and versioned; a different projection is a new version, never a silent change):
  camera-image-receipt/1    composition receipt.json, consumed by tests/prepare_music_gain_fixture.py
  model-unqualified-link/1  composition MODEL_UNQUALIFIED_LINK.json, consumed by tests/extract_overlay_callers_operation.py

identity = SHA256(DOMAIN, 0x00, kind, 0x00, canonical JSON of the projection); canonical JSON has sorted keys, ',' and
':' separators, ASCII escapes and no NaN/Infinity. The envelope must be strict UTF-8 JSON: one object, no duplicate
keys and no non-finite constants.

Projection: the whole recorded envelope except this fixed enumerated set of truthful execution telemetry and of fields
that hash such telemetry indirectly.
  camera-image-receipt/1    /link_codegen_reused (boolean, required) is excluded, and /compiled (boolean) of each
                            /objects/<role> record, of the required /backpack621_object and /lifecycle_object records,
                            and of exactly the IMAGE_ROLES records (bone, pair, silo, player, actor, leaf, lifecycle,
                            bk) of the required /shared_objects map and of the /actor_root_objects map (the producer
                            writes it only with the actor palette: absent otherwise, never null). Any other role-map
                            entry is kept exactly as recorded. /outputs, whose map hashes logs and the volatile RAW_BINDING.json
                            and MODEL_UNQUALIFIED_LINK.json, is replaced by /semantic_outputs: exactly the IMAGE_OUTPUTS
                            entries (the producer's bound semantic image products), all required.
  model-unqualified-link/1  /raw_binding_sha256 (the hash of RAW_BINDING.json, which carries producer compiled
                            telemetry) is excluded, and /compiled (boolean) of each LINK_OBJECTS record (required) and of
                            cutscene_object and retired_selected_shadow_owner/shadow_object (object or null).
Any other key named compiled or link_codegen_reused anywhere in a projection refuses with its JSON pointer: telemetry
is never stripped by name recursively, never frozen and never allowed to vary an identity silently.

Location-independent versions (the /1 kinds above keep their exact meaning):
  camera-image-receipt/2    the camera-image-receipt/1 projection of the envelope without its required /checkout_root
                            (one normalized absolute path: no dot, empty or marker segment, no backslash). In keys and
                            string values the root is replaced by <checkout> only where a recorded path begins (string
                            start, a separator or quote, or after a compiler flag such as -I) and ends at a separator or
                            the path's end; a lookalike or embedded root stays absolute. A pre-existing <checkout>
                            marker, a relocated path with a dot or empty segment, or a relocated key collision refuses,
                            and any absolute path left afterwards refuses with its JSON pointer, so nothing
                            location-bearing passes silently. The required /checkout_native_root is the same
                            checkout's Windows spelling for native tools (an upper-case drive path with backslashes)
                            and must equal the drive spelling of /checkout_root (/mnt/<drive>/... or a forward-slash
                            drive root); it is relocated at the same boundaries with its own separator, and a UNC or
                            other drive path stays absolute and refuses. The locally built corrected codegen executable is
                            bound by its source identity instead of its bytes (its RelWithDebInfo build embeds the
                            checkout path): /codegen_fp must record base_revision and the patch, owner and driver
                            digests, each equal to its recorded /inputs digest, and must name the executable recorded in
                            /inputs; that one inputs digest becomes the fixed marker built-from-codegen_fp-source and
                            /codegen_fp/executable_sha256 is excluded. The products it generated stay bound in
                            /semantic_outputs. No other input or output is omitted.
  model-unqualified-link/2  the model-unqualified-link/1 projection with the same /checkout_root relocation and refusal.
The producer writes its N64Recomp configuration (boot.toml) with paths relative to the composition directory, so that
product digest carries no location either.

Excluded fields stay in the full envelope as informational provenance. authenticate_current(), run by the selected WSL
admission where the recorded POSIX inputs are readable, authenticates the full current evidence: every recorded input
path and digest, every recorded output or generated digest against the composition directory, the image size and the
image/ELF digests, and the RAW_BINDING.json indirection.

Stdlib only. Nothing here writes, learns or binds a pin, or runs a subprocess. The overlay extractor executes exactly
its authenticated bytes and the music preparer exactly its read bytes.
'''
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

DOMAIN = b'tooie-selected-operation-receipt-identity'
KIND_IMAGE = 'camera-image-receipt/1'
KIND_LINK = 'model-unqualified-link/1'
KIND_IMAGE_V2 = 'camera-image-receipt/2'
KIND_LINK_V2 = 'model-unqualified-link/2'
KINDS = (KIND_IMAGE, KIND_LINK, KIND_IMAGE_V2, KIND_LINK_V2)
# Each location-independent kind and the /1 projection it relocates.
BASE_KINDS = {KIND_IMAGE_V2: KIND_IMAGE, KIND_LINK_V2: KIND_LINK}
# Each kind and its fixed composition envelope name.
ENVELOPES = ((KIND_IMAGE, 'receipt.json'), (KIND_LINK, 'MODEL_UNQUALIFIED_LINK.json'),
             (KIND_IMAGE_V2, 'receipt.json'), (KIND_LINK_V2, 'MODEL_UNQUALIFIED_LINK.json'))
CHECKOUT = '<checkout>'
# A recorded checkout root: an absolute POSIX path, or a drive path spelled with forward slashes (native test hosts).
# Segments may hold regular spaces; backslashes, marker brackets and control characters (tab, newline) are refused.
CHECKOUT_ROOT = re.compile(r'(?:/|[A-Za-z]:/)[^/\\<>\x00-\x1f\x7f]+(?:/[^/\\<>\x00-\x1f\x7f]+)*')
# The same checkout's Windows-native alias as the producer's native tools see it (wslpath -w): an upper-case drive path
# with backslash separators. Spaces are allowed; Windows-reserved characters and control characters are refused.
CHECKOUT_NATIVE_ROOT = re.compile(r'[A-Z]:(?:\\[^\\/<>:"|?*\x00-\x1f\x7f]+)+')
# Characters that end a path inside a recorded string (argv joins, lists, quotes).
PATH_END = '\\s"\';,)'
# An absolute POSIX, UNC or drive path (alone, after a separator or quote, or after a compiler flag such as -I), or a
# drive path after any non-letter.
ABSOLUTE_PATH = re.compile(r'(?:^|[\s=:;,"\'(])(?:-[A-Za-z]+)?(?:/[A-Za-z0-9_.~]|\\\\|[A-Za-z]:[\\/])'
                           r'|(?:^|[^A-Za-z])[A-Za-z]:[\\/]')
# The corrected codegen record's source identity: each named file's digest must equal its recorded input digest.
CODEGEN_SOURCES = (('patch', 'patch_sha256'), ('owner', 'owner_sha256'), ('driver', 'driver_sha256'))
CODEGEN_MARKER = 'built-from-codegen_fp-source'
DIGEST = re.compile('[0-9a-f]{64}')
EXECUTION_FLAGS = ('compiled', 'link_codegen_reused')
# The camera image producer's bound semantic products (prepare_camera_bridge.IMAGE_PRODUCTS, fixed here).
IMAGE_OUTPUTS = ('boot.elf', 'boot.c', 'boot.bin', 'funcs.h', 'recomp_overlays.inl', 'data.syms.toml', 'boot.toml',
                 'camera_identity_layout.h', 'render_bridge_layout.h', 'candidate_camera_lifecycle_ncpod_slice.inc',
                 'demo_timing_layout.h', 'shadow_projection_layout.h', 'pre_background_layout.h',
                 'cpu625_selection_layout.h', 'minimum_host_selection_layout.h', 'npc665_selection_layout.h',
                 'backpack621_selection_layout.h', 'trot_toggle_selection_layout.h', 'modern_fps_selection_layout.h',
                 'ckcopy_selection_layout.h', 'transition_selection_layout.h', 'menu_selection_layout.h',
                 'graphics_selection_layout.h', 'overlay_callers_selection_layout.h', 'model_selection_layout.h',
                 'flap_flip_selection_layout.h', 'secondary_selection_layout.h', 'bk_pipeline_selection_layout.h',
                 'camera_registry_data.hpp')
IMAGE_REQUIRED = ('scope', 'objects', 'inputs', 'outputs', 'image_bytes', 'link_codegen_reused', 'backpack621_object',
                  'lifecycle_object', 'shared_objects')
# The camera producer's unconditional single object records (b621_object, fresh_lifecycle).
IMAGE_RECORDS = ('backpack621_object', 'lifecycle_object')
# The producer's selected_shared role maps: shared_objects always; actor_root_objects only with the actor palette.
IMAGE_ROLE_MAPS = ('shared_objects', 'actor_root_objects')
IMAGE_ROLES = ('bone', 'pair', 'silo', 'player', 'actor', 'leaf', 'lifecycle', 'bk')
LINK_REQUIRED = ('scope', 'image_sha256', 'image_bytes', 'elf_sha256', 'inputs', 'generated', 'raw_binding_sha256',
                 'cutscene_object', 'retired_selected_shadow_owner')
LINK_SCOPE_PREFIX = 'MODEL_UNQUALIFIED '
LINK_OBJECTS = ('object', 'geometry_object', 'sort_object', 'cull_object', 'player_object', 'shadow_object',
                'overlay_callers_object', 'graphics_object')


class IdentityError(ValueError):
    pass


def _fail(message):
    raise IdentityError(message)


def _pairs(pairs):
    keys = [key for key, _ in pairs]
    if len(keys) != len(set(keys)):
        _fail('a JSON object repeats a key')
    return dict(pairs)


def _constant(name):
    _fail(f'JSON constant {name} is not allowed')


def parse(data, label='envelope'):
    if not isinstance(data, bytes):
        _fail(f'{label} must be bytes')
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError as error:
        _fail(f'{label} is not UTF-8: {error}')
    try:
        value = json.loads(text, object_pairs_hook=_pairs, parse_constant=_constant)
    except IdentityError:
        raise
    except ValueError as error:
        _fail(f'{label} is not JSON: {error}')
    if not isinstance(value, dict):
        _fail(f'{label} is not a JSON object')
    return value


def _pointer(parts):
    return ''.join('/' + str(part).replace('~', '~0').replace('/', '~1') for part in parts)


def _present(envelope, keys, label):
    missing = [key for key in keys if key not in envelope]
    if missing:
        _fail(f'{label} lacks the required ' + ', '.join(missing))


def _digest(value, label):
    if not isinstance(value, str) or not DIGEST.fullmatch(value):
        _fail(f'{label} is not a lowercase 64-digit SHA256')
    return value


def _digest_map(value, label):
    if not isinstance(value, dict) or not value:
        _fail(f'{label} must be a nonempty object of SHA256 digests')
    for key, digest in value.items():
        _digest(digest, f'{label}.{key}')
    return value


def _size(value, label):
    if type(value) is not int or value <= 0:
        _fail(f'{label} must be a positive integer')
    return value


def _record(value, label, optional=False):
    # One enumerated object record without its truthful compiled execution flag.
    if value is None and optional:
        return None
    if not isinstance(value, dict):
        _fail(f'{label} must be an object record')
    if 'compiled' in value and type(value['compiled']) is not bool:
        _fail(f'{label}.compiled must be a boolean execution flag')
    return {key: item for key, item in value.items() if key != 'compiled'}


def _role_map(value, label):
    # One enumerated selected_shared role map: exactly the IMAGE_ROLES records lose their compiled flag. Any other entry
    # is kept as recorded, so an execution flag it carries still refuses in the telemetry audit.
    if not isinstance(value, dict):
        _fail(f'{label} must be an object of role records')
    _present(value, IMAGE_ROLES, label)
    return {role: _record(item, f'{label}.{role}') if role in IMAGE_ROLES else item for role, item in value.items()}


def _telemetry(value, parts, found):
    if isinstance(value, dict):
        for key, item in value.items():
            if key in EXECUTION_FLAGS:
                found.append(_pointer(parts + [key]))
            _telemetry(item, parts + [key], found)
    elif isinstance(value, list):
        for index, item in enumerate(value):
            _telemetry(item, parts + [index], found)
    return found


def _image_projection(envelope, label):
    _present(envelope, IMAGE_REQUIRED, label)
    if not isinstance(envelope['scope'], str) or not envelope['scope']:
        _fail(f'{label} scope must be a nonempty string')
    _size(envelope['image_bytes'], f'{label} image_bytes')
    if type(envelope['link_codegen_reused']) is not bool:
        _fail(f'{label} link_codegen_reused must be a boolean execution flag')
    _digest_map(envelope['inputs'], f'{label} inputs')
    outputs = _digest_map(envelope['outputs'], f'{label} outputs')
    missing = [name for name in IMAGE_OUTPUTS if name not in outputs]
    if missing:
        _fail(f'{label} outputs lack the semantic image products ' + ', '.join(missing))
    objects = envelope['objects']
    if not isinstance(objects, dict) or not objects:
        _fail(f'{label} objects must be a nonempty object of object records')
    if 'semantic_outputs' in envelope:
        _fail(f'{label} already records a semantic_outputs field')
    projection = {key: item for key, item in envelope.items() if key not in ('link_codegen_reused', 'outputs')}
    projection['objects'] = {role: _record(record, f'{label} objects.{role}', optional=True)
                             for role, record in objects.items()}
    for name in IMAGE_RECORDS:
        projection[name] = _record(envelope[name], f'{label} {name}')
    for name in IMAGE_ROLE_MAPS:
        if name in envelope:
            projection[name] = _role_map(envelope[name], f'{label} {name}')
    projection['semantic_outputs'] = {name: outputs[name] for name in IMAGE_OUTPUTS}
    return projection


def _link_projection(envelope, label):
    _present(envelope, LINK_REQUIRED + LINK_OBJECTS, label)
    scope = envelope['scope']
    if not isinstance(scope, str) or not scope.startswith(LINK_SCOPE_PREFIX):
        _fail(f'{label} scope is not the MODEL_UNQUALIFIED selected-link record')
    for key in ('image_sha256', 'elf_sha256', 'raw_binding_sha256'):
        _digest(envelope[key], f'{label} {key}')
    _size(envelope['image_bytes'], f'{label} image_bytes')
    _digest_map(envelope['inputs'], f'{label} inputs')
    _digest_map(envelope['generated'], f'{label} generated')
    projection = {key: item for key, item in envelope.items() if key != 'raw_binding_sha256'}
    for name in LINK_OBJECTS:
        projection[name] = _record(envelope[name], f'{label} {name}')
    projection['cutscene_object'] = _record(envelope['cutscene_object'], f'{label} cutscene_object', optional=True)
    owner = envelope['retired_selected_shadow_owner']
    if not isinstance(owner, dict) or 'shadow_object' not in owner:
        _fail(f'{label} retired_selected_shadow_owner must record its shadow_object')
    projection['retired_selected_shadow_owner'] = dict(owner, shadow_object=_record(
        owner['shadow_object'], f'{label} retired_selected_shadow_owner.shadow_object', optional=True))
    return projection


def _checkout_root(envelope, label):
    # One normalized absolute root: no dot, empty or marker segment, no backslash and no trailing separator.
    root = envelope.get('checkout_root')
    if (not isinstance(root, str) or not CHECKOUT_ROOT.fullmatch(root)
            or any(part in ('.', '..') for part in root.split('/'))):
        _fail(f'{label} checkout_root must be one normalized absolute checkout path')
    return root


def _native_root(envelope, root, label):
    # The checkout's Windows-native alias must be exactly the drive spelling of checkout_root itself (a WSL mount
    # /mnt/<drive>/... or a forward-slash drive path), never another location.
    native = envelope.get('checkout_native_root')
    if (not isinstance(native, str) or not CHECKOUT_NATIVE_ROOT.fullmatch(native)
            or any(part in ('.', '..') for part in native.split('\\'))):
        _fail(f'{label} checkout_native_root must be one normalized Windows drive path')
    match = re.fullmatch('/mnt/([a-z])(/.+)', root) or re.fullmatch('([A-Za-z]):(/.+)', root)
    if not match or native != match[1].upper() + ':' + match[2].replace('/', '\\'):
        _fail(f'{label} checkout_native_root is not the Windows spelling of checkout_root')
    return native


def _relative_path(path, label):
    # A checkout-relative POSIX path that cannot escape the checkout or name another drive.
    if (not isinstance(path, str) or not path or '\\' in path or path.startswith('/')
            or re.match('[A-Za-z]:', path) or any(part in ('', '.', '..') for part in path.split('/'))):
        _fail(f'{label} is not a relative checkout path')
    return path


def _root_pattern(root, separator):
    # The root where a recorded path begins (string start, a separator or quote, or after a compiler flag) and ends at
    # its own separator or the path's end, so lookalike or embedded roots stay absolute.
    return re.compile(r'(^|[\s=:;,"\'(])(-[A-Za-z]+)?' + re.escape(root) +
                      '(?=' + re.escape(separator) + f'|$|[{PATH_END}])')


def _relocate_text(text, patterns, label):
    if CHECKOUT in text:
        _fail(f'{label} already contains the {CHECKOUT} marker')
    relocated = text
    for pattern in patterns:
        relocated = pattern.sub(lambda match: match[1] + (match[2] or '') + CHECKOUT, relocated)
    for start in [match.end() for match in re.finditer(re.escape(CHECKOUT), relocated)]:
        if start < len(relocated) and relocated[start] in '/\\':
            tail = re.match(f'[^{PATH_END}]*', relocated[start + 1:])[0]
            if any(part in ('', '.', '..') for part in re.split(r'[/\\]', tail)):
                _fail(f'{label} names a path that escapes the checkout: {relocated}')
    return relocated


def _relocated(value, patterns, parts, found):
    # A copy with the checkout root and its native alias replaced in every key and string value; remaining absolute
    # paths are collected.
    if isinstance(value, dict):
        relocated = {}
        for key, item in value.items():
            new_key = _relocate_text(key, patterns, _pointer(parts + [key]))
            if ABSOLUTE_PATH.search(new_key):
                found.append(_pointer(parts + [new_key]))
            if new_key in relocated:
                _fail(f'relocated key {_pointer(parts + [new_key])} collides')
            relocated[new_key] = _relocated(item, patterns, parts + [new_key], found)
        return relocated
    if isinstance(value, list):
        return [_relocated(item, patterns, parts + [index], found) for index, item in enumerate(value)]
    if isinstance(value, str):
        text = _relocate_text(value, patterns, _pointer(parts))
        if ABSOLUTE_PATH.search(text):
            found.append(_pointer(parts))
        return text
    return value


def _codegen_source_identity(projection, label):
    # Replace the location-bearing corrected codegen executable digest by its recorded source identity: the lock
    # revision and the patch, owner and driver digests, each equal to its recorded input. authenticate_current still
    # rehashes the executable itself against the envelope's recorded digest.
    record = projection.get('codegen_fp')
    if not isinstance(record, dict):
        _fail(f'{label} lacks the codegen_fp record')
    revision = record.get('base_revision')
    if not isinstance(revision, str) or not re.fullmatch('[0-9a-f]{40}', revision):
        _fail(f'{label} codegen_fp.base_revision is not a 40-digit revision')
    inputs = projection['inputs']
    for name, field in CODEGEN_SOURCES:
        path = _relative_path(record.get(name), f'{label} codegen_fp.{name}')
        if inputs.get(f'{CHECKOUT}/{path}') != _digest(record.get(field), f'{label} codegen_fp.{field}'):
            _fail(f'{label} codegen_fp.{field} is not the recorded input digest of {path}')
    key = f"{CHECKOUT}/{_relative_path(record.get('executable'), f'{label} codegen_fp.executable')}"
    if inputs.get(key) != _digest(record.get('executable_sha256'), f'{label} codegen_fp.executable_sha256'):
        _fail(f'{label} codegen_fp executable is not the recorded input {key}')
    inputs[key] = CODEGEN_MARKER
    del record['executable_sha256']


def _base_projection(kind, envelope, label):
    if kind == KIND_IMAGE:
        return _image_projection(envelope, label)
    if kind == KIND_LINK:
        return _link_projection(envelope, label)
    _fail(f'unknown receipt identity kind {kind!r}')


def project(kind, envelope, label='envelope'):
    if kind in BASE_KINDS:
        root = _checkout_root(envelope, label)
        patterns = (_root_pattern(root, '/'), _root_pattern(_native_root(envelope, root, label), '\\'))
        found = []
        projection = _relocated(_base_projection(BASE_KINDS[kind], {key: item for key, item in envelope.items()
                                                                    if key not in ('checkout_root', 'checkout_native_root')},
                                                 label), patterns, [], found)
        if found:
            _fail(f'{label} keeps absolute paths outside checkout_root at ' + ', '.join(found) +
                  '; root must review the projection')
        if kind == KIND_IMAGE_V2:
            _codegen_source_identity(projection, label)
    else:
        projection = _base_projection(kind, envelope, label)
    found = _telemetry(projection, [], [])
    if found:
        _fail(f'{label} records execution telemetry outside the enumerated {kind} projection at ' + ', '.join(found) +
              '; root must review the projection')
    return projection


def canonical(projection):
    try:
        text = json.dumps(projection, sort_keys=True, separators=(',', ':'), ensure_ascii=True, allow_nan=False)
    except ValueError as error:
        _fail(f'projection has no canonical JSON encoding: {error}')
    return text.encode('ascii')


def identity_of(kind, envelope, label='envelope'):
    payload = DOMAIN + b'\x00' + kind.encode('ascii') + b'\x00' + canonical(project(kind, envelope, label))
    return hashlib.sha256(payload).hexdigest()


def identity(kind, data, label='envelope'):
    return identity_of(kind, parse(data, label), label)


def _current(path, digest, label):
    path = Path(path)
    if not path.is_absolute():
        _fail(f'{label} {path} is not an absolute path')
    if not path.is_file():
        _fail(f'{label} {path} is missing')
    actual = hashlib.sha256(path.read_bytes()).hexdigest()
    if actual != digest:
        _fail(f'{label} {path} is {actual}, not the recorded {digest}; the envelope is stale or the file altered')


def _composition_file(composition, name, label):
    if not isinstance(name, str) or name in ('', '.', '..') or Path(name).name != name:
        _fail(f'{label} {name!r} is not a composition file name')
    return composition / name


def authenticate_current(kind, path, composition):
    # Full current evidence of one composition envelope; returns its identity and its envelope digest (provenance).
    path, composition = Path(path), Path(composition)
    if path.parent != composition or path.name != dict(ENVELOPES).get(kind):
        _fail(f'{path} is not the {kind} envelope of {composition}')
    data = path.read_bytes()
    envelope = parse(data, path.name)
    result = identity_of(kind, envelope, path.name)
    for recorded, digest in envelope['inputs'].items():
        _current(recorded, digest, f'{path.name} recorded input')
    image = composition / 'boot.bin'
    if not image.is_file() or envelope['image_bytes'] != image.stat().st_size:
        _fail(f'{path.name} image_bytes differs from the current {image}')
    if BASE_KINDS.get(kind, kind) == KIND_IMAGE:
        for name, digest in envelope['outputs'].items():
            _current(_composition_file(composition, name, f'{path.name} output'), digest, f'{path.name} recorded output')
    else:
        for name, digest in envelope['generated'].items():
            _current(_composition_file(composition, name, f'{path.name} generated'), digest, f'{path.name} generated')
        _current(image, envelope['image_sha256'], f'{path.name} image')
        _current(composition / 'boot.elf', envelope['elf_sha256'], f'{path.name} ELF')
        _current(composition / 'RAW_BINDING.json', envelope['raw_binding_sha256'],
                 f'{path.name} RAW_BINDING indirection')
    return dict(kind=kind, identity=result, envelope_sha256=hashlib.sha256(data).hexdigest())


def main(argv=None):
    parser = argparse.ArgumentParser(description='Read-only semantic identity of a selected operation receipt envelope.')
    commands = parser.add_subparsers(dest='command', required=True)
    pure = commands.add_parser('identity', help='identity of one envelope; reads nothing else')
    pure.add_argument('--kind', choices=KINDS, required=True)
    pure.add_argument('envelope', type=Path)
    full = commands.add_parser('authenticate', help='full current evidence plus identity (run where inputs are readable)')
    full.add_argument('--kind', choices=KINDS, required=True)
    full.add_argument('--composition', type=Path, required=True)
    full.add_argument('envelope', type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == 'identity':
            result = dict(kind=args.kind, identity=identity(args.kind, args.envelope.read_bytes(), args.envelope.name))
        else:
            result = authenticate_current(args.kind, args.envelope, args.composition)
    except (OSError, ValueError) as error:
        print(f'operation_receipt_identity: refused: {error}', file=sys.stderr)
        return 1
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == '__main__':
    sys.exit(main())
