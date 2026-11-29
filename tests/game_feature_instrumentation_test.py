import importlib.util
import pathlib
import re
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("instrument_continuous", ROOT / "tools" / "instrument_continuous.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
LIFT_SPEC = importlib.util.spec_from_file_location(
    "lift_persistent_continuations", ROOT / "tools" / "lift_persistent_continuations.py")
LIFT = importlib.util.module_from_spec(LIFT_SPEC)
LIFT_SPEC.loader.exec_module(LIFT)


class GameFeatureInstrumentationTests(unittest.TestCase):
    def test_projection_body_is_owned_by_compiled_guest_module(self):
        # Arithmetic parity is qualified by frozen compiled G07 evidence.
        # Here verify the canonical corpus cannot retain a second adjuster.
        canonical = (ROOT / "generated" / "funcs_3.c").read_text()
        self.assertEqual(MODULE.verify_guest_native_aspect_source(canonical), 0)
        patch = (ROOT / "generated" / "heap_patch.c").read_text()
        self.assertEqual(len(re.findall(
            r'RECOMP_FUNC void func_80015D14\(', patch)), 1)
        self.assertNotIn('tooie_widescreen_adjust_projection_aspect(', patch)

    def test_followup_canonical_hooks_replay_to_installed_bodies(self):
        """The canonical transforms reproduce each currently installed hook.

        Build compilation covers the materialized C, while this check starts
        from an in-memory pre-hook body and proves regeneration lands the same
        function body at every new feature seam.
        """
        cases = (
            ("func_808002A4_bafpctrl",
             MODULE.apply_first_person_analog_hooks, 2,
             ("    ctx->f0.fl = tooie_camera_first_person_axis(ctx->f0.fl, 1);\n",
              "    ctx->f0.fl = tooie_camera_first_person_axis(ctx->f0.fl, 0);\n"),
             "extern float tooie_camera_first_person_axis(float, int);\n"),
            ("func_808005AC_chintroticker",
             MODULE.apply_cutscene_skip_input_hook, 1,
             ("    ctx->r2 = tooie_cutscene_skip_input((int)ctx->r2);\n",),
             "extern int tooie_cutscene_skip_input(int);\n"),
        )
        for function, transform, expected_count, hooks, declarations in cases:
            with self.subTest(function=function):
                definition = re.compile(
                    rf"^RECOMP_FUNC void {re.escape(function)}\(", re.M)
                matches = []
                for path in sorted((ROOT / "generated").glob("funcs_*.c")):
                    text = path.read_text()
                    matches.extend((path, text) for _ in definition.finditer(text))
                self.assertEqual(len(matches), 1, f"Expected one definition of {function}")
                path, installed = matches[0]
                filename = path.name
                pre_hook = installed
                for declaration in declarations.splitlines(keepends=True):
                    self.assertEqual(pre_hook.count(declaration), 1)
                    pre_hook = pre_hook.replace(declaration, "", 1)
                for hook in hooks:
                    self.assertGreaterEqual(pre_hook.count(hook), 1)
                    pre_hook = pre_hook.replace(hook, "", 1)
                replayed, count = transform(pre_hook, f"replay:{filename}")
                self.assertEqual(count, expected_count)
                pattern = rf"RECOMP_FUNC void {re.escape(function)}\([^\n]*\n.*?^;\}}\n"
                installed_body = re.search(pattern, installed, re.S | re.M)
                replayed_body = re.search(pattern, replayed, re.S | re.M)
                self.assertIsNotNone(installed_body)
                self.assertIsNotNone(replayed_body)
                self.assertEqual(replayed_body[0], installed_body[0])
                for declaration in declarations.splitlines(keepends=True):
                    self.assertEqual(replayed.count(declaration), 1)

    def test_exact_guest_entries_receive_hooks(self):
        source = (
            '#include "funcs.h"\n'
            'RECOMP_FUNC void bainput_update(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n'
            '    return;\n;}\n'
            'RECOMP_FUNC void func_80800018_glcutDll(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n'
            '    return;\n;}\n')
        result, count = MODULE.apply_game_feature_hooks(source)
        # Only the input entry is hooked; the glcut body is left exactly as given (full ordinary generation ignores
        # it and the strict image's whole guest owner replaces it), with no retired command hook or extern.
        self.assertEqual(count, 1)
        self.assertEqual(result.count('tooie_cheats_tick(rdram, ctx);'), 1)
        self.assertEqual(result.count('extern void tooie_cheats_tick(uint8_t*, recomp_context*);'), 1)
        glcut = re.search(r'RECOMP_FUNC void func_80800018_glcutDll\(.*?^;\}\n', source, re.S | re.M)[0]
        self.assertEqual(result.count(glcut), 1)
        self.assertIsNone(MODULE.RETIRED_CUTSCENE_HOOKS.search(result))

    def test_repeat_and_changed_entry_rejected(self):
        source = (
            '#include "funcs.h"\n'
            'RECOMP_FUNC void bainput_update(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n'
            '    return;\n;}\n')
        result, _ = MODULE.apply_game_feature_hooks(source)
        with self.assertRaises(ValueError):
            MODULE.apply_game_feature_hooks(result)
        changed = source.replace('int c1cs = 0;', 'int c1cs = 1;')
        with self.assertRaises(ValueError):
            MODULE.apply_game_feature_hooks(changed)

    def test_lifecycle_followups_are_exact_and_camera_is_untouched(self):
        source = (
            '#include "funcs.h"\n'
            'RECOMP_FUNC void func_800DA0B4(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n;}\n'
            'RECOMP_FUNC void func_800DA188(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n;}\n'
            'RECOMP_FUNC void func_800DAC10(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n;}\n'
            'RECOMP_FUNC void func_800A4878(uint8_t* rdram, recomp_context* ctx) {\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n'
            '    int c1cs = 0;\n'
            '    after_5:\n'
            '    // 0x800A4908: beq         $v0, $zero, L_800A4920\n'
            '    if (ctx->r2 == 0) {\n'
            '    }\n;}\n')
        result, count = MODULE.apply_game_feature_followup_hooks(source)
        # The native camera branch is retired: only the three lifecycle hooks are written and the original
        # func_800A4878 body is left exactly as generated (the ordinary image ignores and replaces it).
        self.assertEqual(count, 3)
        self.assertEqual(result.count('tooie_cheats_invalidate();'), 3)
        self.assertEqual(result.count('extern void tooie_cheats_invalidate(void);'), 1)
        camera = re.search(r'RECOMP_FUNC void func_800A4878\(.*?^;\}\n', source, re.S | re.M)[0]
        self.assertEqual(result.count(camera), 1)
        self.assertIsNone(MODULE.RETIRED_CAMERA_HOOKS.search(result))
        self.assertEqual(MODULE.apply_game_feature_followup_hooks(source, restore=False)[1], 2)
        self.assertEqual(MODULE.apply_game_feature_followup_hooks(source, lifecycle=False)[1], 1)
        with self.assertRaises(TypeError):
            MODULE.apply_game_feature_followup_hooks(source, camera=True)
        with self.assertRaises(ValueError):
            MODULE.apply_camera_early_update_hook(source)
        with self.assertRaises(ValueError):
            MODULE.apply_game_feature_followup_hooks(result)

    def test_ordinary_camera_composition_requires_one_heap_owner(self):
        owner = ('RECOMP_FUNC void func_800A4878(uint8_t* rdram, recomp_context* ctx) {\n'
                 '    tooie_camera_get_right_x_bits(rdram, ctx);\n;}\n')
        first_person = ('RECOMP_FUNC void func_808002A4_bafpctrl(uint8_t* rdram, recomp_context* ctx) {\n'
                        '    ctx->f0.fl = tooie_camera_first_person_axis(ctx->f0.fl, 0);\n;}\n')
        stale = '    tooie_camera_analog_apply(rdram, ctx);\n'
        stale_early = ('extern void tooie_camera_analog_apply_after_native_update('
                       'uint8_t*, recomp_context*, uint32_t);\n')
        cases = (
            ({'heap_patch.c': owner, 'funcs_1.c': first_person}, 1),
            ({'heap_patch.c': first_person}, None),
            ({'heap_patch.c': owner + owner}, None),
            ({'heap_patch.c': owner, 'funcs_1.c': owner}, None),
            ({'funcs_1.c': owner}, None),
            ({'heap_patch.c': owner, 'funcs_1.c': first_person + stale}, None),
            ({'heap_patch.c': owner + stale_early}, None),
        )
        for index, (files, expected) in enumerate(cases):
            with self.subTest(case=index), tempfile.TemporaryDirectory() as directory:
                for name, text in files.items():
                    pathlib.Path(directory, name).write_text(text)
                if expected is None:
                    with self.assertRaises(ValueError):
                        MODULE.verify_ordinary_camera_composition(directory)
                else:
                    self.assertEqual(MODULE.verify_ordinary_camera_composition(directory), expected)

    def test_ordinary_cutscene_entry_poll_pass_is_exact_and_once(self):
        frame = '    uint64_t hi = 0, lo = 0, result = 0;\n    int c1cs = 0;\n'
        raw = ('#include "funcs.h"\n'
               'RECOMP_FUNC void heap_realloc(uint8_t* rdram, recomp_context* ctx) {\n' + frame + ';}\n'
               'RECOMP_FUNC void func_80800018_glcutDll(uint8_t* rdram, recomp_context* ctx) {\n' + frame +
               '    // 0x80806D30: addiu       $sp, $sp, -0x28\n'
               '    ctx->r29 = ADD32(ctx->r29, -0X28);\n'
               '    tooie_cutscene_mirror_enter(rdram, ctx);\n;}\n')
        result, count = MODULE.apply_ordinary_cutscene_entry_poll(raw)
        self.assertEqual(count, 1)
        # The poll is the owner's first statement, ahead of the generated frame and every guest prologue effect;
        # no other function receives one.
        self.assertEqual(result, raw.replace(
            'RECOMP_FUNC void func_80800018_glcutDll(uint8_t* rdram, recomp_context* ctx) {\n',
            'RECOMP_FUNC void func_80800018_glcutDll(uint8_t* rdram, recomp_context* ctx) {\n'
            '    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n', 1))
        self.assertEqual(result.count('tooie_continuous_poll('), 1)
        refused = (result,                                                    # applied twice
                   raw.replace('func_80800018_glcutDll', 'func_80800000_glcutDll'),   # owner absent
                   raw + raw[len('#include "funcs.h"\n'):],                   # duplicate owner
                   raw.replace('int c1cs = 0;\n    // 0x80806D30', 'int c1cs = 1;\n    // 0x80806D30'),  # frame drift
                   raw.replace('    ctx->r29 =', '    tooie_continuous_poll(rdram, ctx, 0x80801000u);\n    ctx->r29 ='))
        for index, text in enumerate(refused):
            with self.subTest(refused=index), self.assertRaises(ValueError):
                MODULE.apply_ordinary_cutscene_entry_poll(text)

    def test_ordinary_cutscene_composition_requires_one_heap_owner(self):
        owner = ('RECOMP_FUNC void func_80800018_glcutDll(uint8_t* rdram, recomp_context* ctx) {\n'
                 '    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n'
                 '    tooie_cutscene_mirror_enter(rdram, ctx);\n;}\n')
        no_poll = owner.replace('    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n', '')
        late_poll = no_poll.replace('    tooie_cutscene_mirror_enter(rdram, ctx);\n',
                                    '    tooie_cutscene_mirror_enter(rdram, ctx);\n'
                                    '    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n')
        wrong_pc = owner.replace('0x80800018u', '0x80806D30u')
        twice = owner.replace('    tooie_cutscene_mirror_enter(rdram, ctx);\n',
                              '    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n'
                              '    tooie_cutscene_mirror_enter(rdram, ctx);\n')
        other_poll = ('RECOMP_FUNC void heap_realloc(uint8_t* rdram, recomp_context* ctx) {\n'
                      '    tooie_continuous_poll(rdram, ctx, 0x80801000u);\n;}\n')
        ticker = ('RECOMP_FUNC void func_808005AC_chintroticker(uint8_t* rdram, recomp_context* ctx) {\n'
                  '    ctx->r2 = tooie_cutscene_skip_input((int)ctx->r2);\n;}\n')
        stale = '    tooie_cutscene_state_command(rdram, ctx, (uint32_t)ctx->r4);\n'
        stale_extern = 'extern void tooie_cutscene_state_command(uint8_t*, recomp_context*, uint32_t);\n'
        cases = (
            ({'heap_patch.c': owner, 'funcs_1.c': ticker}, 1),
            ({'heap_patch.c': ticker}, None),
            ({'heap_patch.c': owner + owner}, None),
            ({'heap_patch.c': owner, 'funcs_1.c': owner}, None),
            ({'funcs_1.c': owner}, None),
            ({'heap_patch.c': owner, 'funcs_1.c': ticker + stale}, None),
            ({'heap_patch.c': owner, 'funcs_2.c': stale_extern}, None),
            # The pre-merge entry stop boundary: exactly one poll, at 0x80800018, as the owner's first statement,
            # and no other poll in heap_patch.c.
            ({'heap_patch.c': no_poll, 'funcs_1.c': ticker}, None),
            ({'heap_patch.c': late_poll, 'funcs_1.c': ticker}, None),
            ({'heap_patch.c': wrong_pc, 'funcs_1.c': ticker}, None),
            ({'heap_patch.c': twice, 'funcs_1.c': ticker}, None),
            ({'heap_patch.c': other_poll + owner, 'funcs_1.c': ticker}, None),
        )
        for index, (files, expected) in enumerate(cases):
            with self.subTest(case=index), tempfile.TemporaryDirectory() as directory:
                for name, text in files.items():
                    pathlib.Path(directory, name).write_text(text)
                if expected is None:
                    with self.assertRaises(ValueError):
                        MODULE.verify_ordinary_cutscene_composition(directory)
                else:
                    self.assertEqual(MODULE.verify_ordinary_cutscene_composition(directory), expected)

    def test_lifter_admits_cutscene_transports_only_in_their_owner(self):
        def body(name):
            return (f'RECOMP_FUNC void {name}(uint8_t* rdram, recomp_context* ctx) {{\n'
                    '    uint64_t hi = 0, lo = 0, result = 0;\n'
                    '    int c1cs = 0;\n'
                    '    tooie_cutscene_mirror_exit(rdram, ctx);\n'
                    '    set_widescreen(rdram, ctx);\n'
                    '    return;\n;}\n')
        names = {'func_80800018_glcutDll', 'set_widescreen', 'func_80800000_glcutDll'}
        polled = body('func_80800018_glcutDll').replace(
            '{\n', '{\n    tooie_continuous_poll(rdram, ctx, 0x80800018u);\n', 1)
        _, polled_record = LIFT.lift_body(polled, 9, names, LIFT.RUNTIME_ADAPTERS)
        self.assertEqual(polled_record['native_contracts_required'],
                         ['tooie_continuous_poll', 'tooie_cutscene_mirror_exit'])
        self.assertTrue(LIFT.ORDINARY_OWNER_REQUIRED_NATIVES['func_80800018_glcutDll'].isdisjoint(
            LIFT.RUNTIME_ADAPTERS))
        lifted, record = LIFT.lift_body(body('func_80800018_glcutDll'), 7, names, LIFT.RUNTIME_ADAPTERS)
        # A plain native dependency under the entry guard; the guest setter is the one staged return point.
        self.assertEqual(record['native_contracts_required'], ['tooie_cutscene_mirror_exit'])
        self.assertEqual([point['callee'] for point in record['points']], ['set_widescreen'])
        self.assertEqual(lifted.count('tooie_persist_native_guard("tooie_cutscene_mirror_exit");'), 1)
        self.assertTrue(set(LIFT.ORDINARY_NATIVE_CONTRACT_OWNERS).isdisjoint(LIFT.RUNTIME_ADAPTERS))
        with self.assertRaises(ValueError):
            LIFT.lift_body(body('func_80800000_glcutDll'), 8, names, LIFT.RUNTIME_ADAPTERS)
        record['translation_unit'] = 'heap_patch.c'
        with self.assertRaises(ValueError):
            LIFT.check_ordinary_native_contracts([record])  # the owner lost five of its six transports
        transports_only = dict(record, native_contracts_required=sorted(LIFT.ORDINARY_NATIVE_CONTRACT_OWNERS))
        with self.assertRaises(ValueError):
            LIFT.check_ordinary_native_contracts([transports_only])  # the owner lost its entry poll
        complete = dict(record, native_contracts_required=sorted(
            {*LIFT.ORDINARY_NATIVE_CONTRACT_OWNERS, 'tooie_continuous_poll'}))
        LIFT.check_ordinary_native_contracts([complete])
        with self.assertRaises(ValueError):
            LIFT.check_ordinary_native_contracts([dict(complete, translation_unit='funcs_3.c')])
        LIFT.check_ordinary_native_contracts([])  # an image without the cutscene role requires nothing

    def test_ordinary_cheats_composition_requires_native_invoked_heap_operations(self):
        import json
        cheats = ('RECOMP_FUNC void tooie_ordinary_cheats_operate(uint8_t* rdram, recomp_context* ctx) {\n'
                  '    tooie_cheats_publish_status(rdram, ctx);\n;}\n')
        progression = ('RECOMP_FUNC void tooie_ordinary_progression_operate(uint8_t* rdram, recomp_context* ctx) {\n'
                       '    tooie_progression_publish(rdram, ctx);\n'
                       '    tooie_progression_egg_callsite_push(rdram, ctx);\n'
                       '    _gcegg_entrypoint_5(rdram, ctx);\n'
                       '    tooie_progression_egg_callsite_pop(rdram, ctx);\n'
                       '    tooie_jiggy_checklist_publish(rdram, ctx);\n;}\n')
        # O15c: the Practice operation calls exactly its declared original callees, directly.
        practice = ('RECOMP_FUNC void tooie_ordinary_practice_operate(uint8_t* rdram, recomp_context* ctx) {\n'
                    '    func_800A7990(rdram, ctx);\n'
                    '    func_800EA334(rdram, ctx);\n'
                    '    func_800EA05C(rdram, ctx);\n'
                    '    func_800EA090(rdram, ctx);\n'
                    '    func_800F54E4(rdram, ctx);\n'
                    '    func_800F5410(rdram, ctx);\n'
                    '    bs_getCurrentState(rdram, ctx);\n;}\n')
        practice_extra = practice.replace('    bs_getCurrentState(rdram, ctx);\n',
                                          '    bs_getCurrentState(rdram, ctx);\n    func_800D37F0(rdram, ctx);\n')
        practice_missing = practice.replace('    func_800EA334(rdram, ctx);\n', '')
        practice_indirect = practice.replace('    func_800F5410(rdram, ctx);\n',
                                             '    func_800F5410(rdram, ctx);\n    LOOKUP_FUNC(ctx->r25)(rdram, ctx);\n')
        practice_caller = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                           '    tooie_ordinary_practice_operate(rdram, ctx);\n;}\n')
        # The session reader is a leaf: data reads only, no call and no poll.
        session = ('RECOMP_FUNC void tooie_ordinary_session_operate(uint8_t* rdram, recomp_context* ctx) {\n'
                   '    ctx->r2 = MEM_BU(0X762C, ctx->r2);\n;}\n')
        calling_session = session.replace('    ctx->r2 = MEM_BU(0X762C, ctx->r2);\n',
                                          '    func_800D37F0(rdram, ctx);\n')
        polling_session = session.replace('{\n', '{\n    tooie_continuous_poll(rdram, ctx, 0x80801000u);\n', 1)
        session_caller = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                          '    tooie_ordinary_session_operate(rdram, ctx);\n;}\n')
        tick = ('RECOMP_FUNC void bainput_update(uint8_t* rdram, recomp_context* ctx) {\n'
                '    uint64_t hi = 0, lo = 0, result = 0;\n'
                '    int c1cs = 0;\n'
                '    tooie_cheats_tick(rdram, ctx);\n'
                '    tooie_minimap_tick(rdram, ctx);\n;}\n')
        guest_caller = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                        '    tooie_ordinary_cheats_operate(rdram, ctx);\n;}\n')
        # The instrumented seam: entry poll, generated frame declarations, then the tick.
        polled_tick = tick.replace('{\n', '{\n    tooie_continuous_poll(rdram, ctx, 0x8008F2D0u);\n', 1)
        declared = 'extern void tooie_cheats_tick(uint8_t*, recomp_context*);\n'
        # Two executable hook statements in the one body.
        double_tick = tick.replace('    tooie_minimap_tick(rdram, ctx);\n',
                                   '    tooie_cheats_tick(rdram, ctx);\n    tooie_minimap_tick(rdram, ctx);\n')
        # A sole hook placed after a guest instruction that overwrites the PlayerState argument.
        late_tick = tick.replace('    tooie_cheats_tick(rdram, ctx);\n',
                                 '    ctx->r4 = ctx->r16 | 0;\n    tooie_cheats_tick(rdram, ctx);\n')
        # A second hook spelled differently in another body still counts as an executable tick.
        stray_tick = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                      '    tooie_cheats_tick(rdram,ctx);\n;}\n')
        stray_transport = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                           '    tooie_progression_publish(rdram, ctx);\n;}\n')
        stray_checklist = ('RECOMP_FUNC void func_80012345(uint8_t* rdram, recomp_context* ctx) {\n'
                           '    tooie_jiggy_checklist_publish(rdram, ctx);\n;}\n')
        crossed = cheats.replace('tooie_cheats_publish_status', 'tooie_progression_publish')
        sections = {'tooie_ordinary_cheats_operate': '.tooie_ordinary_cheats_operations',
                    'tooie_ordinary_progression_operate': '.tooie_ordinary_progression_operations',
                    'tooie_ordinary_practice_operate': '.tooie_ordinary_practice_operations',
                    'tooie_ordinary_session_operate': '.tooie_ordinary_session_operations'}
        good_facts = {'replacements': {'func_800A4878': [0x800A4878, 256]}, 'operation_sections': sections}
        # The complete operation image: the cheats/progression pair, the Practice operation and the session reader.
        image = cheats + progression + practice + session
        cases = (
            ({'heap_patch.c': image, 'funcs_1.c': tick}, None, 4),
            ({'heap_patch.c': image, 'funcs_1.c': tick}, good_facts, 4),
            ({'heap_patch.c': cheats + practice + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': image + cheats, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': progression + practice + session, 'funcs_1.c': cheats + tick}, None, None),
            ({'heap_patch.c': image}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + tick.replace('bainput_update', 'func_8001')}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + guest_caller}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + stray_transport}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + stray_checklist}, None, None),
            ({'heap_patch.c': crossed + progression + practice + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': declared + polled_tick}, None, 4),
            ({'heap_patch.c': image, 'funcs_1.c': double_tick}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': late_tick}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + stray_tick}, None, None),
            # The session reader is required, appears once, stays a leaf and is never called by a guest body.
            ({'heap_patch.c': cheats + progression + practice, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': image + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': cheats + progression + practice + calling_session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': cheats + progression + practice + polling_session, 'funcs_1.c': tick}, None, None),
            # The Practice operation is required, appears once, calls exactly its declared callees directly and is
            # never called by a guest body.
            ({'heap_patch.c': cheats + progression + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': image + practice, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': cheats + progression + practice_extra + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': cheats + progression + practice_missing + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': cheats + progression + practice_indirect + session, 'funcs_1.c': tick}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + practice_caller}, None, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick + session_caller}, None, None),
            # The strict image's semantic record: an operation listed as an original replacement, a missing
            # section record, an operation placed in .recomp_patch, or a missing session section each refuse.
            ({'heap_patch.c': image, 'funcs_1.c': tick},
             {'replacements': {'tooie_ordinary_cheats_operate': [0, 0]}, 'operation_sections': sections}, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick}, {'replacements': {}}, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick},
             {'replacements': {}, 'operation_sections': {**sections, 'tooie_ordinary_cheats_operate': '.recomp_patch'}},
             None),
            ({'heap_patch.c': image, 'funcs_1.c': tick},
             {'replacements': {}, 'operation_sections': {name: section for name, section in sections.items()
                                                         if name != 'tooie_ordinary_session_operate'}}, None),
            ({'heap_patch.c': image, 'funcs_1.c': tick},
             {'replacements': {}, 'operation_sections': {name: section for name, section in sections.items()
                                                         if name != 'tooie_ordinary_practice_operate'}}, None),
        )
        for index, (files, facts, expected) in enumerate(cases):
            with self.subTest(case=index), tempfile.TemporaryDirectory() as directory:
                for name, text in files.items():
                    pathlib.Path(directory, name).write_text(text)
                if facts is not None:
                    products = pathlib.Path(directory, 'heap-patch-products')
                    products.mkdir()
                    (products / 'module-semantic.json').write_text(json.dumps(facts))
                if expected is None:
                    with self.assertRaises(ValueError):
                        MODULE.verify_ordinary_cheats_composition(directory)
                else:
                    self.assertEqual(MODULE.verify_ordinary_cheats_composition(directory), expected)

    def test_cheats_tick_hook_seam_is_unchanged(self):
        """The native tick stays the lifecycle entry: one hook at the exact bainput_update entry anchor."""
        source = ('#include "funcs.h"\n'
                  'RECOMP_FUNC void bainput_update(uint8_t* rdram, recomp_context* ctx) {\n'
                  '    uint64_t hi = 0, lo = 0, result = 0;\n'
                  '    int c1cs = 0;\n'
                  '    return;\n;}\n')
        result, count = MODULE.apply_game_feature_hooks(source)
        self.assertEqual(count, 1)
        self.assertEqual(result.count('    int c1cs = 0;\n    tooie_cheats_tick(rdram, ctx);\n'), 1)
        self.assertNotIn('tooie_ordinary_', result)


if __name__ == '__main__':
    unittest.main(verbosity=2)
