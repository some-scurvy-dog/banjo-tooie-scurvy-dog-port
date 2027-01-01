"""Run a player QA case with a fresh profile and private receipt per attempt.

BK ec859632's recomp_api.cpp:49-61,213-232 supplies device input, while
patches/note_saving.c:395-419 and jinjo_saving.c:368-375 observe gameplay in
guest owners. This Tooie-only tool checks the player's separate receipts.
It never supplies game state or infers a move from a delivered button.
BK init_patches.c:15-29 and note_saving.c:395-413 emit guest events. Here
the optional sample reports all players' state commits to the host log.
Those events cannot establish the identity or actions of the controlled player.
BK recomp_api.cpp:213-232 supplies filtered right-stick values, while guest
camera_and_axis_inversion_patches.c:104-150 decides when to apply them. These
Tooie QA steps reproduce host values only. A camera result needs its own evidence.
"""

import argparse
import hashlib
import json
import math
import mmap
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
PLAYER = ROOT / "build/windows-dev/baseline/player-bin/BanjoTooieScurvyDogPort.exe"
RUNS = ROOT / "local/scratch/game_tests"
MARKER = b"Banjo-Tooie: Encore profile v1\n"
DISPLAY = r"\\.\DISPLAY2"
MOVE_FAILURES = {
    "jump": "missing_jump", "neutral": "not_stationary", "walk": "missing_walk",
    "flip": "missing_flip", "buster": "missing_buster", "trot": "missing_trot",
    "orbit": "missing_orbit", "zoom": "missing_zoom",
    "egg": "missing_egg", "crouch": "crouch_mismatch", "roundtrip": "missing_roundtrip",
}
BUTTONS = {
    "A": 0x8000, "B": 0x4000, "Z": 0x2000, "START": 0x1000,
    "D_UP": 0x0800, "D_DOWN": 0x0400, "D_LEFT": 0x0200, "D_RIGHT": 0x0100,
    "L": 0x0020, "R": 0x0010, "C_UP": 8, "C_DOWN": 4, "C_LEFT": 2, "C_RIGHT": 1,
}
DIRECTIONS = {"STICK_UP": ("Y", 100), "STICK_DOWN": ("Y", -100),
              "STICK_LEFT": ("X", -100), "STICK_RIGHT": ("X", 100)}


def expected_state(step):
    buttons = 0
    axes = {}
    if step[0] in ("hold", "press"):
        if len(step) != 4:
            raise ValueError("Missing button chord")
        for token in step[3].split(","):
            if token in BUTTONS:
                if buttons & BUTTONS[token]:
                    raise ValueError(f"Duplicate button {token}")
                buttons |= BUTTONS[token]
                continue
            if token in DIRECTIONS:
                axis, percent = DIRECTIONS[token]
            else:
                match = re.fullmatch(r"(STICK|RIGHT)_([XY])=([+-]?\d+)", token)
                if not match or (match[1] == "RIGHT" and step[0] != "press"):
                    raise ValueError(f"Unknown control {token}")
                axis = ("R" if match[1] == "RIGHT" else "") + match[2]
                percent = int(match[3])
            if axis in axes or abs(percent) > 100:
                raise ValueError(f"Invalid or duplicate stick axis {axis}")
            axes[axis] = percent
        if not buttons and not any(axes.values()):
            raise ValueError("Use neutral for an all-zero read")
    return buttons, axes.get("X", 0), axes.get("Y", 0), axes.get("RX", 0), axes.get("RY", 0)


def logged_percent(text):
    # input.hpp divides by 100.0f; devices.cpp prints that binary32 value with %.9g.
    value = float(text)
    if not -1 <= value <= 1:
        raise ValueError("Stick outside normalized range")
    percent = round(value * 100)
    binary32 = struct.unpack("f", struct.pack("f", percent / 100))[0]
    if value != float(format(binary32, ".9g")):
        raise ValueError("Stick is not a logged whole percentage")
    return percent


LOGGED_STATE = r"buttons=([a-fA-F0-9]{4}) x=(\S+) y=(\S+)(?: rx=(\S+) ry=(\S+))?"


def logged_state(match):
    return (int(match[1], 16), logged_percent(match[2]), logged_percent(match[3]),
            logged_percent(match[4] or "0"), logged_percent(match[5] or "0"))


def replay_text(steps, deliveries, case):
    gates = [i for i, step in enumerate(steps) if step[0] == "await_ready"]
    if not gates and case == "observe":
        return None
    if len(gates) != 1 or gates[0] >= len(steps) - 2:
        raise ValueError("Expected one readiness gate followed by a measured action")
    lines = [" ".join(step) for step in steps[:gates[0] + 1]]
    for row in deliveries[gates[0] + 1:-1]:
        controls = [name for name, mask in BUTTONS.items() if row["buttons"] & mask]
        for key, name in (("x", "STICK_X"), ("y", "STICK_Y"), ("rx", "RIGHT_X"), ("ry", "RIGHT_Y")):
            percent = row[key + "_percent"]
            if percent:
                controls.append(f"{name}={percent}")
        action = f"{row['name']} {row['reads']}"
        lines.append(f"press {action} {','.join(controls)}" if controls else f"neutral {action}")
    lines.append(" ".join(steps[-1]))
    return "\n".join(lines) + "\n"


def require_neutral_control(steps):
    if any("RIGHT_" in field for step in steps for field in step[3:]):
        raise ValueError("Negative jump control cannot request camera input")
    gates = [i for i, step in enumerate(steps) if step[0] == "await_ready"]
    if len(gates) != 1 or gates[0] >= len(steps) - 2:
        raise ValueError("A negative control needs a readiness gate and neutral action")
    for step in steps[gates[0] + 1:-1]:
        if step[0] != "neutral" or len(step) != 3:
            raise ValueError("Negative jump control allows only neutral steps after await_ready")


def fingerprint(path):
    before = path.stat()
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    after = path.stat()
    if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
        raise ValueError(f"Input changed during read: {path.name}")
    return dict(sha256=digest.hexdigest(), size=after.st_size, mtime_ns=after.st_mtime_ns)


def check_state_events(log, tag):
    count = 0
    for line in log.splitlines():
        if not line.startswith("state-mod"):
            continue
        if tag is None:
            raise ValueError("State sample reported events without opt-in")
        count += 1
        event = re.fullmatch(r"state-mod tag=([12]) api=1 ordinal=([1-9][0-9]*) "
                             r"previous=(-?[0-9]+) current=(-?[0-9]+)", line)
        if not event or int(event[1]) != tag or int(event[2]) != count:
            raise ValueError(f"Unexpected state sample event at ordinal {count}")
        if not all(-2147483648 <= int(value) <= 2147483647 for value in event.group(3, 4)):
            raise ValueError(f"Invalid state ID at ordinal {count}")
    if tag is not None and not count:
        raise ValueError("No state sample events")
    return count


def renderer_device(log, requested_api):
    # Earlier driver banners can describe a device that RT64 replaced.
    rows = [line for line in log.splitlines() if line.startswith((
        "baseline condition=", "baseline renderer-device ", "baseline renderer setup="))]
    if len(rows) != 3:
        raise ValueError("Missing or repeated renderer selection")
    start = re.fullmatch(r"baseline condition=player api=([012]) .*", rows[0])
    device = re.fullmatch(
        r"baseline renderer-device requested_api=([012]) chosen_api=([12]) "
        r"vendor=(0x[0-9A-F]{1,8}) driver_raw=(0x[0-9A-F]{1,16}) name=(.+)", rows[1])
    success = re.fullmatch(r"baseline renderer setup=0 original=0 chosen_api=([12])", rows[2])
    if not (start and device and success):
        raise ValueError("Missing successful renderer selection")
    requested, chosen, vendor, driver, name = device.groups()
    api = {"0": "auto", "1": "d3d12", "2": "vulkan"}
    if (start[1] != requested or success[1] != chosen or requested not in ("0", chosen)
            or api[requested] != (requested_api or "auto")):
        raise ValueError("Requested or selected renderer mismatch")
    return dict(requested_api=api[requested], chosen_api=api[chosen], name=name,
                vendor=vendor if int(vendor, 16) else None, driver_raw=driver if int(driver, 16) else None)


def consumed_changes(log, summary_text, case, camera):
    """Observed values in update order. No assumption about reads per update.

    BK's selected frontend (d0d90ba4, input_state.cpp:34-44 and profiles.cpp:374-414)
    separates device sampling and mapping. Tooie's guest owns the consumed bytes.
    This QA comparison uses those observations, never an emulator movie clock.
    """
    markers = re.findall(r" (reads|samples|action)=(\S+)", summary_text)
    summary = dict(markers)
    if (len(markers) != 3 or len(summary) != 3 or
            any(not re.fullmatch(r"[0-9]+", value) for value in summary.values())):
        raise ValueError("Missing or ambiguous game sample markers")
    first, count = int(summary["action"]), int(summary["samples"])
    lines = [line for line in log.splitlines() if line.startswith(("baseline game-sample", "baseline game-test "))]
    if (not 0 < first < count <= 65536 or len(lines) != count + 1 or
            not lines[-1].startswith("baseline game-test ")):
        raise ValueError("Unaccounted or misplaced game samples")

    changes = []
    previous_update = 0
    for index, line in enumerate(lines[:-1]):
        fields = line.split()
        row = dict(field.split("=", 1) for field in fields[2:])
        if fields[:2] != ["baseline", "game-sample"] or len(row) != len(fields) - 2:
            raise ValueError("Malformed or duplicate game sample fields")

        def number(key, low=0, high=1):
            text = row.get(key, "")
            if not re.fullmatch(r"-?[0-9]+", text) or not low <= int(text) <= high:
                raise ValueError(f"Missing or invalid game sample {key}")
            return int(text)

        update = number("update", 0, 0xffffffff)
        ground = number("ground")
        current = number("current", 0, 65535)
        sx, sy = number("sx", -128, 127), number("sy", -128, 127)
        raw = number("raw", 0, 65535)
        responded = number("responded")
        stick = rx = ry = 0
        if camera or any(key in row for key in ("stick", "rx", "ry")):
            stick = number("stick")
            rx, ry = logged_percent(row.get("rx", "")), logged_percent(row.get("ry", ""))
            if not stick and (rx or ry):
                raise ValueError("Unexpected right-stick motion")
        if index < first - 1:
            continue
        if not update:
            # Run::observe emits one empty record at invalidation. Never
            # collapse it into adjacent neutral player updates.
            if (case != "roundtrip" or not previous_update or index == count - 1 or
                    any((responded, raw, current, sx, sy, ground, stick, rx, ry))):
                raise ValueError("Unexpected invalidation in measured samples")
            if changes and changes[-1] is None:
                raise ValueError("Consecutive map invalidations")
            changes.append(None)
            continue
        next_update = 1 if previous_update == 0xffffffff else previous_update + 1
        if not responded or raw != current or (previous_update and update != next_update):
            raise ValueError("Missing controller response or discontinuous game samples")
        previous_update = update
        if stick != int(camera):
            raise ValueError("Wrong right-stick availability")
        pad = (current, sx, sy, rx, ry)
        if index in (first - 1, count - 1) and (not ground or any(pad)):
            raise ValueError("Expected grounded neutral action boundaries")
        if index >= first and (not changes or changes[-1] != pad):
            # A retained neutral update before the first changed input has
            # already been checked at the start. It carries no new edge.
            if changes or any(pad) or index == count - 1:
                changes.append(pad)
    if changes.count(None) != (2 if case == "roundtrip" else 0):
        raise ValueError("Wrong number of measured map invalidations")
    return changes


def route_facts(log, summary):
    """Keep the three coordinate systems separate. A map change alone never scores."""
    rows = [line for line in log.splitlines() if line.startswith("baseline game-sample ")]
    first = int(summary["action"])
    if not 0 < first < len(rows) or len(rows) != int(summary["samples"]):
        raise ValueError("Incomplete route samples")
    visits = []
    current = None
    for line in rows[first - 1:]:
        row = dict(re.findall(r" (\w+)=(\S+)", line))
        if not int(row["update"]):
            if current is None:
                raise ValueError("Unexpected route invalidation")
            current = None
            continue
        identity = {name: int(row[name]) for name in ("map", "world", "life")}
        if current is None:
            if len(visits) >= 3:
                raise ValueError("Unexpected additional map visit")
            current = dict(identity, rows=0, motion_updates=0)
            visits.append(current)
        if any(current[key] != value for key, value in identity.items()):
            raise ValueError("Changed player without invalidation")
        current["rows"] += 1
        if int(row["state"]) == 4 and int(row["sy"]):
            current["motion_updates"] += 1
    if len(visits) != 3 or current is None:
        raise ValueError("Expected an outward visit and a return")
    return {"visits": visits}


def move_facts(log, summary):
    # Run::read records the index of the first measured update. Use the last
    # pre-action update as the origin. No inference about pad read frequency.
    try:
        first = int(summary["action"])
        rows = [line for line in log.splitlines() if line.startswith("baseline game-sample ")]
        if len(rows) != int(summary["samples"]) or not 0 < first < len(rows):
            return None
        facts = dict(updates=len(rows) - first, ground_changes=[], state_changes=[], pad_edges=[],
                     truncated=False)

        def append(key, item):
            if len(facts[key]) < 16:
                facts[key].append(item)
            else:
                facts["truncated"] = True

        for index, line in enumerate(rows[first - 1:], start=-1):
            row = dict(re.findall(r" (\w+)=(\S+)", line))
            x, y, z = (float(row[key]) for key in ("x", "y", "z"))
            if not all(map(math.isfinite, (x, y, z))) or not int(row["update"]):
                return None
            ground, state = int(row["ground"]), int(row["state"])
            if index == -1:
                x0, y0, z0 = x, y, z
                peak = y
                facts.update(start_ground=ground, start_state=state)
                if row.get("egg_valid") == "1":
                    facts.update(start_blue_eggs=int(row["blue_eggs"]), start_egg_type=int(row["egg_type"]))
                    initial_draws = int(row["blue_hud_draws"])
            else:
                peak = max(peak, y)
                if ground != prior_ground:
                    append("ground_changes", [index, ground])
                if state != prior_state:
                    append("state_changes", [index, state])
                pressed, released = int(row["pressed"]), int(row["released"])
                if pressed or released:
                    append("pad_edges", dict(index=index, pressed=pressed, released=released,
                                            sx=int(row["sx"]), sy=int(row["sy"])))
            prior_ground, prior_state = ground, state
        delta = [x - x0, y - y0, z - z0]
        if not all(map(math.isfinite, [peak - y0, *delta])):
            return None
        if "start_blue_eggs" in facts and row.get("egg_valid") == "1":
            facts.update(end_blue_eggs=int(row["blue_eggs"]),
                         blue_hud_returns=(int(row["blue_hud_draws"]) - initial_draws) % (1 << 32))
        facts.update(peak_above_start=round(peak - y0, 6), end_delta_xyz=[round(v, 6) for v in delta])
        return facts
    except (KeyError, ValueError, OverflowError):
        return None


def check_log(log, steps, case, seconds, receipt, first=None):
    receipt["state_events_all_players"] = check_state_events(log, receipt.get("expect_tag"))
    if receipt.get("expect_failure"):
        require_neutral_control(steps)
    def one(pattern, label):
        matches = re.findall("^" + pattern + "$", log, re.MULTILINE)
        if len(matches) != 1:
            raise ValueError(f"Missing or duplicate {label}")
        return matches[0]

    for line in log.splitlines():
        if line.startswith(("baseline runtime error", "baseline hard deadline",
                            "baseline required stop", "baseline device failure",
                            "baseline input-script abort=", "baseline missing-link")):
            raise ValueError(line)
    if one(r"baseline scripted-audio requested_master_volume=(.+)", "script audio setting") != "0":
        raise ValueError("Script audio was not muted")
    receipt["requested_master_volume"] = 0
    one(r"player ROM accepted: .+", "ROM acceptance")
    one(r"player imported save .+", "seed import")
    mode = one(rf"baseline condition=player .* bounded_seconds={seconds} manual=0 .* render_mode=(display|original)",
               "bounded QA mode")
    receipt["render_mode"] = mode
    if receipt.get("requested_rate"):
        expected = "1" if receipt["requested_rate"] == "display" else "0"
        selected, refresh, runtime_rate = one(
            r"baseline renderer-settings mode=(display|original) refresh=(\d+) presentation=\d+ "
            r"comparison=0 setup=0 rt64_setup=0 rr_option=(\d+) rr_manual_value=\d+ vi_original_rate=unobserved",
            "renderer rate settings")
        if mode != receipt["requested_rate"] or (selected, refresh, runtime_rate) != (mode, expected, expected):
            raise ValueError("Requested game rate mode was not selected")
    placements = re.findall(r"^baseline required-display phase=(\S+) required=(\S+) .* matched=(\d+)$",
                            log, re.MULTILINE)
    hidden = receipt.get("requested_hidden", False)
    guarded = not hidden or receipt.get("require_display2", False)
    expected = [("hidden", DISPLAY, "1")] if guarded else []
    if not hidden:
        expected.append(("shown", DISPLAY, "1"))
    if placements != expected or len(placements) != log.count("baseline required-display "):
        raise ValueError("Missing or unexpected checked DISPLAY2 placement")
    window_rows = [line for line in log.splitlines() if line.startswith("baseline game-window ")]
    if hidden:
        placement = "guarded" if guarded else "default"
        if len(window_rows) != 2 or window_rows[0] != f"baseline game-window phase=created hidden=1 display={placement}":
            raise ValueError("Missing or unexpected hidden window checks")
        closed = re.fullmatch(r"baseline game-window phase=closed hidden=1 ticks=([1-9][0-9]*)", window_rows[1])
        setup = log.index("baseline required-display phase=hidden ") if guarded else log.index("player imported save ")
        if not closed or not (setup < log.index(window_rows[0]) <
                              log.find("baseline renderer setup=") < log.find("baseline terminal: ") <
                              log.index(window_rows[1])):
            raise ValueError("Hidden window checks failed or incomplete")
        receipt["window_ticks_checked"] = int(closed[1])
    elif window_rows:
        raise ValueError("Unexpected hidden game test")
    receipt["display_checked"] = guarded
    receipt["renderer_device"] = renderer_device(log, receipt.get("requested_api"))
    receipt["chosen_api"] = receipt["renderer_device"]["chosen_api"]
    one(r"baseline start_game requested after initial VI; .*", "game start")
    one(r"baseline standard quit requested \(deadline\)", "standard bounded quit")
    one(r"baseline terminal: RDRAM released by the runtime; returning; closure=1; .*", "worker closure")
    written, persisted = one(
        r"baseline saver receipt: runtime_returned=1 saver_joined=1 closure=1 "
        r"written=(\d+) persisted=(\d+) failed=0 confirmed=1", "successful saver closure")
    if written != persisted:
        raise ValueError("Unconfirmed save generation")
    receipt["persisted_generation"] = int(persisted)

    prefix = "baseline input-script "
    one(prefix + rf"load .* steps={len(steps)} checkpoint=terminal run_bound=explicit-seconds", "script load")
    one(prefix + "start=first-port0-read", "first read")
    last_reads = one(prefix + rf"complete step={len(steps)} reads=(\d+) elapsed_ms=\d+ neutral_latch=1",
                     "script completion")
    rows = [line[len(prefix):] for line in log.splitlines()
            if line.startswith((prefix + "step=", prefix + "delivered "))]
    if len(rows) != 2 * len(steps):
        raise ValueError("Missing or extra script entries or deliveries")
    pads = [line for line in log.splitlines() if line.startswith("baseline game-pad ")]
    if len(pads) != len(steps):
        raise ValueError("Missing or extra host pad returns")
    receipt["deliveries"] = []
    for index, step in enumerate(steps):
        kind, name, duration = step[:3]
        amount = int(duration)
        ms = 0 if kind in ("press", "neutral") else amount
        entry = re.fullmatch(
            rf"step={index} kind={re.escape(kind)} name={re.escape(name)} ms={ms} " + LOGGED_STATE,
            rows[2 * index])
        delivered = re.fullmatch(rf"delivered name={re.escape(name)} reads=(\d+) elapsed_ms=(\d+)",
                                 rows[2 * index + 1])
        if not entry or not delivered:
            raise ValueError(f"Wrong script entry or delivery for {name}")
        state = logged_state(entry)
        if state != expected_state(step):
            raise ValueError(f"Wrong button or stick state for {name}")
        count, elapsed = int(delivered[1]), int(delivered[2])
        if step[0] in ("press", "neutral"):
            valid = count == amount
        elif step[0] == "await_ready":
            valid = count >= 1
        else:
            valid = count >= 2 and elapsed >= amount
        if not valid:
            raise ValueError(f"Wrong delivery for {name}: reads={count} elapsed_ms={elapsed}")
        pad = re.fullmatch(rf"baseline game-pad step={index} reads={count} " + LOGGED_STATE, pads[index])
        if not pad or logged_state(pad) != state:
            raise ValueError(f"Wrong host pad return for {name}")
        buttons, x, y, rx, ry = state
        receipt["deliveries"].append(dict(kind=kind, name=name, reads=count, elapsed_ms=elapsed,
                                          buttons=buttons, x_percent=x, y_percent=y,
                                          rx_percent=rx, ry_percent=ry))
    receipt["pad_returns_verified"] = True
    if int(last_reads) != receipt["deliveries"][-1]["reads"]:
        raise ValueError("Wrong checkpoint read count")

    observed_case, result, reason, summary = one(
        r"baseline game-test case=(\S+) result=(pass|fail) reason=(\S+)(.*)", "game result")
    if observed_case != case:
        raise ValueError("Wrong game case")
    receipt.update(game_result=result, game_reason=reason)
    receipt["game_summary"] = dict(re.findall(r" (reads|samples|action|action_us|action_presents)=(\S+)", summary))
    receipt["move_facts"] = move_facts(log, receipt["game_summary"])
    reads = receipt["game_summary"].get("reads")
    if reads is not None and int(reads) != sum(row["reads"] for row in receipt["deliveries"]):
        raise ValueError("Game read count differs from total deliveries")
    if result == "fail" and reason != MOVE_FAILURES.get(case):
        raise ValueError(f"Move could not be evaluated: {reason}")
    if result == "pass" and reason != "ok":
        raise ValueError(f"Unexpected game success reason: {reason}")
    if case == "roundtrip" and result == "pass":
        try:
            receipt["move_facts"] = route_facts(log, receipt["game_summary"])
        except KeyError as error:
            raise ValueError("Missing route observation") from error
    if receipt.get("repeat", 1) > 1 and case != "observe":
        camera = any(row["rx_percent"] or row["ry_percent"] for row in receipt["deliveries"])
        receipt["consumed_changes"] = consumed_changes(log, summary, case, camera)
        if first and receipt["consumed_changes"] != first["consumed_changes"]:
            raise ValueError("Consumed controller sequence differs from first run")


def run(args, folder, receipt, first=None, shared_inputs=None):
    paths = {key: getattr(args, key).resolve(strict=True) for key in ("exe", "rom", "seed", "input_script")}
    paths["runner"] = Path(__file__).resolve()
    if args.state_mod:
        # Limit opt-in to the trusted local B4 build. Its filename and digest
        # identify this run; neither proves that an unknown package is safe.
        package = args.state_mod.resolve(strict=True)
        if package != ROOT / "build/state-mod/bt_state_sample.nrm" or not 0 < package.stat().st_size <= 1024 * 1024:
            raise ValueError("Expected the local build/state-mod/bt_state_sample.nrm (1 MiB maximum)")
        paths["state_mod"] = package
    inputs = receipt["inputs"] = {key: fingerprint(path) for key, path in paths.items()}
    if shared_inputs is not None:
        for key in ("exe", "runner", "rom", "seed"):
            if shared_inputs.setdefault(key, inputs[key]) != inputs[key]:
                raise ValueError(f"Changed input between routes: {key}")
    script = "input_script"
    if first:
        for key, identity in first["inputs"].items():
            if inputs[key] != identity:
                raise ValueError(f"Changed original input since first run: {key}")
        script = "replay"
        paths[script] = folder.parent / first["folder"] / "replay.tape"
        inputs[script] = fingerprint(paths[script])
        if inputs[script]["sha256"] != first["replay_sha256"]:
            raise ValueError("First replay changed before reuse")
    if inputs["seed"]["size"] != 2048 or inputs["rom"]["size"] != 32 * 1024 * 1024:
        raise ValueError("Expected a 2048-byte EEPROM and 32 MiB USA ROM")
    # Older players may show a usage dialog before QA log-only mode starts.
    with paths["exe"].open("rb") as file, mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ) as image:
        if image.find(b"baseline game-test ") == -1 or image.find(b"TOOIE_REQUIRED_DISPLAY_NAME") == -1:
            raise ValueError("Selected executable lacks game-test or DISPLAY2 support")
        if image.find(b"baseline scripted-audio requested_master_volume=0") == -1:
            raise ValueError("Rebuild the player with silent script support before running")
        if args.hidden and (image.find(b"--game-window") == -1 or
                            image.find(b"baseline game-window phase=created hidden=1 display=") == -1 or
                            image.find(b"baseline game-window phase=closed ") == -1):
            raise ValueError("Selected executable lacks hidden window checks")
        if args.show_details and image.find(b"--game-details") == -1:
            raise ValueError("Selected executable lacks --game-details support")
        if args.rate and image.find(b"--game-rate") == -1:
            raise ValueError("Selected executable lacks --game-rate support")
        if args.toggle_trot and image.find(b"--game-trot") == -1:
            raise ValueError("Selected executable lacks --game-trot support")
        if args.state_mod and image.find(b"--state-mod") == -1:
            raise ValueError("Selected executable lacks --state-mod support")
    profile = folder / "profile"
    profile.mkdir()
    copies = {"seed": folder / "seed.bin", script: folder / "case.tape"}
    for key, path in copies.items():
        shutil.copyfile(paths[key], path)
        if fingerprint(path)["sha256"] != inputs[key]["sha256"]:
            raise ValueError(f"Changed {key} during copy")
    steps = [line.split() for line in copies[script].read_text(encoding="ascii").splitlines()
             if line.strip()]
    if not steps or any(len(step) < 3 for step in steps) or steps[-1][0] != "checkpoint":
        raise ValueError("Expected a named script ending in a checkpoint")
    if args.expect_failure:
        require_neutral_control(steps)

    command = [paths["exe"], "--rom", paths["rom"], "--profile-dir", profile,
               "--import-save", copies["seed"], "--seconds", str(args.seconds),
               "--input-script", copies[script], "--game-test", args.game_test]
    if args.hidden:
        command.extend(["--game-window", "hidden"])
    if args.show_details:
        command.extend(["--game-details", "yes"])
    if args.api:
        command.extend(["--api", args.api])
    if args.rate:
        command.extend(["--game-rate", args.rate])
    if args.toggle_trot:
        command.extend(["--game-trot", "toggle"])
    if args.state_mod:
        command.extend(["--state-mod", paths["state_mod"]])
    environment = os.environ.copy()
    if receipt["require_display2"]:
        environment["TOOIE_REQUIRED_DISPLAY_NAME"] = DISPLAY
    else:
        environment.pop("TOOIE_REQUIRED_DISPLAY_NAME", None)
    # The player's deadline requests normal quit. Do not terminate a joining saver.
    with (folder / "startup.log").open("xb") as stream:
        child = subprocess.Popen(command, cwd=paths["exe"].parent, env=environment, stdin=subprocess.DEVNULL,
                                 stdout=stream, stderr=subprocess.STDOUT)
        receipt["pid"] = child.pid
        try:
            receipt["exit"] = child.wait(timeout=args.seconds + 90)
        except subprocess.TimeoutExpired:
            raise ValueError(f"Player {child.pid} did not exit; left running, do not retry") from None
    for key, path in paths.items():
        if fingerprint(path) != inputs[key]:
            raise ValueError(f"Changed input: {key}")
    for key, path in copies.items():
        if fingerprint(path)["sha256"] != inputs[key]["sha256"]:
            raise ValueError(f"Changed private copy: {key}")
    if receipt["exit"] != 0:
        raise ValueError(f"Player exited with {receipt['exit']}")
    if (profile / ".encore-profile").read_bytes() != MARKER:
        raise ValueError("Invalid QA profile marker")
    log = (profile / "player.log").read_text(encoding="utf-8", errors="replace")
    check_log(log, steps, args.game_test, args.seconds, receipt, first)
    if first and any(receipt[key] != first[key] for key in ("renderer_device", "render_mode")):
        raise ValueError("Renderer, reported device, driver or rate mode changed since first run")
    replay = replay_text(steps, receipt["deliveries"], args.game_test)
    if replay:
        path = folder / "replay.tape"
        with path.open("xb") as stream:
            stream.write(replay.encode("ascii"))
        receipt.update(replay_written=True, replay_sha256=fingerprint(path)["sha256"])
        if first and receipt["replay_sha256"] != first["replay_sha256"]:
            raise ValueError("Action replay differs from first run")
    if args.expect_failure:
        if receipt["game_result"] == "fail" and receipt["game_reason"] == args.expect_failure:
            return "expected_failure"
    elif receipt["game_result"] == "pass":
        return "pass"
    return "unexpected_result"


# These are ordinary individual cases. Use the same player, disposable profiles
# and exit rules as a hand-selected run, including the intentional no-A failure.
ROUTES = (
    ("jump", "jump"), ("jump", "no_jump"), ("neutral", "no_jump"), ("walk", "walk"),
    ("flip", "flip"), ("buster", "buster"), ("trot", "trot"), ("trot", "trot_toggle"),
    ("egg", "egg"), ("crouch", "crouch"), ("orbit", "orbit"), ("zoom", "zoom"),
    ("roundtrip", "roundtrip"),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("--exe", type=Path, default=PLAYER)
    for name in ("rom", "seed"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--input-script", type=Path)
    parser.add_argument("--seconds", type=int, required=True, help="Time limit per player launch")
    selection = parser.add_mutually_exclusive_group(required=True)
    selection.add_argument("--game-test", choices=["observe", *MOVE_FAILURES])
    selection.add_argument("--check-all", action="store_true",
                           help="Run the maintained movement and camera routes in hidden, fresh processes")
    parser.add_argument("--expect-failure", metavar="EXACT_GAME_REASON")
    parser.add_argument("--api", choices=["vulkan", "d3d12"])
    parser.add_argument("--rate", choices=["display", "original"])
    parser.add_argument("--toggle-trot", action="store_true")
    parser.add_argument("--show-details", action="store_true",
                        help="Request the standard Details panel when the measured action starts on Display 2")
    parser.add_argument("--hidden", action="store_true",
                        help="Never show the Windows QA window. Use SDL's default placement unless "
                             "TOOIE_REQUIRED_DISPLAY_NAME explicitly requires DISPLAY2.")
    parser.add_argument("--state-mod", type=Path, help="Trusted local build/state-mod/bt_state_sample.nrm only")
    parser.add_argument("--expect-tag", type=int, choices=(1, 2), help="Expected state sample build tag")
    parser.add_argument("--repeat", type=int, choices=range(1, 6), default=1,
                        help="Fresh measured runs, using the first replay for each repeat")
    args = parser.parse_args()
    if args.check_all:
        if args.input_script or args.toggle_trot or args.expect_failure is not None or args.state_mod or args.expect_tag:
            parser.error("--check-all supplies its own routes, controls and negative case without mods")
        args.hidden = True
    elif args.input_script is None:
        parser.error("--game-test requires --input-script")
    if args.show_details and (args.hidden or args.game_test == "observe"):
        parser.error("--show-details requires a visible measured route")
    required_display = os.environ.get("TOOIE_REQUIRED_DISPLAY_NAME")
    if args.hidden and required_display not in (None, DISPLAY):
        parser.error("Hidden QA accepts only exact DISPLAY2 or no display constraint")
    if (args.state_mod is None) != (args.expect_tag is None):
        parser.error("--state-mod and --expect-tag must be used together")
    if args.repeat > 1 and args.game_test == "observe":
        parser.error("--repeat requires a measured move case")
    if not 1 <= args.seconds <= 900:
        parser.error("--seconds must be 1..900")
    if args.expect_failure is not None and (args.game_test, args.expect_failure) != ("jump", "missing_jump"):
        parser.error("Only --game-test jump --expect-failure missing_jump is an available negative control")
    RUNS.mkdir(parents=True, exist_ok=True)
    if not args.check_all:
        return run_case(args, required_display)
    shared_inputs = {}
    for index, (case, tape) in enumerate(ROUTES, 1):
        args.game_test = case
        args.input_script = Path(__file__).with_name("routes") / (tape + ".tape")
        args.toggle_trot = tape == "trot_toggle"
        args.expect_failure = "missing_jump" if case == "jump" and tape == "no_jump" else None
        print(f"Route {index}/{len(ROUTES)}: {case} ({tape})", flush=True)
        result = run_case(args, required_display, shared_inputs)
        if result:
            return result
    print(f"Completed {len(ROUTES)} routes, {args.repeat} run(s) each, including the no-A control.")
    return 0


def run_case(args, required_display, shared_inputs=None):
    first = None
    for attempt in range(1, args.repeat + 1):
        folder = Path(tempfile.mkdtemp(dir=RUNS, prefix=args.game_test + "-"))
        path = folder / "receipt.json"
        print(path, flush=True)
        receipt = dict(case=args.game_test, seconds=args.seconds, expect_failure=args.expect_failure,
                       requested_api=args.api, requested_rate=args.rate, toggle_trot=args.toggle_trot,
                       details_requested=args.show_details, requested_hidden=args.hidden, require_display2=not args.hidden or required_display is not None,
                       expect_tag=args.expect_tag, replay_written=False, folder=folder.name,
                       attempt=attempt, repeat=args.repeat,
                       first_folder=first["folder"] if first else folder.name)
        try:
            receipt["status"] = run(args, folder, receipt, first, shared_inputs)
        except OSError as error:
            # Filesystem errors may include an absolute ROM or seed path.
            receipt.update(status="incomplete", error=f"{type(error).__name__} (errno {error.errno})")
        except ValueError as error:
            receipt.update(status="incomplete", error=str(error))
        if receipt["status"] not in ("pass", "expected_failure"):
            receipt.pop("window_ticks_checked", None)
        # Compare the full ordered list in memory. Bound only the JSON preview.
        saved = receipt.copy()
        if "consumed_changes" in receipt:
            changes = receipt["consumed_changes"]
            saved.update(consumed_changes=changes[:64], consumed_change_count=len(changes),
                         consumed_changes_truncated=len(changes) > 64)
        path.write_text(json.dumps(saved, indent=2) + "\n", encoding="utf-8")
        summary = receipt.get("game_summary", {})
        timing = [f"{key}={summary[key]}" for key in ("action_us", "action_presents") if key in summary]
        print(f"{attempt}/{args.repeat}", receipt["status"], receipt.get("error", receipt.get("game_reason")),
              *timing, flush=True)
        if receipt["status"] == "incomplete":
            return 2
        if receipt["status"] == "unexpected_result":
            return 1
        if first is None:
            first = receipt
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
