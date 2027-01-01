"""Run with python -B tests/check_opening_test.py. No game or profile required."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/dev"))
from check_opening import TAPE, check


def fixture(supply=(True, True), legacy=False):
    lines = [
        "baseline condition=player run=1 bounded_seconds=180 manual=0 render_mode=original",
        r"baseline required-display phase=hidden required=\\.\DISPLAY2 matched=1",
        r"baseline required-display phase=shown required=\\.\DISPLAY2 matched=1",
        "baseline start_game requested after initial VI; input=shared-mapper",
        "baseline input-script load path=test steps=10 checkpoint=terminal run_bound=explicit-seconds",
        "baseline input-script start=first-port0-read",
    ]
    for i, (kind, name, ms, buttons) in enumerate(TAPE):
        lines.append(f"baseline input-script step={i} kind={kind} name={name} ms={ms} buttons={buttons} x=0 y=0")
        lines.append(f"baseline input-script delivered name={name} reads=5 elapsed_ms={ms}")
    lines += [
        "baseline input-script complete step=10 reads=5 elapsed_ms=156000 neutral_latch=1",
        "baseline standard quit requested (deadline)",
        "baseline saver receipt: runtime_returned=1 saver_joined=1 closure=1 written=6 persisted=6 failed=0 confirmed=1",
        "baseline terminal: RDRAM released by the runtime; returning; closure=1; save generation confirmation is separate",
    ]
    wall = chunks = other = last = 0

    def row(phase, scene, delay, submitted, queue=960):
        nonlocal wall, chunks, other, last
        wall += delay
        chunks += submitted
        if submitted:
            last = wall - 1
        if phase == "return":
            other += submitted
        # First wait crosses Count wrap. Service returns 1.5 ms after its target.
        count = (2**32 - 60_000_000 + round(wall * 46.875)) % 2**32
        timing = "elapsed_raw=200000 goal_raw=1200000" if phase == "positive" else "elapsed_raw=0 goal_raw=0"
        worker = "" if legacy else f"other_worker_chunks={other} "
        lines.append(f"opening phase={phase} last_map={scene} count={count} {timing} sweeps=0 "
                     f"thread=6 priority=20 wall_us={wall} speed=1 revision=0 hz=48000 queued_frames={queue} "
                     f"playing=1 master=100 music=100 generation=2 offered={chunks*960} kept={chunks*960} "
                     f"chunks={chunks} nonzero_chunks={chunks} {worker}last_submit_us={last}")

    row("frame", "A1", 1000, 1)
    row("frame", "A1", 1000000, 50)
    for src, dst, feeds in zip(("A1", "A8"), ("A8", "A2"), supply):
        row("load", src, 100, 0)
        row("call", src, 200000, 10)
        row("positive", src, 20, 0)
        row("return", src, 1001500, 50 if feeds else 0, 960 if feeds else 0)
        row("frame", dst, 10000, 1)
        row("frame", dst, 1000000, 50)
    lines.append("opening rows=14 invalid=0")
    return "\n".join(lines)


def hidden_fixture(guarded=False):
    lines = fixture().splitlines()
    condition, guard, _, start, load = lines[:5]
    mode = "guarded" if guarded else "default"
    return "\n".join([
        load, condition.replace("player run", "player api=0 run"), "player ROM accepted: synthetic",
        *([guard] if guarded else []),
        f"baseline game-window phase=created hidden=1 display={mode}",
        "baseline renderer-device requested_api=0 chosen_api=1 vendor=0x10DE driver_raw=0x0 name=Test",
        "baseline renderer setup=0 original=0 chosen_api=1",
        start, *lines[5:], "baseline game-window phase=closed hidden=1 ticks=89",
    ])


class OpeningTest(unittest.TestCase):
    def test_silent_output_still_requires_game_production(self):
        marked = "baseline scripted-audio requested_master_volume=0\n" + hidden_fixture()
        with self.assertRaises(ValueError):
            check(marked, require_hidden=True)
        check(marked.replace("master=100", "master=0"), require_hidden=True)

    def test_visible_and_hidden_placements_are_distinct(self):
        self.assertIn("DISPLAY2 verified", check(fixture())[0])
        with self.assertRaises(ValueError):
            check(fixture(), require_hidden=True)
        summary = check(hidden_fixture(), require_hidden=True)[0]
        self.assertIn("default placement", summary)
        self.assertNotIn("DISPLAY2", summary)
        self.assertIn("89 checked ticks", summary)
        guarded = hidden_fixture(True)
        self.assertIn("verified DISPLAY2", check(guarded, require_hidden=True)[0])
        for sample in (guarded.replace("display=guarded", "display=default"),
                       guarded.replace("DISPLAY2", "DISPLAY1"),
                       guarded.replace("matched=1", "matched=0"),
                       guarded.replace("phase=hidden", "phase=shown"),
                       hidden_fixture().replace("display=default", "display=guarded")):
            with self.subTest(sample=sample), self.assertRaises(ValueError):
                check(sample)

    def test_hidden_needs_real_setup_order_and_closure(self):
        log = hidden_fixture()
        close = log.splitlines()[-1]
        for old, new in [
            ("phase=created hidden=1", "phase=created hidden=0"),
            ("phase=closed hidden=1", "phase=closed hidden=0"),
            ("ticks=89", "ticks=0"), (close, ""), (close, close + "\n" + close),
            ("player ROM accepted:", "player imported save seed\nplayer ROM accepted:"),
            ("baseline renderer setup=0", "baseline renderer setup=4"),
            ("api=0 run=1", "api=2 run=1"),
            ("baseline renderer-device", "missing device"),
            ("phase=created", "phase=missing"),
            ("baseline game-window phase=created", "baseline device failure\nbaseline game-window phase=created"),
        ]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                check(log.replace(old, new, 1))
        early = log.removesuffix(close).replace("baseline terminal:", close + "\nbaseline terminal:")
        with self.assertRaises(ValueError):
            check(early)

    def test_supply_and_stock_are_exclusive(self):
        check(fixture())
        with self.assertRaises(ValueError):
            check(fixture(), drain=True)
        for legacy in (False, True):
            stock = fixture((False, False), legacy)
            check(stock, drain=True)
            with self.assertRaises(ValueError):
                check(stock)
        for mode in (False, True):
            with self.assertRaises(ValueError):
                check(fixture((True, False)), mode)

    def test_incomplete_or_inconsistent_evidence(self):
        log = fixture()
        for old, new in [
            ("other_worker_chunks=50", "other_worker_chunks=0"),
            ("phase=positive", "phase=satisfied"), ("last_map=A2", "last_map=B0"),
            ("invalid=0", "invalid=1"), ("revision=0", "revision=1"), ("speed=1", "speed=2"),
            ("playing=1", "playing=0"), ("goal_raw=1200000", "goal_raw=1400000"),
            ("phase=return last_map=A1 count=", "phase=return last_map=A1 count=1"),
            ("matched=1", "matched=0"), ("persisted=6", "persisted=5"),
            ("name=choose_empty", "name=wrong"), ("neutral_latch=1", "neutral_latch=0"),
            ("opening rows=", "baseline runtime error\nopening rows="),
            ("opening rows=", "baseline input-script abort=late\nopening rows="),
        ]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                check(log.replace(old, new, 1))


if __name__ == "__main__":
    unittest.main()
