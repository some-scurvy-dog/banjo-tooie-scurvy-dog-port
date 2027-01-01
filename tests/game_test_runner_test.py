"""Synthetic receipts only. No player, window, ROM or prior profile required."""

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/dev"))
import game_test


TAPE = """hold choose 1000 A
await_ready village 20000
neutral control 1
checkpoint done 2000
"""

LOG = """baseline input-script load path=case.tape steps=4 checkpoint=terminal run_bound=explicit-seconds
baseline condition=player api=0 run=1 bounded_seconds=120 manual=0 reuse_profile=1 render_mode=display
baseline scripted-audio requested_master_volume=0
player ROM accepted: synthetic
player imported save seed.bin
baseline required-display phase=hidden required=\\\\.\\DISPLAY2 index=1 actual=1 matched=1
baseline required-display phase=shown required=\\\\.\\DISPLAY2 index=1 actual=1 matched=1
baseline renderer-device requested_api=0 chosen_api=1 vendor=0x10DE driver_raw=0x2000000010084C name=Selected GPU
baseline renderer-settings mode=display refresh=1 presentation=2 comparison=0 setup=0 rt64_setup=0 rr_option=1 rr_manual_value=60 vi_original_rate=unobserved
baseline renderer setup=0 original=0 chosen_api=1
baseline start_game requested after initial VI; input=shared-mapper port0 pak=RumblePak
baseline input-script start=first-port0-read
baseline input-script step=0 kind=hold name=choose ms=1000 buttons=8000 x=0 y=0
baseline input-script delivered name=choose reads=31 elapsed_ms=1001
baseline input-script step=1 kind=await_ready name=village ms=20000 buttons=0000 x=0 y=0
baseline input-script delivered name=village reads=1 elapsed_ms=16
baseline input-script step=2 kind=neutral name=control ms=0 buttons=0000 x=0 y=0
baseline input-script delivered name=control reads=1 elapsed_ms=17
baseline input-script step=3 kind=checkpoint name=done ms=2000 buttons=0000 x=0 y=0
baseline input-script delivered name=done reads=120 elapsed_ms=2000
baseline input-script complete step=4 reads=120 elapsed_ms=2000 neutral_latch=1
baseline game-pad step=0 reads=31 buttons=8000 x=0 y=0
baseline game-pad step=1 reads=1 buttons=0000 x=0 y=0
baseline game-pad step=2 reads=1 buttons=0000 x=0 y=0
baseline game-pad step=3 reads=120 buttons=0000 x=0 y=0
baseline game-test case=jump result=fail reason=missing_jump reads=153 samples=101 action=29 action_us=16666 action_presents=1
baseline standard quit requested (deadline)
baseline saver receipt: runtime_returned=1 saver_joined=1 closure=1 written=0 persisted=0 failed=0 confirmed=1
baseline terminal: RDRAM released by the runtime; returning; closure=1; save generation confirmation is separate
"""


CREATED = "baseline game-window phase=created hidden=1 display=guarded"
CLOSED = "baseline game-window phase=closed hidden=1 ticks=317"
SHOWN = next(line for line in LOG.splitlines() if "required-display phase=shown" in line)
HIDDEN_LOG = LOG.replace(SHOWN, CREATED) + CLOSED + "\n"
PLACED = next(line for line in LOG.splitlines() if "required-display phase=hidden" in line)
DEFAULT_LOG = HIDDEN_LOG.replace(PLACED + "\n", "").replace("display=guarded", "display=default")


EVENTS = """state-mod tag=1 api=1 ordinal=1 previous=-1 current=12
state-mod tag=1 api=1 ordinal=2 previous=1 current=15
"""


def measured_log(pads, log=LOG, read=33, camera=False):
    rows = []
    serial = 14
    for i, pad in enumerate([(0, 0, 0), *pads]):
        if pad:
            serial += 1
        update = serial if pad else 0
        current, sx, sy, *right = pad or (0, 0, 0)
        rx, ry = right or (0, 0)
        rows.append(f"baseline game-sample read={read} step={3 if i else 2} update={update} "
                    f"ground={int(bool(update))} responded={int(bool(update))} "
                    f"raw={current} current={current} sx={sx} sy={sy} "
                    f"stick={int(camera and bool(update))} rx={rx} ry={ry}\n")
    return log.replace("baseline game-test ", "".join(rows) + "baseline game-test ").replace(
        "samples=101 action=29", f"samples={len(rows)} action=1")


class GameTestRunnerTest(unittest.TestCase):
    def test_one_command_routes_and_stop(self):
        argv = ["game_test.py", "--rom", "unused.z64", "--seed", "seed", "--seconds", "85",
                "--check-all", "--rate", "original", "--repeat", "2"]
        with tempfile.TemporaryDirectory() as work, patch.object(game_test, "RUNS", Path(work)), \
                patch.dict(os.environ, {}, clear=True), patch.object(sys, "argv", argv):
            runs = []
            def fake_case(args, display, shared):
                self.assertIsNone(display)
                self.assertTrue(args.hidden)
                self.assertTrue(args.input_script.is_file())
                self.assertEqual(args.repeat, 2)
                self.assertTrue(args.input_script.read_text(encoding="ascii").strip().splitlines()[-1].startswith("checkpoint "))
                self.assertEqual(len(runs), shared.get("prior", 0))
                runs.append((args.game_test, args.input_script.stem, args.toggle_trot, args.expect_failure))
                shared["prior"] = len(runs)
                return 0
            with patch.object(game_test, "run_case", side_effect=fake_case):
                self.assertEqual(game_test.main(), 0)
            self.assertEqual({case for case, *_ in runs}, set(game_test.MOVE_FAILURES))
            self.assertEqual([pair for pair in runs if pair[2]], [("trot", "trot_toggle", True, None)])
            self.assertEqual([pair for pair in runs if pair[3]], [("jump", "no_jump", False, "missing_jump")])
            self.assertEqual(len(runs), len(set(runs)))
            with patch.object(game_test, "run_case", side_effect=[0, 2]) as dispatch:
                self.assertEqual(game_test.main(), 2)
                self.assertEqual(dispatch.call_count, 2)
            for extra in (["--input-script", "other.tape"], ["--toggle-trot"], ["--expect-tag", "2"],
                          ["--game-test", "jump"], ["--expect-failure", "unknown"], ["--show-details"]):
                with patch.object(sys, "argv", argv + extra), self.assertRaises(SystemExit):
                    game_test.main()

    def test_consumed_sequence_uses_signed_pad_bytes_and_independent_camera(self):
        def sequence(log, camera=False, case="walk"):
            return game_test.consumed_changes(log, log.split("baseline game-test ")[1].splitlines()[0], case, camera)

        stick = (8192, -27, 41)
        rest = (0, 0, 0)
        log = measured_log([stick, rest])
        expected = [(8192, -27, 41, 0, 0), (0, 0, 0, 0, 0)]
        self.assertEqual(sequence(log), expected)
        self.assertEqual(sequence(measured_log([rest, stick, rest])), expected)
        self.assertEqual(sequence(measured_log([stick, stick, stick, rest, rest], read=32)), expected)
        for pad in ((8192, -26, 41), (8192, -27, 42), (0, -27, 41)):
            self.assertNotEqual(sequence(measured_log([pad, rest])), expected)
        camera = measured_log([(*stick, "-0.330000013", 1), rest], camera=True)
        self.assertEqual(sequence(camera, True)[0], (8192, -27, 41, -33, 100))
        self.assertNotEqual(sequence(camera, True), sequence(camera.replace("ry=1", "ry=0.5"), True))
        for bad in (camera.replace("stick=1", "stick=0"), camera.replace("ry=1", "ry=nan")):
            with self.assertRaises(ValueError):
                sequence(bad, True)
        route = measured_log([rest, None, rest, None, rest])
        self.assertEqual(sequence(route, case="roundtrip"), [None, expected[1], None, expected[1]])
        with self.assertRaises(ValueError):
            sequence(measured_log([rest, None, rest]), case="roundtrip")
        with self.assertRaises(ValueError):
            sequence(route.replace("update=17 ", "update=27 ").replace("update=18 ", "update=28 "),
                     case="roundtrip")
        wrapping = (route.replace("update=15 ", "update=4294967294 ").replace("update=16 ", "update=4294967295 ")
                    .replace("update=17 ", "update=1 ").replace("update=18 ", "update=2 "))
        self.assertEqual(sequence(wrapping, case="roundtrip"), sequence(route, case="roundtrip"))
        for bad in (
            LOG, route, log.replace("samples=3", "samples=4"), log.replace("samples=3", "samples=3 samples=3"),
            log.replace("action=1 ", "action=0 "), log.replace("action=1 ", "action=3 "),
            log.replace("action=1 ", ""), log.replace("reads=153", ""), log.replace("update=16", "update=17"),
            log.replace("responded=1", "responded=0"), log.replace("ground=1", "ground=0"),
            log.replace("sx=-27", "sx=-129"), log.replace("sy=41", "sy=128"),
            log.replace("sx=-27", "sx=0 sx=-27"), log.replace("sx=-27", ""),
            log.replace("current=8192", "current=65536"), log.replace("raw=8192", "raw=0"),
        ):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                sequence(bad)

    def test_scripted_audio_must_be_muted(self):
        steps = [row.split() for row in TAPE.splitlines()]
        for bad in (LOG.replace("requested_master_volume=0", "requested_master_volume=100"),
                    LOG.replace("baseline scripted-audio requested_master_volume=0", "")):
            with self.assertRaisesRegex(ValueError, "audio"):
                game_test.check_log(bad, steps, "jump", 120, {})

    def test_hidden_retains_display_and_requires_creation_ticks_and_close(self):
        steps = [row.split() for row in TAPE.splitlines()]
        report = {"requested_hidden": True, "require_display2": True}
        game_test.check_log(HIDDEN_LOG, steps, "jump", 120, report)
        self.assertTrue(report["display_checked"])
        self.assertEqual(report["window_ticks_checked"], 317)
        for sample in (
            LOG, LOG + CREATED + "\n" + CLOSED + "\n",
            HIDDEN_LOG.replace("DISPLAY2", "DISPLAY1"),
            HIDDEN_LOG.replace("matched=1", "matched=0"),
            HIDDEN_LOG.replace(CREATED, ""),
            HIDDEN_LOG.replace(CLOSED, ""),
            HIDDEN_LOG.replace("ticks=317", "ticks=0"),
            HIDDEN_LOG.replace("closed hidden=1", "closed hidden=0"),
            HIDDEN_LOG.replace("created hidden=1", "created hidden=0"),
            HIDDEN_LOG.replace(CREATED, CREATED + "\n" + CREATED),
            HIDDEN_LOG.replace(CREATED, CREATED + "\n" + CLOSED).removesuffix(CLOSED + "\n"),
            HIDDEN_LOG + "baseline device failure: hidden window check failed\n",
        ):
            with self.subTest(sample=sample), self.assertRaises(ValueError):
                game_test.check_log(sample, steps, "jump", 120, {"requested_hidden": True, "require_display2": True})
        with self.assertRaises(ValueError):
            game_test.check_log(HIDDEN_LOG, steps, "jump", 120, {})

    def test_hidden_without_monitor_constraint(self):
        steps = [row.split() for row in TAPE.splitlines()]
        report = {"requested_hidden": True, "require_display2": False}
        game_test.check_log(DEFAULT_LOG, steps, "jump", 120, report)
        self.assertFalse(report["display_checked"])
        self.assertEqual(report["window_ticks_checked"], 317)
        for sample in (
            LOG, HIDDEN_LOG, DEFAULT_LOG.replace("display=default", "display=guarded"),
            DEFAULT_LOG.replace(CLOSED, ""), DEFAULT_LOG.replace("ticks=317", "ticks=0"),
            DEFAULT_LOG + SHOWN + "\n", DEFAULT_LOG.replace("created hidden=1", "created hidden=0"),
            DEFAULT_LOG.replace("closed hidden=1", "closed hidden=0"),
            DEFAULT_LOG.replace("renderer setup=0", "renderer setup=4"),
            DEFAULT_LOG.replace("standard quit requested (deadline)", "standard quit requested (host/window)"),
            DEFAULT_LOG.replace("game-pad step=2", "game-pad step=3"),
            DEFAULT_LOG.replace("reason=missing_jump", "reason=no_action"),
        ):
            with self.subTest(sample=sample), self.assertRaises(ValueError):
                game_test.check_log(sample, steps, "jump", 120, {"requested_hidden": True})
        for request in ({}, {"requested_hidden": True, "require_display2": True}):
            with self.assertRaises(ValueError):
                game_test.check_log(DEFAULT_LOG, steps, "jump", 120, request)

    def test_final_device_and_request(self):
        log = "Device Name: Earlier adapter\nDriver Version: 1\n" + LOG
        self.assertEqual(game_test.renderer_device(log, None), {
            "requested_api": "auto", "chosen_api": "d3d12", "name": "Selected GPU",
            "vendor": "0x10DE", "driver_raw": "0x2000000010084C"})
        unknown = log.replace("0x10DE", "0x0").replace("0x2000000010084C", "0x0")
        device = game_test.renderer_device(unknown, None)
        self.assertIsNone(device["driver_raw"])
        self.assertIsNone(device["vendor"])
        explicit = log.replace("api=0", "api=2").replace("chosen_api=1", "chosen_api=2")
        self.assertEqual(game_test.renderer_device(explicit, "vulkan")["chosen_api"], "vulkan")
        for text, request in [
            (log, "d3d12"), (log.replace("requested_api=0", "requested_api=1"), None),
            (log.replace("renderer-device", "missing"), None), (log + log, None),
            (log.replace("original=0 chosen_api=1", "original=0 chosen_api=2"), None),
            (explicit.replace("chosen_api=2", "chosen_api=1"), "vulkan"),
            (explicit.replace("original=0", "original=1"), "vulkan"),
        ]:
            with self.subTest(request=request), self.assertRaises(ValueError):
                game_test.renderer_device(text, request)

    def test_roundtrip_receipt_keeps_map_boundaries(self):
        text = """baseline game-sample update=1 map=322 world=7 life=7 state=1 sy=0
baseline game-sample update=2 map=322 world=7 life=7 state=4 sy=-82
baseline game-sample update=0
baseline game-sample update=3 map=175 world=8 life=8 state=152 sy=-82
baseline game-sample update=4 map=175 world=8 life=8 state=4 sy=-82
baseline game-sample update=0
baseline game-sample update=5 map=322 world=9 life=9 state=4 sy=53
"""
        summary = {"action": "1", "samples": "7"}
        visits = game_test.route_facts(text, summary)["visits"]
        self.assertEqual([(v["map"], v["life"], v["motion_updates"]) for v in visits],
                         [(322, 7, 1), (175, 8, 1), (322, 9, 1)])
        with self.assertRaises(ValueError):
            game_test.route_facts(text.replace("update=4 map=175", "update=4 map=322"), summary)
        with self.assertRaises(ValueError):
            game_test.route_facts(text, {"action": "1", "samples": "6"})

    def test_optional_move_facts_use_pre_action_origin_and_bounded_changes(self):
        rows = """baseline game-sample update=5 ground=1 state=9 x=0 y=100 z=0
baseline game-sample update=6 ground=1 state=1 x=-8 y=-10 z=4
baseline game-sample update=7 ground=0 state=3 x=-7 y=-5 z=4 pressed=32768 released=0 sx=-27 sy=80
baseline game-sample update=8 ground=0 state=3 x=-6 y=-3 z=4 pressed=0 released=32768 sx=0 sy=0
baseline game-sample update=9 ground=1 state=1 x=-6 y=-10 z=1 pressed=0 released=0 sx=0 sy=0
"""
        facts = game_test.move_facts(rows, {"action": "2", "samples": "5"})
        self.assertEqual(facts["updates"], 3)
        self.assertEqual(facts["peak_above_start"], 7)
        inventory = rows.replace("update=6 ", "update=6 egg_valid=1 egg_type=1 blue_eggs=13 blue_hud_draws=4294967295 ")
        inventory = inventory.replace("update=9 ", "update=9 egg_valid=1 egg_type=1 blue_eggs=12 blue_hud_draws=2 ")
        extras = game_test.move_facts(inventory, {"action": "2", "samples": "5"})
        self.assertEqual(extras["start_blue_eggs"], 13)
        self.assertEqual(extras["end_blue_eggs"], 12)
        self.assertEqual(extras["blue_hud_returns"], 3)
        self.assertNotIn("blue_hud_returns", facts)
        self.assertEqual(facts["end_delta_xyz"], [2, 0, -3])
        self.assertEqual(facts["ground_changes"], [[0, 0], [2, 1]])
        self.assertEqual(facts["state_changes"], [[0, 3], [2, 1]])
        self.assertEqual(facts["pad_edges"], [
            dict(index=0, pressed=32768, released=0, sx=-27, sy=80),
            dict(index=1, pressed=0, released=32768, sx=0, sy=0)])
        self.assertFalse(facts["truncated"])
        extra = rows.splitlines()[2] + "\n"
        long = game_test.move_facts(rows + extra * 20, {"action": "2", "samples": "25"})
        self.assertTrue(long["truncated"])
        self.assertEqual(len(long["pad_edges"]), 16)
        self.assertIsNone(game_test.move_facts(rows, {"action": "0", "samples": "5"}))
        self.assertIsNone(game_test.move_facts(rows.replace("y=-3", "y=nan"), {"action": "2", "samples": "5"}))
        receipt = {}
        game_test.check_log(LOG + rows, [s.split() for s in TAPE.splitlines()], "jump", 120, receipt)
        self.assertIsNone(receipt["move_facts"])  # incomplete auxiliary rows do not score the move
        self.assertTrue(receipt["display_checked"])
        self.assertNotIn(game_test.DISPLAY, str(receipt))

    def test_sample_rows_require_explicit_tag_api_and_order(self):
        # Different players can publish adjacent events. Only ordinals must join.
        self.assertEqual(game_test.check_state_events(EVENTS, 1), 2)
        self.assertEqual(game_test.check_state_events(EVENTS.replace("tag=1", "tag=2"), 2), 2)
        self.assertEqual(game_test.check_state_events(LOG, None), 0)
        for rows, tag in [
            (EVENTS, None), ("", 1), (EVENTS, 2), (EVENTS.replace("api=1", "api=0"), 1),
            (EVENTS.replace("tag=1", "tag=3"), 1), (EVENTS.replace("tag=1", "tag=2", 1), 1),
            (EVENTS.replace("ordinal=2", "ordinal=3"), 1), (EVENTS.replace("ordinal=2", "ordinal=1"), 1),
            ("\n".join(reversed(EVENTS.splitlines())), 1), (EVENTS + "state-mod unknown", 1),
            (EVENTS.replace("current=12", "current=2147483648"), 1),
        ]:
            with self.subTest(rows=rows, tag=tag), self.assertRaises(ValueError):
                game_test.check_state_events(rows, tag)

    def test_state_sample_is_paired_and_checked_on_each_repeat(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            package = root / "build/state-mod/bt_state_sample.nrm"
            package.parent.mkdir(parents=True)
            player = root / "fake.exe"
            player.write_bytes(b"baseline scripted-audio requested_master_volume=0\0baseline game-test \0TOOIE_REQUIRED_DISPLAY_NAME\0--state-mod")
            seed = root / "seed.bin"
            seed.write_bytes(bytes(2048))
            script = root / "input.tape"
            script.write_text(TAPE, encoding="ascii")
            rom = root / "dummy"
            with rom.open("wb") as stream:
                stream.truncate(32 * 1024 * 1024)
            base = ["game_test.py", "--exe", str(player), "--rom", str(rom), "--seed", str(seed),
                    "--input-script", str(script), "--seconds", "120", "--game-test", "jump",
                    "--expect-failure", "missing_jump", "--repeat", "3"]
            opt_in = ["--state-mod", str(package), "--expect-tag", "1"]
            for options in [opt_in[:2], opt_in[2:], opt_in[:-1] + ["3"]]:
                with patch.object(sys, "argv", base + options), patch.object(subprocess, "Popen") as launch:
                    with self.assertRaises(SystemExit) as refused:
                        game_test.main()
                    self.assertEqual(refused.exception.code, 2)
                    launch.assert_not_called()

            def fake_player(command, **kwargs):
                profile = command[command.index("--profile-dir") + 1]
                profiles.append(profile)
                self.assertNotIn("--expect-tag", command)
                if fault == "disabled":
                    self.assertNotIn("--state-mod", command)
                else:
                    self.assertEqual(command[-2:], ["--state-mod", package])
                rows = EVENTS
                if len(profiles) == 2:
                    if fault == "missing":
                        rows = ""
                    elif fault == "changed":
                        package.write_bytes(b"changed")
                (profile / ".encore-profile").write_bytes(game_test.MARKER)
                (profile / "player.log").write_text(measured_log([(0, 0, 0)]) + rows, encoding="utf-8")
                child = Mock(pid=42)
                child.wait.return_value = 0
                return child

            for fault, code, calls in [("none", 0, 3), ("missing", 2, 2), ("changed", 2, 2), ("disabled", 2, 1)]:
                package.write_bytes(b"synthetic")
                profiles = []
                argv = base if fault == "disabled" else base + opt_in
                with self.subTest(fault=fault), patch.object(sys, "argv", argv), patch.object(
                        game_test, "ROOT", root), patch.object(game_test, "RUNS", root / fault), patch.object(
                        subprocess, "Popen", side_effect=fake_player):
                    self.assertEqual(game_test.main(), code)
                    self.assertEqual(len(profiles), calls)
                    if not code:
                        for profile in profiles:
                            receipt = json.loads((profile.parent / "receipt.json").read_text(encoding="utf-8"))
                            self.assertEqual(receipt["state_events_all_players"], 2)
                            self.assertEqual(receipt["inputs"]["state_mod"]["sha256"],
                                             hashlib.sha256(b"synthetic").hexdigest())

    def test_expected_failure_is_limited_to_the_jump_control(self):
        with patch.object(subprocess, "Popen") as launch:
            for case, reason in [("jump", "wrong_start"), ("jump", "unknown"), ("walk", "missing_walk")]:
                argv = ["game_test.py", "--game-test", case, "--expect-failure", reason, "--rom", "a",
                        "--seed", "b", "--input-script", "c", "--seconds", "120"]
                with patch.object(sys, "argv", argv), self.assertRaises(SystemExit) as refused:
                    game_test.main()
                self.assertEqual(refused.exception.code, 2)
            launch.assert_not_called()

    def test_camera_verdicts_are_distinct_from_unavailable_samples(self):
        steps = [line.split() for line in TAPE.splitlines()]
        for case in ("orbit", "zoom"):
            log = LOG.replace("case=jump", "case=" + case).replace("missing_jump", "missing_" + case)
            receipt = {}
            game_test.check_log(log, steps, case, 120, receipt)
            self.assertEqual(receipt["game_reason"], "missing_" + case)
            for reason in ("camera_unavailable", "pad_mismatch", "missing_recovery"):
                with self.assertRaises(ValueError):
                    game_test.check_log(log.replace("missing_" + case, reason), steps, case, 120, {})

    def test_missing_observations_are_incomplete_even_for_negative_control(self):
        steps = [line.split() for line in TAPE.splitlines()]
        for reason in ("no_action", "no_player", "incomplete", "sample_limit", "wrong_start", "discontinuity",
                       "missing_recovery", "unqualified", "missing_walk", "unknown"):
            with self.subTest(reason=reason), self.assertRaises(ValueError):
                game_test.check_log(LOG.replace("missing_jump", reason), steps, "jump", 120,
                                    {"expect_failure": "missing_jump"})

    def test_missing_or_invalid_evidence_cannot_pass_negative_control(self):
        steps = [line.split() for line in TAPE.splitlines()]
        for before, after in [
            ("failed=0", "failed=1"), ("written=0", "written=1"), ("closure=1", "closure=0"),
            ("name=control reads=1", "name=control reads=2"), ("name=village", "name=choose"),
            ("elapsed_ms=1001", "elapsed_ms=1"), ("complete step=4", "abort=quit step=3"),
            ("case=jump", "case=walk"), ("player imported save", "ignored"),
            ("(deadline)", "(host/window)"), ("game-test", "missing"),
            ("chosen_api=1", "chosen_api=0"), ("phase=hidden", "phase=shown"),
            ("step=1 kind", "step=2 kind"), ("step=0 kind", "omitted kind"),
            ("ms=1000 buttons", "ms=999 buttons"), ("buttons=8000", "buttons=0000"),
            ("reads=153", "reads=152"), ("x=0 y=0", "x=0 y=0.5"),
            ("kind=neutral", "kind=press"), ("x=0 y=0", "x=nan y=0"),
            ("step=1 kind", "step=1\nbaseline input-script step=1 kind"),
            ("game-pad step=2", "game-pad step=1"), ("game-pad step=0", "missing"),
            ("game-pad step=1", "game-pad step=1\ngame-pad step=1"),
            ("game-pad step=2 reads=1", "game-pad step=2 reads=2"),
            ("reads=31 buttons=8000", "reads=31 buttons=0000"),
            ("reads=1 buttons=0000 x=0", "reads=1 buttons=0000 x=0.5"),
            ("refresh=1", "refresh=0"), ("rr_option=1", "rr_option=0"),
            ("matched=1", "matched=0"), ("", "")]:
            with self.subTest(before=before):
                log = LOG.replace(before, after) if before else LOG + LOG
                with self.assertRaises(ValueError):
                    game_test.check_log(log, steps, "jump", 120, {"requested_rate": "display"})

    def test_replay_uses_normalized_port_reads_after_setup(self):
        action = "press turn 7 STICK_LEFT,STICK_Y=+33,C_LEFT,Z\n"
        tape = TAPE.replace("neutral control", action + "neutral control")
        steps = [line.split() for line in tape.splitlines()]
        log = LOG.replace("step=3", "step=4").replace("complete step=4", "complete step=5")
        log = log.replace("game-pad step=2", """game-pad step=2 reads=7 buttons=2002 x=-1 y=0.330000013
baseline game-pad step=3""")
        log = log.replace("steps=4", "steps=5").replace("reads=153", "reads=160")
        log = log.replace("step=2 kind=neutral", """step=2 kind=press name=turn ms=0 buttons=2002 x=-1 y=0.330000013
baseline input-script delivered name=turn reads=7 elapsed_ms=101
baseline input-script step=3 kind=neutral""")
        log = log.replace("=display", "=original").replace("refresh=1", "refresh=0").replace("rr_option=1", "rr_option=0")
        receipt = {"requested_rate": "original"}
        game_test.check_log(log, steps, "jump", 120, receipt)
        replay = game_test.replay_text(steps, receipt["deliveries"], "jump")
        self.assertEqual(replay, tape.replace(action, "press turn 7 Z,C_LEFT,STICK_X=-100,STICK_Y=33\n"))
        self.assertEqual(receipt["game_summary"]["samples"], "101")
        self.assertEqual(receipt["game_summary"]["action_us"], "16666")
        self.assertTrue(receipt["pad_returns_verified"])
        first = {"repeat": 2}
        turn, rest = (0x2002, -77, 25), (0, 0, 0)
        game_test.check_log(measured_log([turn, rest], log), steps, "jump", 120, first)
        game_test.check_log(measured_log([turn, turn, rest], log, read=35), steps, "jump", 120,
                            {"repeat": 2}, first)
        with self.assertRaisesRegex(ValueError, "Consumed controller sequence"):
            game_test.check_log(measured_log([(0x2002, -76, 25), rest], log), steps, "jump", 120,
                                {"repeat": 2}, first)
        self.assertIsNone(game_test.replay_text([steps[0], steps[-1]], [], "observe"))
        for wrong in ("0.33", "0.340000004", "-0.330000013"):
            with self.assertRaises(ValueError):
                game_test.check_log(log.replace("0.330000013", wrong), steps, "jump", 120, {})
        with self.assertRaisesRegex(ValueError, "host pad"):
            game_test.check_log(log.replace("reads=7 buttons=2002 x=-1", "reads=7 buttons=2002 x=1"),
                                steps, "jump", 120, {})

    def test_camera_axes_are_separate_and_replayed(self):
        tape = TAPE.replace("neutral control", "press camera 3 RIGHT_Y=-33,RIGHT_X=+100,STICK_LEFT,Z\nneutral control")
        steps = [line.split() for line in tape.splitlines()]
        log = LOG.replace("step=3", "step=4").replace("complete step=4", "complete step=5")
        log = log.replace("steps=4", "steps=5").replace("reads=153", "reads=156")
        log = log.replace("step=2 kind=neutral", """step=2 kind=press name=camera ms=0 buttons=2000 x=-1 y=0 rx=1 ry=-0.330000013
baseline input-script delivered name=camera reads=3 elapsed_ms=50
baseline input-script step=3 kind=neutral""")
        log = log.replace("game-pad step=2", """game-pad step=2 reads=3 buttons=2000 x=-1 y=0 rx=1 ry=-0.330000013
baseline game-pad step=3""")
        receipt = {}
        game_test.check_log(log, steps, "jump", 120, receipt)
        action, release = receipt["deliveries"][2:4]
        self.assertEqual((action["buttons"], action["x_percent"], action["y_percent"]), (0x2000, -100, 0))
        self.assertEqual((action["rx_percent"], action["ry_percent"]), (100, -33))
        self.assertEqual((release["rx_percent"], release["ry_percent"]), (0, 0))
        replay = game_test.replay_text(steps, receipt["deliveries"], "jump")
        self.assertEqual(replay.splitlines()[2], "press camera 3 Z,STICK_X=-100,RIGHT_X=100,RIGHT_Y=-33")
        self.assertEqual(replay.splitlines()[3], "neutral control 1")
        game_test.check_log(log, [row.split() for row in replay.splitlines()], "jump", 120, {})
        for old, new in [(" rx=1 ry=-0.330000013", ""), ("rx=1 ry=-0.330000013", "rx=1"),
                         ("reads=3 buttons=2000 x=-1 y=0 rx=1", "reads=3 buttons=2000 x=-1 y=0 rx=0"),
                         ("ry=-0.330000013", "ry=-0.33"),
                         ("step=3 reads=1 buttons=0000 x=0 y=0", "step=3 reads=1 buttons=0000 x=0 y=0 rx=0 ry=1")]:
            with self.subTest(new=new), self.assertRaises(ValueError):
                game_test.check_log(log.replace(old, new), steps, "jump", 120, {})
        with self.assertRaises(ValueError):
            game_test.require_neutral_control(steps)
        self.assertEqual(game_test.expected_state("press c 1 RIGHT_Y=-1".split()), (0, 0, 0, 0, -1))
        for invalid in ("hold c 1 RIGHT_X=5", "press c 1 RIGHT_X=10,RIGHT_X=1",
                        "press c 1 RIGHT_Y=101", "press c 1 RIGHT_Y=0", "press c 1 RIGHT_X=-0.5"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                game_test.expected_state(invalid.split())

    def test_repeat_reuses_first_replay_and_stops_at_first_divergence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            player = root / "player.exe"
            player.write_bytes(b"baseline scripted-audio requested_master_volume=0\0baseline game-test \0TOOIE_REQUIRED_DISPLAY_NAME")
            seed = root / "seed.bin"
            seed.write_bytes(bytes(2048))
            script = root / "source.tape"
            rom = root / "rom"
            with rom.open("wb") as stream:
                stream.truncate(32 * 1024 * 1024)
            argv = ["game_test.py", "--exe", str(player), "--rom", str(rom), "--seed", str(seed),
                    "--input-script", str(script), "--seconds", "120", "--game-test", "jump",
                    "--expect-failure", "missing_jump", "--repeat", "3"]
            original = TAPE.replace("neutral control", "neutral   control")

            def fake_player(command, **kwargs):
                profile = command[command.index("--profile-dir") + 1]
                self.assertNotIn(profile, profiles)
                profiles.append(profile)
                copied = command[command.index("--input-script") + 1]
                self.assertEqual(copied.read_text(encoding="ascii"), original if len(profiles) == 1 else TAPE)
                (profile / ".encore-profile").write_bytes(game_test.MARKER)
                log = measured_log([(0, 0, 0)] * len(profiles))
                if len(profiles) == 2:
                    if fault == "renderer":
                        log = log.replace("chosen_api=1", "chosen_api=2")
                    elif fault == "adapter":
                        log = log.replace("Selected GPU", "Different GPU")
                    elif fault == "driver":
                        log = log.replace("driver_raw=0x2000000010084C", "driver_raw=0x0")
                    elif fault == "missing_samples":
                        log = LOG
                    elif fault == "move":
                        log = log.replace("result=fail reason=missing_jump", "result=pass reason=ok")
                    elif fault == "input":
                        script.write_text(TAPE + "\n", encoding="ascii")
                (profile / "player.log").write_text(log, encoding="utf-8")
                child = Mock(pid=100 + len(profiles))
                child.wait.return_value = 0
                return child

            for fault, code, launches in [("none", 0, 3), ("renderer", 2, 2), ("move", 1, 2),
                                          ("adapter", 2, 2), ("driver", 2, 2), ("missing_samples", 2, 2),
                                          ("input", 2, 2), ("nonneutral", 2, 0)]:
                profiles = []
                tape = original if fault != "nonneutral" else TAPE.replace("neutral control 1", "press extra 1 B\nneutral control 1")
                script.write_text(tape, encoding="ascii")
                with self.subTest(fault=fault), patch.object(game_test, "RUNS", root / fault), patch.object(
                        sys, "argv", argv), patch.object(subprocess, "Popen", side_effect=fake_player):
                    self.assertEqual(game_test.main(), code)
                    self.assertEqual(len(profiles), launches)
                    for index, profile in enumerate(profiles):
                        result = json.loads((profile.parent / "receipt.json").read_text(encoding="utf-8"))
                        self.assertEqual(result["first_folder"], profiles[0].parent.name)
                        self.assertEqual(result["attempt"], index + 1)
                        if fault == "none":
                            self.assertEqual(result["consumed_changes"], [[0, 0, 0, 0, 0]])
                        if index:
                            self.assertEqual(result["inputs"]["replay"]["sha256"],
                                             hashlib.sha256(TAPE.encode("ascii")).hexdigest())
            for chord in ("A", "Z,A", "STICK_Y=+33", "RIGHT_X=-90", "RIGHT_Y=50"):
                tape = TAPE.replace("neutral control 1", f"press other 3 {chord}\nneutral control 1")
                with self.assertRaises(ValueError):
                    game_test.require_neutral_control([line.split() for line in tape.splitlines()])

    def test_fresh_runs_and_distinct_results(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            seed = root / "original.bin"
            seed.write_bytes(bytes(2048))
            tape = root / "input.tape"
            tape.write_text(TAPE, encoding="ascii")
            player = root / "mock.exe"
            player.write_bytes(b"baseline scripted-audio requested_master_volume=0\0baseline game-test \0TOOIE_REQUIRED_DISPLAY_NAME\0--game-rate\0--game-trot")
            rom = root / "dummy"
            with rom.open("wb") as stream:
                stream.truncate(32 * 1024 * 1024)
            argv = ["game_test.py", "--rom", str(rom), "--seed", str(seed), "--input-script", str(tape),
                    "--game-test", "jump", "--seconds", "120", "--exe", str(player), "--api", "d3d12",
                    "--rate", "display", "--toggle-trot"]
            profiles = set()

            def fake_player(command, **kwargs):
                if "--hidden" in sys.argv and "TOOIE_REQUIRED_DISPLAY_NAME" not in os.environ:
                    self.assertNotIn("TOOIE_REQUIRED_DISPLAY_NAME", kwargs["env"])
                else:
                    self.assertEqual(kwargs["env"]["TOOIE_REQUIRED_DISPLAY_NAME"], game_test.DISPLAY)
                self.assertEqual("--game-window" in command, "--hidden" in sys.argv)
                self.assertEqual("--game-details" in command, "--show-details" in sys.argv)
                if "--game-details" in command:
                    self.assertEqual(command[command.index("--game-details") + 1], "yes")
                if "--game-window" in command:
                    self.assertEqual(command[command.index("--game-window") + 1], "hidden")
                self.assertEqual(command[-6:], ["--api", "d3d12", "--game-rate", "display", "--game-trot", "toggle"])
                profile = command[command.index("--profile-dir") + 1]
                self.assertNotIn(profile, profiles)
                profiles.add(profile)
                self.assertFalse(list(profile.iterdir()))
                self.assertNotIn(seed, command)
                self.assertNotIn(tape, command)
                self.assertEqual((profile.parent / "seed.bin").read_bytes(), seed.read_bytes())
                (profile / ".encore-profile").write_bytes(game_test.MARKER)
                (profile / "player.log").write_text(log.replace("api=0", "api=1"), encoding="utf-8")
                if change_copy:
                    (profile.parent / "seed.bin").write_bytes(b"changed")
                return child

            with patch.object(game_test, "RUNS", root / "runs"), patch.object(
                    subprocess, "Popen", side_effect=fake_player):
                for reason, log, exit_code, change_copy, expected in [
                    ("missing_jump", LOG, 0, False, 0),
                    ("missing_jump", LOG.replace("result=fail reason=missing_jump", "result=pass reason=ok"), 0, False, 1),
                    ("missing_jump", LOG.replace("missing_jump", "wrong_start"), 0, False, 2),
                    ("missing_jump", LOG.replace("missing_jump", "unknown"), 0, False, 2),
                    (None, LOG, 0, False, 1),
                    (None, LOG.replace("result=fail reason=missing_jump", "result=pass reason=ok"), 0, False, 0),
                    ("missing_jump", LOG.replace("chosen_api=1", "chosen_api=2"), 0, False, 2),
                    ("missing_jump", LOG, 124, False, 2),
                    ("missing_jump", LOG, 0, True, 2)]:
                    with self.subTest(reason=reason, expected=expected):
                        child = Mock(pid=42)
                        child.wait.return_value = exit_code
                        extra = ["--expect-failure", reason] if reason else []
                        with patch.object(sys, "argv", argv + extra):
                            self.assertEqual(game_test.main(), expected)
                        child.kill.assert_not_called()
                receipts = list((root / "runs").glob("*/receipt.json"))
                self.assertEqual(len(receipts), 9)
                results = [json.loads(path.read_text(encoding="utf-8")) for path in receipts]
                self.assertEqual(sum(row["status"] == "expected_failure" for row in results), 1)
                for path, row in zip(receipts, results):
                    replay = path.with_name("replay.tape")
                    self.assertEqual(replay.exists(), row["replay_written"])
                    self.assertEqual(row["replay_written"], row["status"] != "incomplete")
                    if replay.exists():
                        self.assertEqual(replay.read_bytes(), TAPE.encode("ascii"))
                        self.assertEqual(row["replay_sha256"], hashlib.sha256(replay.read_bytes()).hexdigest())
                self.assertEqual(seed.read_bytes(), bytes(2048))
                with patch.object(sys, "argv", argv + ["--show-details", "--expect-failure", "missing_jump"]):
                    prior = len(profiles)
                    self.assertEqual(game_test.main(), 2)
                    self.assertEqual(len(profiles), prior)  # Missing player support.
                    player.write_bytes(player.read_bytes() + b"\0--game-details")
                    log, change_copy = LOG, False
                    self.assertEqual(game_test.main(), 0)
                    self.assertEqual(len(profiles), prior + 1)
                with patch.object(sys, "argv", argv + ["--hidden", "--expect-failure", "missing_jump"]), patch.dict(os.environ):
                    os.environ.pop("TOOIE_REQUIRED_DISPLAY_NAME", None)
                    count = len(profiles)
                    self.assertEqual(game_test.main(), 2)  # Old player must never be launched.
                    self.assertEqual(len(profiles), count)
                    player.write_bytes(player.read_bytes() + b"\0--game-window\0baseline game-window phase=closed ")
                    self.assertEqual(game_test.main(), 2)  # Old hidden build required DISPLAY2.
                    self.assertEqual(len(profiles), count)
                    player.write_bytes(player.read_bytes() + b"\0baseline game-window phase=created hidden=1 display=")
                    log, change_copy = DEFAULT_LOG, False
                    self.assertEqual(game_test.main(), 0)
                    self.assertEqual(len(profiles), count + 1)
                    os.environ["TOOIE_REQUIRED_DISPLAY_NAME"] = game_test.DISPLAY
                    log = HIDDEN_LOG
                    self.assertEqual(game_test.main(), 0)
                    self.assertEqual(len(profiles), count + 2)
                    os.environ["TOOIE_REQUIRED_DISPLAY_NAME"] = r"\\.\DISPLAY1"
                    with self.assertRaises(SystemExit) as refused:
                        game_test.main()
                    self.assertEqual(refused.exception.code, 2)
                    self.assertEqual(len(profiles), count + 2)


if __name__ == "__main__":
    unittest.main()
