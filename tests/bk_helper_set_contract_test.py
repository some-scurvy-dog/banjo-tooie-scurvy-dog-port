#!/usr/bin/env python3
"""L01/L02 source contract: one BK helper set across the guest, the preparers, the native asserts, CMake
and the fixture extractor; and no native thunk carrier, hook row or installer still deciding the moved game policy. The transition role is
paid directly by the guest transition draw (patches/transition_patches.c); the guest frame operation
(patches/graphics_patches.c) commits branch, menu and transition state at actual submission, and no native
A7840 submit transport remains.

Source facts only. The image gates and BaselineBkPolicyTest (translated helpers vs the former native
decisions) prove behaviour. The cull/LOD and player model checks read the guest patches/model_cull_lod.c and
patches/player_model_patches.c sources only: they execute no owner and replace no whole-operation test.

    python -I tests/bk_helper_set_contract_test.py <repo>
"""
import argparse
import ast
import importlib.util
import re
import sys
from pathlib import Path

GUEST = 'patches/silo'
# DELIBERATE OWNER-COUNT TRIPWIRE (L06a, accepted by Sol; kept by P3c). This is the one place the BK helper count is stated.
# The helper set itself is never restated: prepare_silo_bridge.BK_HELPERS is derived from the BK_HELPER definitions in the
# guest source, and this test compares that derivation, its own expansion of the same source, the generated count and every
# consumer against it. Adding, removing or renaming a helper is reviewed here, once, by changing this number.
BK_HELPER_OWNER_COUNT = 45
POLICY = ['tooie_bk_lod_distance', 'tooie_bk_player_lod_distance', 'tooie_bk_player_lod_tier',
          'tooie_bk_bbox_visible', 'tooie_bk_billboard_entry', 'tooie_bk_sort_onesided',
          'tooie_bk_branch_submitted', 'tooie_bk_transition_role_begin', 'tooie_bk_transition_role_end']
# Model: retired native DE498/origin transports and F4 per-root collector symbols (source facts only).
RETIRED_PIPELINE_TRANSPORTS = ['baseline_bk_origin_', 'baseline_bk_de498_entry', 'baseline_bk_root_begin',
                               'baseline_bk_root_end', 'tooie_bk_root_begin', 'tooie_bk_root_end', 'world_producer_',
                               'de498_entry', 'BkRoots', 'evidence_roots', 'bk_root_before', 'bk_root_after',
                               'camera_clone_de498_args', 'issue_evidence_guest.hpp']
RETIRED_GRAPH_TRANSPORTS = ['baseline_bk_skin_segment', 'baseline_bk_skin_capture', 'baseline_bk_root_join',
                            'tooie_bk_skin_segment', 'tooie_bk_skin_capture', 'tooie_bk_root_join', 'skin_capture',
                            'evidence_roots', 'bk_root_join', 'camera_clone_de498_args']
RETIRED_COLLECTOR = ['WorldProducerWitness', 'world_producer_', 'De498Entry', 'inline void de498_entry(',
                     'de498_caller_join', 'BkRoots', 'bk_root_before', 'bk_root_after', 'bk_flush']
# Model geometry: the seven former graph wrappers and their six guest declarations retired with the thirteen graph rows
# (the guest model_geometry.c owners call the helpers directly).
RETIRED_GRAPH_WRAPPERS = ['baseline_bk_billboard_entry', 'baseline_bk_billboard_begin', 'baseline_bk_billboard_end',
                          'baseline_bk_selector_begin', 'baseline_bk_selector_single', 'baseline_bk_selector_mask',
                          'baseline_bk_selector_end']
RETIRED_GRAPH_DECLARATIONS = ['tooie_bk_billboard_entry', 'tooie_bk_handler_begin', 'tooie_bk_handler_end',
                              'tooie_bk_selector_begin', 'tooie_bk_selector_child', 'tooie_bk_selector_end']
# bk_graph_hooks.RETIRED_HOOKS as (original, former wrapper): the four DE498 rows, then the thirteen graph rows.
RETIRED_GRAPH_HOOK_ROWS = ([('func_800DE498', n) for n in ('baseline_bk_skin_segment', 'baseline_bk_skin_capture_a',
                                                            'baseline_bk_skin_capture_b', 'baseline_bk_root_join')]
                           + [(f, n) for f in ('func_800DC634', 'func_800DC740', 'func_800DC84C')
                              for n in RETIRED_GRAPH_WRAPPERS[:3]]
                           + [('func_800DD56C', n) for n in RETIRED_GRAPH_WRAPPERS[3:]])
# E37 cull/LOD: the eight guest owners (patches/model_cull_lod.c) keep every original predicate/distance call, then call the
# two retained shared helpers directly: five bbox-helper sites for the six retired predicate rows (func_800DDDC4's two
# equivalent routes share one tail) and one LOD-helper site per LOD owner. The native bbox/LOD transport (both wrappers, the
# native tooie_bk_lod_distance declaration, the dead lod_word utility and bk_graph_thunks.hpp) is retired.
CULL_GUEST = 'patches/model_cull_lod.c'
CULL_OWNERS = {'func_800DD214': ('func_800EEB40', 'tooie_bk_lod_distance'),
               'func_800DD2E8': ('func_800EEB40', 'tooie_bk_lod_distance'),
               'func_800DD37C': ('func_800EEB40', 'tooie_bk_lod_distance'),
               'func_800DDC28': ('func_800E3D0C', 'tooie_bk_bbox_visible'),
               'func_800DDD14': ('func_800E3D0C', 'tooie_bk_bbox_visible'),
               'func_800DDDC4': ('func_800E3E8C', 'tooie_bk_bbox_visible'),
               'func_800DDF14': ('func_800E3E8C', 'tooie_bk_bbox_visible'),
               'func_800DDFA0': ('func_800E3E8C', 'tooie_bk_bbox_visible')}
RETIRED_CULL_FILES = ['bk_graph_thunks.hpp']
RETIRED_CULL_WRAPPERS = ['baseline_bk_bbox_visible', 'baseline_bk_lod_distance']
# Native carriers keep neither wrapper, the dead lod_word utility nor an include of the deleted header. A native
# declaration of a retired cull/LOD guest entry takes uint8_t* rdram first; the guest owners' no-argument calls never match.
RETIRED_CULL_DECLARATION = r'\btooie_bk_(?:bbox_visible|lod_distance)\s*\(\s*uint8_t\s*\*'
RETIRED_CULL_TRANSPORTS = RETIRED_CULL_WRAPPERS + ['inline bool lod_word(',
                                                   'bk_graph_thunks.hpp']
# bk_pipeline_hooks.RETIRED_CULL_HOOKS: the six predicate rows, then the three graph-LOD rows.
RETIRED_CULL_HOOK_ROWS = ([(f, pc, 'baseline_bk_bbox_visible') for f, pc in (
                              ('func_800DDC28', 0x800DDCEC), ('func_800DDD14', 0x800DDD98), ('func_800DDDC4', 0x800DDE38),
                              ('func_800DDDC4', 0x800DDEE0), ('func_800DDF14', 0x800DDF6C), ('func_800DDFA0', 0x800DE008))]
                          + [(f, pc, 'baseline_bk_lod_distance') for f, pc in (
                              ('func_800DD214', 0x800DD294), ('func_800DD2E8', 0x800DD328), ('func_800DD37C', 0x800DD3BC))])
# Player model: the six guest owners (patches/player_model_patches.c) replace the four player resource-tier rows and the two
# sequential attachment rows and call the four existing shared guest helpers lexically. The native player-tier/attachment
# thunk carriers and the attachment installer are retired; bk_pipeline_hooks.py keeps only retirement history.
PLAYER_GUEST = 'patches/player_model_patches.c'
PLAYER_LAYOUT = 'patches/player_model_layout.h'
# Each owner in its exact object order, with the shared helpers it calls at its one former seam, in source order.
PLAYER_OWNERS = {'func_80093F30': [],
                 'func_800941C8': [],
                 'func_80093FD4': ['tooie_bk_player_lod_tier'],
                 'func_800942D0': [],
                 'func_80094070': ['tooie_bk_player_lod_distance'],
                 'func_80092444': ['tooie_bk_attachment_begin', 'tooie_bk_attachment_end']}
PLAYER_HELPERS = ['tooie_bk_player_lod_tier', 'tooie_bk_player_lod_distance', 'tooie_bk_attachment_begin',
                  'tooie_bk_attachment_end']
# bk_pipeline_hooks.RETIRED_PLAYER_HOOKS and RETIRED_ATTACHMENT_HOOKS: frozen history, never installed.
RETIRED_PLAYER_HOOK_ROWS = [('func_80094070', 0x800940B8, 'baseline_bk_player_lod_distance'),
                            ('func_80093FD4', 0x80094038, 'baseline_bk_player_lod_initial_begin'),
                            ('func_80093F30', 0x80093F30, 'baseline_bk_player_lod_initial'),
                            ('func_80093FD4', 0x80094040, 'baseline_bk_player_lod_initial_end')]
RETIRED_ATTACHMENT_HOOK_ROWS = [('func_80092444', 0x80092710, 'baseline_bk_attachment_begin'),
                                ('func_80092444', 0x80092718, 'baseline_bk_attachment_end')]
RETIRED_PLAYER_FILES = ['bk_pipeline_thunks.hpp', 'bk_attach_thunks.hpp', 'bk_attach_hooks.py']
RETIRED_PLAYER_TRANSPORTS = ([name for _, _, name in RETIRED_PLAYER_HOOK_ROWS + RETIRED_ATTACHMENT_HOOK_ROWS]
                             + ['bk_pipeline_thunks.hpp', 'bk_attach_thunks.hpp'])
# A native declaration of a player/attachment guest entry takes uint8_t* rdram first; the guest owners' calls never match.
RETIRED_PLAYER_DECLARATION = r'\btooie_bk_(?:player_lod_\w+|attachment_\w+)\s*\(\s*uint8_t\s*\*'
# The retired active row API of the hook modules: no row list, installer or inverse remains in bk_pipeline_hooks.py.
ACTIVE_HOOK_API = ['HOOKS', 'add_hooks', 'strip_and_verify', 'strip_calls']
# Shadow producer: the nine guest owners (patches/shadow_producer.c) replace the twelve BK producer/light rows and, in the
# BK selection, the four compositor transports, and call the existing BK shadow and compositor helpers lexically. The
# native BK shadow thunk header, its ten BK wrappers and four native helper declarations are retired;
# bk_shadow_attach_hooks.py keeps only retirement history. The four compositor and three observer wrappers remain non-BK
# implementations, so their text is not banned here; the selected native guard and raw proof belong to the root build.
SHADOW_GUEST = 'patches/shadow_producer.c'
SHADOW_BK_HELPERS = ['tooie_bk_shadow_route', 'tooie_bk_shadow_light_event', 'tooie_bk_shadow_begin',
                     'tooie_bk_shadow_end']
SHADOW_COMPOSITOR_HELPERS = ['tooie_shadow_rectangle_args', 'tooie_shadow_mode_begin', 'tooie_shadow_mode_end',
                             'tooie_shadow_complete']
# bk_shadow_attach_hooks.RETIRED_HOOKS: the twelve BK producer/light rows, then the four compositor transports.
RETIRED_SHADOW_HOOK_ROWS = [('func_800A6B24', 0x800A6CF0, 'baseline_bk_shadow_route_local'),
                            ('func_800A6B24', 0x800A6D60, 'baseline_bk_shadow_route_fallback'),
                            ('func_800A6250', 0x800A6664, 'baseline_bk_shadow_body_begin'),
                            ('func_800A6250', 0x800A666C, 'baseline_bk_shadow_body_end'),
                            ('func_800A6250', 0x800A66BC, 'baseline_bk_shadow_attachment_begin'),
                            ('func_800A6250', 0x800A66C4, 'baseline_bk_shadow_attachment_end'),
                            ('func_800A5DB0', 0x800A5EA8, 'baseline_bk_shadow_blob_begin'),
                            ('func_800A5DB0', 0x800A5EB0, 'baseline_bk_shadow_blob_end'),
                            ('func_800C8A98', 0x800C8B78, 'baseline_bk_shadow_light_born'),
                            ('func_800C90AC', 0x800C90AC, 'baseline_bk_shadow_light_reset'),
                            ('func_800C90D0', 0x800C90D0, 'baseline_bk_shadow_light_reset'),
                            ('func_800C90F4', 0x800C90F4, 'baseline_bk_shadow_light_reset'),
                            ('func_800A6250', 0x800A69D4, 'baseline_shadow_fullframe'),
                            ('func_800A6250', 0x800A69DC, 'baseline_shadow_complete'),
                            ('func_800A5EC4', 0x800A5F84, 'baseline_shadow_mode_begin'),
                            ('func_800A5EC4', 0x800A6180, 'baseline_shadow_mode_end')]
RETIRED_SHADOW_FILES = ['bk_shadow_attach_thunks.hpp']
RETIRED_SHADOW_WRAPPERS = list(dict.fromkeys(name for _, _, name in RETIRED_SHADOW_HOOK_ROWS[:12]))
# A native declaration of a BK shadow guest entry takes uint8_t* rdram first; the guest owners' calls never match.
RETIRED_SHADOW_DECLARATION = r'\btooie_bk_shadow_(?:route|light_event|begin|end)\s*\(\s*uint8_t\s*\*'
# Retired native menu policy owners (D moved them to guest owners): they must stay absent from tools/baseline.
RETIRED = ['bk_menu_thunks.hpp', 'bk_menu_sprite_thunks.hpp', 'bk_menu_text_thunks.hpp', 'menu_scope.hpp',
           'ui_scope.hpp', 'menu_text.hpp', 'bk_menu_hooks.py']
# Model sort: the three guest owners (patches/model_sort.c) call the retained shared helpers directly. The native sort
# transport (three baseline_bk_sort_* wrappers, their two native helper declarations, the pending reversed-SP record and
# both files) is retired and must stay absent.
SORT_GUEST = 'patches/model_sort.c'
SORT_OWNERS = ['func_800DC958', 'func_800DCB58', 'func_800DCD10']
SORT_HELPERS = ['tooie_bk_sort_onesided', 'tooie_bk_sort_children']
RETIRED_SORT_FILES = ['bk_sort_thunks.hpp', 'bk_sort_hooks.py']
RETIRED_SORT_TRANSPORTS = ['baseline_bk_sort_onesided', 'baseline_bk_sort_reversed', 'baseline_bk_sort_children',
                           'sort_reversed_sp', 'bk_sort_thunks.hpp', 'bk_sort_hooks']
# Retained native carriers (the player-tier and attachment thunk carriers are retired with the player owners).
NATIVE_CARRIERS = ['adapters.cpp', 'adapters.h', 'camera_thunks.hpp']
# Guest transition owner (source context; it calls the role helpers itself and defines the submit entry).
TRANSITION_GUEST = 'patches/transition_patches.c'
# Guest A7840/A73F4 frame operation (E), once root integrates the staged guest result.
GRAPHICS_GUEST = 'patches/graphics_patches.c'
# Guest menu owner (source context; it defines the no-argument submit entry).
MENU_GUEST = 'patches/menu_patches.c'


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


def module_list(path, name):
    """A module-level list built only from `name = [...]` and `name += [...]` literals."""
    values = []
    for node in ast.parse(path.read_text(encoding='utf-8')).body:
        if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == name for t in node.targets):
            values = list(ast.literal_eval(node.value))
        elif isinstance(node, ast.AugAssign) and isinstance(node.target, ast.Name) and node.target.id == name:
            values += list(ast.literal_eval(node.value))
    return values


def expanded(path):
    """A guest source with its local bk_*.inc includes expanded in place."""
    return re.sub(r'^#include "(bk_\w+\.inc)"$', lambda m: expanded(path.parent / m.group(1)),
                  path.read_text(encoding='utf-8'), flags=re.M)


def derived_owner_helpers(repo):
    """The owner's derived BK_HELPERS: prepare_silo_bridge.bk_helper_definitions, executed from its exact source (the module
    itself needs the codegen packages). BK_HELPERS must be assigned once, from that call, with no list literal or addition."""
    tools = repo / 'tools/baseline'
    path = tools / 'prepare_silo_bridge.py'
    tree = ast.parse(path.read_text(encoding='utf-8'))
    functions = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == 'bk_helper_definitions']
    assigns = [n for n in tree.body if isinstance(n, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'BK_HELPERS' for t in n.targets)]
    augments = [n for n in tree.body if isinstance(n, ast.AugAssign) and isinstance(n.target, ast.Name) and n.target.id == 'BK_HELPERS']
    need(len(functions) == 1 and len(assigns) == 1 and not augments and isinstance(assigns[0].value, ast.Call) and
         isinstance(assigns[0].value.func, ast.Name) and assigns[0].value.func.id == 'bk_helper_definitions',
         'prepare_silo_bridge.BK_HELPERS is assigned once from bk_helper_definitions, with no list literal or addition')
    spec = importlib.util.spec_from_file_location('guest_build_inputs_under_test', tools / 'guest_build_inputs.py')
    inputs = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = inputs
    spec.loader.exec_module(inputs)
    namespace = {'re': re, 'Path': Path, 'guest_build_inputs': inputs}
    exec(compile(ast.Module([functions[0]], []), str(path), 'exec'), namespace)
    return namespace['bk_helper_definitions'](repo)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    repo = parser.parse_args().repo.resolve()
    tools = repo / 'tools/baseline'
    text = lambda p: p.read_text(encoding='utf-8')

    # P3c: the helper set is derived, never restated. The guest's BK_HELPER definitions are the one declaration. The owner
    # (executed here from its exact source) and this test's own expansion of the same source must agree, and every consumer
    # is compared against that list.
    expansion = expanded(repo / GUEST / 'bk_pipeline.c')
    defined = re.findall(r'^BK_HELPER\s+\w+\s+(tooie_bk_\w+)\s*\(', expansion, re.M)
    need(len(re.findall(r'^BK_HELPER\b', expansion, re.M)) == len(defined), 'every BK_HELPER definition is one tooie_bk_ function')
    helpers = derived_owner_helpers(repo)
    need(helpers == defined, 'the owner derivation equals the guest definition order')
    need(len(helpers) == len(set(helpers)) == BK_HELPER_OWNER_COUNT,
         'BK_HELPER_OWNER_COUNT (the one deliberate owner-count tripwire): %d helpers derived' % len(helpers))
    # The L01/L02 classification: the native-seam policy helpers are one run of the set, followed only by the option-box text
    # helpers (the last definitions), whichever count the set has.
    text_helpers = [name for name in helpers if name.startswith('tooie_bk_text_')]
    start = helpers.index(POLICY[0])
    need(text_helpers and helpers[start:start + len(POLICY)] == POLICY and helpers[start + len(POLICY):] == text_helpers,
         'BK_HELPERS: the policy helpers, then the option-box text helpers last')

    # L06a: only this test states the count; every consumer takes it from the derivation or the generated registry table
    # (tests/baseline_registry_counts_test.py checks that none restates it).
    need(not re.search(r'TOOIE_BK_HELPERS\s*==\s*\d', text(repo / 'tests/baseline_bk_policy_test.cpp')),
         'baseline_bk_policy_test.cpp restates the BK helper count')
    need(not re.search(r'len\(BK_HELPERS\)\s*==', text(tools / 'prepare_silo_bridge.py')),
         'prepare_silo_bridge.py restates the BK helper count')

    allowed = None
    for node in ast.parse(text(repo / 'tests/extract_heap_realloc.py')).body:
        if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'DEFAULT_ALLOWED' for t in node.targets):
            allowed = set(ast.literal_eval(node.value))
    # extract_heap_realloc.py is a pinned library (its digest is bound by the operation extractors and bindings), so its
    # whitelist stays literal; the BK names in it must be exactly the derived set.
    need(allowed is not None and {name for name in allowed if name.startswith('tooie_bk_')} == set(helpers),
         'the fixture extractor admits exactly the BK helpers')

    # Player model: the native player-tier/attachment thunk carriers and the attachment installer retired with the four
    # player and two attachment rows; the guest player owners call the shared helpers themselves.
    for name in RETIRED_PLAYER_FILES:
        present = (tools / name).exists() or (tools / name).is_symlink()
        need(not present, 'retired native player/attachment transport %s is still present' % name)
    for name in RETIRED:
        need(not (tools / name).exists() and not (tools / name).is_symlink(),
             'retired native menu owner %s is still present' % name)
    # Model: DE498 belongs to the guest model operation and the player owners own the former player/attachment rows.
    # bk_pipeline_hooks.py keeps retirement history only: no active row list, installer or inverse remains. The native
    # per-root collector stays retired, and the original DE498 frame reader serves non-BK only.
    # Source facts only; no runtime or rendering claim.
    pipeline_hooks = tools / 'bk_pipeline_hooks.py'
    retired = module_list(pipeline_hooks, 'RETIRED_HOOKS')
    pipeline_api = set()
    for node in ast.parse(text(pipeline_hooks)).body:
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            pipeline_api.add(node.name)
        elif isinstance(node, ast.Assign):
            pipeline_api.update(target.id for target in node.targets if isinstance(target, ast.Name))
    active_api = sorted(pipeline_api & set(ACTIVE_HOOK_API))
    need(not active_api, 'bk_pipeline_hooks.py still exposes the active row API %s' % active_api)
    need(any(row[0] == 'func_800DE498' for row in retired), 'bk_pipeline_hooks.py keeps the retired DE498 rows')
    # Model geometry: the guest model_geometry.c owners replaced every graph row; bk_graph_hooks keeps exact history only.
    graph_rows, graph_retired = module_list(tools / 'bk_graph_hooks.py', 'HOOKS'), module_list(tools / 'bk_graph_hooks.py', 'RETIRED_HOOKS')
    need(graph_rows == [], 'bk_graph_hooks.py still installs an active graph row')
    need([(row[0], row[2]) for row in graph_retired] == RETIRED_GRAPH_HOOK_ROWS,
         'bk_graph_hooks.py must retire exactly the four DE498 rows and the thirteen billboard/selector rows')
    adapters = text(repo / 'src/game/adapters.h')
    for former in RETIRED_GRAPH_WRAPPERS:
        need(former not in adapters, 'adapters.h still declares the retired graph wrapper %r' % former)
    evidence = text(repo / 'src/game/issue_evidence_guest.hpp')
    for former in RETIRED_COLLECTOR:
        need(former not in evidence, 'issue_evidence_guest.hpp still contains the retired collector %r' % former)
    for name in ('camera_thunks.hpp', 'adapters.h'):
        need('baseline_shadow_de498' not in text(repo / 'src/game' / name), '%s still carries the selected BK DEFB0 transport' % name)
        need('camera_clone_de498_args' not in text(repo / 'src/game' / name),
             '%s still carries the retired non-BK DE498 frame reader' % name)
    # Transition owner boundary (source facts only): the guest draw calls the role helpers directly and
    # defines the submit entry.
    guest = text(repo / TRANSITION_GUEST)
    need(re.search(r'=\s*tooie_bk_transition_role_begin\(', guest) and
         re.search(r'^\s*tooie_bk_transition_role_end\(\s*\w+\s*\);', guest, re.M),
         '%s calls tooie_bk_transition_role_begin/end directly' % TRANSITION_GUEST)
    need(re.search(r'^void tooie_transition_submit_current\(void\)\s*\{', guest, re.M),
         '%s defines tooie_transition_submit_current' % TRANSITION_GUEST)
    need(re.search(r'^MENU_PATCH_HELPER void tooie_menu_submit_current\(void\)\s*\{', text(repo / MENU_GUEST), re.M),
         '%s defines the no-argument guest tooie_menu_submit_current' % MENU_GUEST)
    # E submission owner (source facts only): in the guest A7840, on its actual-submit branch, the PARSED arm
    # precedes the branch, menu and transition commits, which run in that order directly before func_8001A270.
    # Each is exactly one statement of that operation.
    graphics = text(repo / GRAPHICS_GUEST)
    frame_op = re.search(r'^RECOMP_FORCE_PATCH void func_800A7840\(s32 \w+\)\s*\{(.*?)^\}', graphics, re.S | re.M)
    need(frame_op, '%s defines the guest func_800A7840 frame operation' % GRAPHICS_GUEST)
    frame_op = frame_op.group(1)
    for call in ('osExQueueDisplaylistEvent', 'tooie_bk_branch_submitted',
                 'tooie_menu_submit_current', 'tooie_transition_submit_current', 'func_8001A270'):
        need(len(re.findall(r'^\s*' + call + r'\(', frame_op, re.M)) == 1, '%s calls %s once' % (GRAPHICS_GUEST, call))
    gap = r'(?:\s|//[^\n]*|/\*.*?\*/)*'
    order = (r'osExQueueDisplaylistEvent\(.*?' +
             r'tooie_bk_branch_submitted\(\s*\);' + gap + r'tooie_menu_submit_current\(\s*\);' + gap +
             r'tooie_transition_submit_current\(\s*\);' + gap + r'func_8001A270\(')
    need(re.search(order, frame_op, re.S),
         '%s arms the submission, then commits branch, menu and transition before func_8001A270'
         % GRAPHICS_GUEST)
    # Model sort (source facts only): each guest owner calls the retained shared helpers directly. The one-sided advance
    # runs once, before the one stable-construction join that ends every path (no early return), and the owner keeps its
    # two one-sided child calls. The native sort transport stays retired. Neither the helper-only BaselineBkPolicyTest
    # cases nor this source check executes a whole sort.
    for helper in SORT_HELPERS:
        need(helper in helpers, 'BK_HELPERS retains the shared sort helper %s' % helper)
    sort_source = text(repo / SORT_GUEST)
    for owner in SORT_OWNERS:
        found = re.search(r'^TOOIE_SORT_OWNER void %s\(SiloBuffers \*buffers, void \*node\)\s*\{(.*?)^\}' % owner,
                          sort_source, re.S | re.M)
        need(found, '%s defines the guest sort owner %s' % (SORT_GUEST, owner))
        body = found.group(1)
        onesided = re.findall(r'^\s*tooie_bk_sort_onesided\(\(u32\)node\);', body, re.M)
        children = re.findall(r'^\s*tooie_bk_sort_children\(\(u32\)buffers, \(u32\)node, reversed\);', body, re.M)
        need(len(onesided) == 1 and len(children) == 1, '%s calls each shared sort helper once' % owner)
        need(body.index('tooie_bk_sort_onesided(') < body.index('tooie_bk_sort_children(')
             and body.rstrip().endswith('tooie_bk_sort_children((u32)buffers, (u32)node, reversed);')
             and not re.search(r'\breturn\b', body), '%s ends every path at the one stable-construction join' % owner)
        need(len(re.findall(r'\bfunc_800DE2A4\(buffers, ', body)) == 2, '%s keeps its two one-sided child calls' % owner)
    for name in RETIRED_SORT_FILES:
        need(not (tools / name).exists() and not (tools / name).is_symlink(),
             'retired native sort transport %s is still present' % name)
    for name in NATIVE_CARRIERS:
        source = text(repo / 'src/game' / name)
        for former in RETIRED_SORT_TRANSPORTS:
            need(former not in source, '%s still contains the retired sort transport %r' % (name, former))
        need(not re.search(r'tooie_bk_sort_\w+\(\s*uint8_t\s*\*', source),
             '%s still declares a native sort helper entry' % name)
        for former in RETIRED_CULL_TRANSPORTS:
            need(former not in source, '%s still contains the retired cull/LOD transport %r' % (name, former))
        need(not re.search(RETIRED_CULL_DECLARATION, source), '%s still declares a native cull/LOD helper entry' % name)
        for former in RETIRED_PLAYER_TRANSPORTS:
            need(former not in source, '%s still contains the retired player/attachment transport %r' % (name, former))
        need(not re.search(RETIRED_PLAYER_DECLARATION, source),
             '%s still declares a native player/attachment helper entry' % name)
    for path in (tools / 'prepare_camera_bridge.py', repo / 'cmake/Baseline.cmake'):
        need('bk_sort_hooks' not in text(path) and 'bk_sort_thunks' not in text(path),
             '%s still consumes the retired sort transport' % path.name)
        need('bk_graph_thunks' not in text(path), '%s still includes or watches the deleted bk_graph_thunks.hpp' % path.name)
        for former in RETIRED_PLAYER_FILES:
            stem = former.rsplit('.', 1)[0]
            need(stem not in text(path), '%s still consumes or watches the retired %s' % (path.name, former))
        active_call = re.search(r'\bbk_pipeline_hooks\.(?:HOOKS|add_hooks|strip_and_verify|strip_calls)\b', text(path))
        need(not active_call, '%s still uses the retired bk_pipeline_hooks active row API' % path.name)
    camera_bridge = text(tools / 'prepare_camera_bridge.py')
    for inventory in ('RETIRED_PLAYER_HOOKS', 'RETIRED_ATTACHMENT_HOOKS'):
        need('bk_pipeline_hooks.' + inventory in camera_bridge,
             'prepare_camera_bridge.py consumes the retained bk_pipeline_hooks.%s inventory' % inventory)
    # Shadow producer (source facts only): the native BK shadow thunk header, its ten BK wrappers and four native helper
    # declarations stay absent from the retained native carriers; bk_shadow_attach_hooks.py is data-only history; the
    # accepted guest source calls the existing helpers lexically. Reading these sources executes no owner.
    for name in RETIRED_SHADOW_FILES:
        need(not (tools / name).exists() and not (tools / name).is_symlink(),
             'retired native shadow producer transport %s is still present' % name)
    need(len(RETIRED_SHADOW_WRAPPERS) == 10, 'the twelve retired BK producer/light rows use ten wrapper names')
    for carrier in NATIVE_CARRIERS:
        carrier_text = text(repo / 'src/game' / carrier)
        for former in RETIRED_SHADOW_WRAPPERS + RETIRED_SHADOW_FILES:
            need(former not in carrier_text, '%s still carries the retired BK shadow transport %r' % (carrier, former))
        need(not re.search(RETIRED_SHADOW_DECLARATION, carrier_text),
             '%s still declares a native BK shadow helper entry' % carrier)
    shadow_hooks_path = tools / 'bk_shadow_attach_hooks.py'
    shadow_api = set()
    shadow_statements = []
    for node in ast.parse(text(shadow_hooks_path)).body:
        is_docstring = (isinstance(node, ast.Expr) and isinstance(node.value, ast.Constant)
                        and isinstance(node.value.value, str))
        if is_docstring:
            continue
        shadow_statements.append(node)
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
            shadow_api.add(node.name)
        elif isinstance(node, ast.Assign):
            shadow_api.update(target.id for target in node.targets if isinstance(target, ast.Name))
    active_shadow_api = sorted(shadow_api & set(ACTIVE_HOOK_API))
    need(not active_shadow_api, 'bk_shadow_attach_hooks.py still exposes the active row API %s' % active_shadow_api)
    need(len(shadow_statements) == 1 and isinstance(shadow_statements[0], ast.Assign) and shadow_api == {'RETIRED_HOOKS'},
         'bk_shadow_attach_hooks.py must be data-only: one RETIRED_HOOKS inventory, no import, installer or inverse')
    shadow_retired = [tuple(row) for row in module_list(shadow_hooks_path, 'RETIRED_HOOKS')]
    need(shadow_retired == RETIRED_SHADOW_HOOK_ROWS,
         'bk_shadow_attach_hooks.py must retire exactly the twelve producer/light rows, then the four compositor transports')
    for helper in SHADOW_BK_HELPERS:
        need(helper in helpers, 'BK_HELPERS retains the shared shadow helper %s' % helper)
    shadow_source = text(repo / SHADOW_GUEST)
    for helper in SHADOW_BK_HELPERS + SHADOW_COMPOSITOR_HELPERS:
        need(re.search(r'\b%s\s*\(' % helper, shadow_source),
             '%s calls the existing helper %s lexically' % (SHADOW_GUEST, helper))
    # Model cull/LOD (source facts only): the eight guest owners in patches/model_cull_lod.c each keep their original
    # distance or predicate call and call one retained shared helper directly after it: three LOD and five bbox sites
    # (the six retired predicate rows are five sites because func_800DDDC4's two routes share one tail). The native
    # bbox/LOD transport and every former cull/LOD hook row stay retired. Reading this source executes no owner.
    for name in RETIRED_CULL_FILES:
        need(not (tools / name).exists() and not (tools / name).is_symlink(),
             'retired native cull/LOD transport %s is still present' % name)
    for helper in ('tooie_bk_lod_distance', 'tooie_bk_bbox_visible'):
        need(helper in helpers, 'BK_HELPERS retains the shared cull/LOD helper %s' % helper)
    cull_source = text(repo / CULL_GUEST)
    # An owner may carry one alignment attribute (legal padding); its placement stays with the model guard.
    owner_macro = r'TOOIE_CULL_LOD_OWNER (?:__attribute__\(\(aligned\(\d+\)\)\) )?void '
    owner_head = r'^' + owner_macro + r'(func_\w+)\(SiloBuffers \*buffers, void \*node\)\s*\{'
    need(sorted(re.findall(owner_head, cull_source, re.M)) == sorted(CULL_OWNERS)
         and len(re.findall(owner_macro, cull_source)) == len(CULL_OWNERS) == 8,
         '%s defines exactly the eight cull/LOD owners (any order)' % CULL_GUEST)
    for owner, (original, helper) in CULL_OWNERS.items():
        found = re.search(r'^' + owner_macro + r'%s\(SiloBuffers \*buffers, void \*node\)\s*\{(.*?)^\}' % owner,
                          cull_source, re.S | re.M)
        need(found, '%s defines the guest cull/LOD owner %s' % (CULL_GUEST, owner))
        body = found.group(1)
        need(len(re.findall(r'\b%s\(' % original, body)) == 1, '%s keeps its one original %s call' % (owner, original))
        need(len(re.findall(r'\btooie_bk_(?:lod_distance|bbox_visible)\(', body)) == 1
             and len(re.findall(r'^\s*\w+ = %s\(\);' % helper, body, re.M)) == 1,
             '%s calls only %s, at one source site' % (owner, helper))
        need(re.search(r'\b%s\([^;]*\);\s*\w+ = %s\(\);' % (original, helper), body),
             '%s calls %s directly after its original %s' % (owner, helper, original))
    lod_sites = re.findall(r'^\s*\w+ = tooie_bk_lod_distance\(\);', cull_source, re.M)
    bbox_sites = re.findall(r'^\s*\w+ = tooie_bk_bbox_visible\(\);', cull_source, re.M)
    need(len(lod_sites) == 3 and len(bbox_sites) == 5, '%s has three LOD and five bbox helper sites' % CULL_GUEST)
    cull_retired = module_list(tools / 'bk_pipeline_hooks.py', 'RETIRED_CULL_HOOKS')
    need(cull_retired == RETIRED_CULL_HOOK_ROWS,
         'bk_pipeline_hooks.py must retire exactly the six bbox and three graph-LOD rows')
    bbox_rows = [row for row in cull_retired if row[2] == 'baseline_bk_bbox_visible']
    need(len(bbox_rows) == 6 and len({row[0] for row in bbox_rows}) == len(bbox_sites),
         'the six retired predicate rows belong to the five bbox helper sites')
    need(len(retired) == 9 and not set(retired) & set(cull_retired),
         'bk_pipeline_hooks.py keeps its nine diagnostic/model rows distinct from the retired cull/LOD rows')
    # Player model inventory: the four player resource-tier and two attachment rows are frozen history on owners of the
    # guest player model, distinct from every earlier retired row.
    player_retired = [tuple(row) for row in module_list(pipeline_hooks, 'RETIRED_PLAYER_HOOKS')]
    attachment_retired = [tuple(row) for row in module_list(pipeline_hooks, 'RETIRED_ATTACHMENT_HOOKS')]
    need(player_retired == RETIRED_PLAYER_HOOK_ROWS,
         'bk_pipeline_hooks.py must retire exactly the four player resource-tier rows')
    need(attachment_retired == RETIRED_ATTACHMENT_HOOK_ROWS,
         'bk_pipeline_hooks.py must retire exactly the two sequential attachment rows')
    player_rows = player_retired + attachment_retired
    earlier_sites = {(row[0], row[1]) for row in list(retired) + list(cull_retired)}
    need({row[0] for row in player_rows} <= set(PLAYER_OWNERS)
         and not {(row[0], row[1]) for row in player_rows} & earlier_sites,
         'the six retired player/attachment rows belong to the guest player owners, distinct from earlier retired rows')
    # Player model (source facts only): patches/player_model_patches.c defines exactly the six owners, in object order, in
    # the shared force section. Each existing shared helper is called lexically at its one former seam: the initial tier at
    # 93FD4's map-tier lookup, the fixed distance on the EEAD4 result in 94070, and the attachment bracket around the
    # backpack entry after the body DE448 in 92444. Reading this source executes no owner.
    for helper in PLAYER_HELPERS:
        need(helper in helpers, 'BK_HELPERS retains the shared player helper %s' % helper)
    player_source = text(repo / PLAYER_GUEST)
    player_includes = re.findall(r'^\s*#\s*include\s+(\S+)', player_source, re.M)
    layout_includes = re.findall(r'^\s*#\s*include\s+(\S+)', text(repo / PLAYER_LAYOUT), re.M)
    need(player_includes == ['"player_model_layout.h"'] and layout_includes == ['<PR/ultratypes.h>'],
         '%s includes only its private layout, which includes only PR/ultratypes.h' % PLAYER_GUEST)
    provider = '#define PLAYER_MODEL_PROVIDER __attribute__((noinline, section(".recomp_force_patch")))'
    need(player_source.count(provider) == 1, '%s places every owner in the shared force section' % PLAYER_GUEST)
    player_heads = re.findall(r'^PLAYER_MODEL_PROVIDER \w+ (func_\w+)\([^)]*\)\s*\{', player_source, re.M)
    provider_lines = re.findall(r'^PLAYER_MODEL_PROVIDER ', player_source, re.M)
    need(player_heads == list(PLAYER_OWNERS) and len(provider_lines) == len(PLAYER_OWNERS) == 6,
         '%s defines exactly the six player owners, in order' % PLAYER_GUEST)
    need(not re.search(r'^\s*static\b', player_source, re.M), '%s defines no private helper or state' % PLAYER_GUEST)
    player_bodies = {}
    for owner, owner_helpers in PLAYER_OWNERS.items():
        found = re.search(r'^PLAYER_MODEL_PROVIDER \w+ %s\([^)]*\)\s*\{(.*?)^\}' % owner, player_source, re.S | re.M)
        need(found, '%s defines the guest player owner %s' % (PLAYER_GUEST, owner))
        body = found.group(1)
        called = re.findall(r'\b(tooie_bk_\w+)\(', body)
        need(called == owner_helpers, '%s calls exactly the shared helpers %s, once each in that order' % (owner, owner_helpers))
        player_bodies[owner] = body
    initial = player_bodies['func_80093FD4']
    initial_tier = (r'\bfunc_800EA05C\(\);.*?tier = \(s32\)tooie_bk_player_lod_tier\(\(u32\)player, \(u32\)tier\);\s*'
                    r'resource = func_80093F30\(tier\);')
    need(re.search(initial_tier, initial, re.S),
         'func_80093FD4 applies the initial tier after the map-tier lookup, directly before func_80093F30')
    need(not re.search(r'\breturn\b', initial), 'func_80093FD4 keeps its no-defined-result fallthrough')
    distance = player_bodies['func_80094070']
    fixed_distance = (r'distance\.value = func_800EEAD4\(position, camera_position\);' + gap
                      + r'distance\.bits = tooie_bk_player_lod_distance\(\(u32\)player, distance\.bits\);')
    need(re.search(fixed_distance, distance, re.S)
         and distance.index('tooie_bk_player_lod_distance(') < distance.index('func_80093F30('),
         'func_80094070 applies the fixed distance to the exact EEAD4 result bits before the tier walk')
    draw = player_bodies['func_80092444']
    bracket = (r'func_800923A8\(player, 0\);' + gap + r'tooie_bk_attachment_begin\(\(u32\)player\);\s*'
               r'_babackpack_entrypoint_3\([^;]*\);\s*tooie_bk_attachment_end\(\);')
    need(re.search(bracket, draw, re.S) and draw.index('func_800DE448(') < draw.index('tooie_bk_attachment_begin('),
         'func_80092444 brackets only the backpack entry, after the body DE448')
    need(draw.count('func_800DF47C(func_80092234, player);') == 1 and not re.search(r'\bfunc_80092234\s*\(', draw),
         'func_80092444 passes the original func_80092234 address and never calls it')
    install = player_bodies['func_800941C8']
    need(install.count('func_800D6CEC(player->component->installed_resource);') == 1,
         'func_800941C8 keeps the ordinary resource word into func_800D6CEC')
    print('bk_helper_set_contract: ok (%d helpers; source facts only)' % len(helpers))


if __name__ == '__main__':
    main()
