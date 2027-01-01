"""Check two opening audio waits in one closed test player's log.

BK ec859632 main.cpp:160-201,755-779 keeps the SDL window, renderer handoff
and input events on the host. The hidden window and these Tooie-specific
checks use those same owners without changing the guest's cue timing.
"""
import argparse
from pathlib import Path
import re
from types import SimpleNamespace

from game_test import DISPLAY, renderer_device

TAPE = [
    ("wait", "opening_start", 25000, "0000"), ("hold", "open_files", 1000, "1000"),
    ("release", "settle_files", 6000, "0000"), ("wait", "empty_file_ready", 8000, "0000"),
    ("hold", "choose_empty", 1000, "8000"), ("release", "new_game_settle", 10000, "0000"),
    ("wait", "intro_01", 30000, "0000"), ("wait", "intro_02", 30000, "0000"),
    ("wait", "intro_03", 30000, "0000"), ("checkpoint", "story_end", 15000, "0000"),
]
FIELDS = ("phase last_map count elapsed_raw goal_raw sweeps thread priority wall_us speed revision "
          "hz queued_frames playing master music generation offered kept chunks nonzero_chunks "
          "other_worker_chunks last_submit_us").split()
OTHER = "other_worker_chunks"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def receipts(lines, require_hidden):
    def one(pattern):
        matches = [m for line in lines if (m := re.fullmatch(pattern, line))]
        require(len(matches) == 1, f"Missing or repeated receipt: {pattern}")
        return matches[0]

    errors = ("baseline runtime error", "baseline hard deadline", "baseline required stop",
              "baseline device failure", "baseline missing-link", "baseline input-script abort=")
    require(not any(line.startswith(errors) for line in lines), "Player or script error")
    condition = one(r"baseline condition=player .* bounded_seconds=[1-9]\d* manual=0 .*")
    start = one(r"baseline start_game requested after initial VI; .*")
    quit_line = one(r"baseline standard quit requested \(deadline\)")
    terminal = one(r"baseline terminal: RDRAM released by the runtime; returning; closure=1; .*")
    saver = one(r"baseline saver receipt: runtime_returned=1 saver_joined=1 closure=1 "
                r"written=(\d+) persisted=(\d+) failed=0 confirmed=1")
    require(saver[1] == saver[2], "Unconfirmed save generation")
    prefix = "baseline input-script "
    script = [line[len(prefix):] for line in lines if line.startswith(prefix)]
    require(len(script) == 23 and script[0].startswith("load ") and script[0].endswith(
        " steps=10 checkpoint=terminal run_bound=explicit-seconds")
        and script[1] == "start=first-port0-read", "Incomplete opening script")
    for i, (kind, name, ms, buttons) in enumerate(TAPE):
        entry, delivery = script[2+i*2:4+i*2]
        require(entry == f"step={i} kind={kind} name={name} ms={ms} buttons={buttons} x=0 y=0",
                f"Unexpected opening step {i}")
        match = re.fullmatch(rf"delivered name={name} reads=([1-9]\d*) elapsed_ms=(\d+)", delivery)
        require(match and int(match[2]) >= ms, f"Incomplete {name}")
    require(re.fullmatch(rf"complete step=10 reads={match[1]} elapsed_ms=\d+ neutral_latch=1",
                         script[-1]), "Script did not complete")
    displays = [line for line in lines if line.startswith("baseline required-display ")]
    windows = [line for line in lines if line.startswith("baseline game-window")]
    if windows:
        require(len(windows) == 2, "Expected hidden creation and close")
        created = re.fullmatch(r"baseline game-window phase=created hidden=1 display=(default|guarded)", windows[0])
        closed = re.fullmatch(r"baseline game-window phase=closed hidden=1 ticks=([1-9]\d*)", windows[1])
        require(created and closed, "Missing hidden window checks")
        guarded = created[1] == "guarded"
        phases = ("hidden",) if guarded else ()
        require(not any(line.startswith(("player imported save ", "player kept the existing profile save",
                                         "baseline game-test ", "state-mod ")) for line in lines),
                "Expected a fresh, unseeded opening")
        api = one(r"baseline condition=player api=([012]) run=1 .*")
        renderer_device("\n".join(lines), {"0": None, "1": "d3d12", "2": "vulkan"}[api[1]])
        rom = one(r"player ROM accepted: .+")
        device = one(r"baseline renderer-device .*")
        setup = one(r"baseline renderer setup=0 original=0 chosen_api=[12]")
        end = one(r"opening rows=\d+ invalid=0")
        order = [condition[0], rom[0], *displays, windows[0], device[0], setup[0], start[0],
                 prefix + script[1], prefix + script[-1], quit_line[0], saver[0], terminal[0], end[0], windows[1]]
        location = "verified DISPLAY2" if guarded else "default placement"
        window = f"Hidden window ({location}, {closed[1]} checked ticks)"
    else:
        require(not require_hidden, "Expected hidden QA, found no window evidence")
        phases = ("hidden", "shown")
        order = [condition[0], *displays, start[0]]
        window = "DISPLAY2 verified"
    require(len(displays) == len(phases), "Wrong number of placement checks")
    for phase, line in zip(phases, displays):
        require(line.startswith(f"baseline required-display phase={phase} required={DISPLAY} ")
                and line.endswith(" matched=1"), "Missing verified DISPLAY2 placement")
    positions = [lines.index(line) for line in order]
    require(positions == sorted(positions), "Window and player receipts out of order")
    return saver[2], window


def samples(lines, drain):
    events = [line for line in lines if line.startswith("opening ")]
    require(events and events[-1] == f"opening rows={len(events)-1} invalid=0" and len(events) > 1,
            "Incomplete or invalid opening observations")
    rows = []
    old = drain and "other_worker_chunks=" not in events[0]
    keys = [k for k in FIELDS if not old or k != OTHER]
    for line in events[:-1]:
        pairs = [word.partition("=") for word in line.split()[1:]]
        require([k for k, _, _ in pairs] == keys, "Missing or unexpected observation fields")
        row = SimpleNamespace(**{k: v if k in ("phase", "last_map") else int(v) for k, _, v in pairs})
        require(row.speed == row.playing == 1 and min(row.hz, row.music, row.generation) > 0,
                "Expected running 1x audio production")
        if "baseline scripted-audio requested_master_volume=0" in lines:
            require(row.master == 0, "Script mute was not maintained")
        else:
            require(row.master > 0, "Archived audio lacks pre-gain evidence")
        require(0 <= row.count < 2**32 and 0 <= row.kept <= row.offered
                and 0 <= row.nonzero_chunks <= row.chunks and row.queued_frames >= 0, "Invalid counters")
        if rows:
            prev = rows[-1]
            require(all(getattr(row, k) == getattr(prev, k) for k in
                        ("revision", "hz", "master", "music", "generation")), "Audio or clock changed")
            require(all(getattr(row, k) >= getattr(prev, k) for k in
                        ("wall_us", "offered", "kept", "chunks", "nonzero_chunks", "last_submit_us")),
                    "Counters moved backwards")
            if not old:
                other = row.other_worker_chunks - prev.other_worker_chunks
                require(0 <= other <= row.chunks - prev.chunks and (not other or prev.phase == "positive"),
                        "Invalid other-worker submission count")
        rows.append(row)
    return rows


def interval(a, b):
    wall = b.wall_us - a.wall_us
    count = ((b.count - a.count) % 2**32) / 46.875
    require(0 <= wall < 91_000_000 and abs(count - wall) <= 2000, "Count and wall disagree")
    other = b.other_worker_chunks - a.other_worker_chunks if hasattr(a, OTHER) else "unobserved"
    return (f"wall_us={wall} count_us={count:.0f} offered={b.offered-a.offered} kept={b.kept-a.kept} "
            f"chunks={b.chunks-a.chunks} other_worker_chunks={other} "
            f"queue={a.queued_frames}->{b.queued_frames}")


def check(text, drain=False, require_hidden=False):
    lines = text.splitlines()
    saved, window = receipts(lines, require_hidden)
    rows = samples(lines, drain)
    result = [f"{window}, script completed, normal closure, persisted generation {saved}, "
              f"stable 1x running audio at {rows[0].hz} Hz"]
    loaded = 0
    previous = -1
    for source, dest in (("A1", "A8"), ("A8", "A2")):
        indices = [i for i, r in enumerate(rows) if r.last_map == source and r.phase != "frame"]
        label = f"{source}->{dest}"
        require(len(indices) == 4 and indices[0] > previous and indices[0] >= 2
                and indices[-1]+2 < len(rows), f"{label} missing or repeated wait")
        i = indices[0]
        before, frame, load, call, start, end, drawn, after = rows[i-2:i+6]
        previous = i+4
        require([r.phase for r in rows[i-2:i+6]] ==
                ["frame", "frame", "load", "call", "positive", "return", "frame", "frame"]
                and [r.last_map for r in rows[i-2:i+6]] == [source]*6 + [dest]*2
                and len({r.thread for r in rows[i:i+4]}) == 1, f"{label} wrong draw or wait sequence")
        require(frame.kept > before.kept and after.kept > drawn.kept, f"{label} missing nearby production")
        loaded += call.kept - load.kept
        result.append(f"{label} load " + interval(load, call))
        residual = start.goal_raw - start.elapsed_raw
        wall = end.wall_us - start.wall_us
        # Allow timestamp skew and up to two 60 Hz periods of service/exit delay.
        count_us = ((end.count - start.count) % 2**32) / 46.875
        require(0 <= start.elapsed_raw < start.goal_raw and start.queued_frames > 0
                and residual > start.queued_frames * 1e6 / start.hz + 33334
                and all(-2000 <= us - residual <= 33334 for us in (wall, count_us)),
                f"{label} insufficient or mistimed wait")
        result.append(f"{label} wait residual_us={residual} " + interval(start, end))
        if drain:
            require(start.offered == end.offered and start.kept == end.kept and start.chunks == end.chunks
                    and end.queued_frames == 0, f"{label} expected stock drain")
        else:
            require(end.offered > start.offered and end.kept > start.kept and end.queued_frames > 0
                    and end.other_worker_chunks > start.other_worker_chunks
                    and end.nonzero_chunks > start.nonzero_chunks
                    and start.wall_us <= end.last_submit_us <= end.wall_us,
                    f"{label} missing other-worker supply or nonempty endpoint")
    # A short load can finish between audio submissions.
    require(loaded > 0, "No retained audio during either load")
    result.append("Stock drain observed" if drain else "Other-worker queue supply observed")
    result.append("Endpoints only. No proof of continuous audible music or full scene synchronization.")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("log", type=Path)
    parser.add_argument("--require-hidden", action="store_true", help="Reject visible runs")
    parser.add_argument("--expect-drain", action="store_true", help="Require stock drain at both waits")
    args = parser.parse_args()
    try:
        print(*check(args.log.read_text(encoding="utf-8", errors="replace"), args.expect_drain, args.require_hidden), sep="\n")
    except (OSError, ValueError) as error:
        parser.exit(1, f"Opening check failed: {error}\n")
