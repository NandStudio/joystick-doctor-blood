"""Exports what the Python engine answers, so the Blood port can be checked against it.

Usage: python tools/export_fixtures.py PATH_TO_JOYSTICK_DOCTOR OUT_DIR
"""

import copy
import json
import math
import random
import struct
import sys
import tempfile
from dataclasses import asdict
from pathlib import Path

sys.dont_write_bytecode = True
SEED = 494
AXES = ("lx", "ly", "rx", "ry", "lt", "rt")


def f32(x):
    """Inputs are stored as 32-bit floats in Blood, so Python must see the same values."""
    return struct.unpack("f", struct.pack("f", x))[0]


def load(path):
    sys.path.insert(0, str(path))
    from engine import diagnose, guided, pipeline, profiles, remap, state

    # Version 0.2.3 calls this method in the rest step but never defines it.
    if not hasattr(guided.GuidedSession, "_rest_stats"):
        guided.GuidedSession._rest_stats = lambda self, window: self._rest_stats_axis(window, "lx", "ly")
    return diagnose, guided, pipeline, profiles, remap, state


def main(source, out):
    diagnose, guided, pipeline, profiles, remap, state = load(source)
    digital = [name for name in remap.BUTTONS if name not in ("lt", "rt")]
    rng = random.Random(SEED)

    def pad(held=(), **axes):
        return state.NormalizedState(**{k: f32(v) for k, v in axes.items()}, **{name: True for name in held})

    def row(s):
        held = sum(1 << i for i, name in enumerate(digital) if getattr(s, name))
        return [getattr(s, k) for k in AXES] + [held]

    def clamp(x, low=-1.0, high=1.0):
        return max(low, min(high, x))

    def rest_samples(n, center, noise):
        return [
            pad(**{k: clamp(c + rng.uniform(-noise, noise)) for k, c in zip(AXES[:4], center)})
            for _ in range(n)
        ]

    def circle(n, left, right):
        out = []
        for i in range(n):
            a = 2 * math.pi * i / n
            x, y = math.cos(a), math.sin(a)
            out.append(pad(lx=left * x, ly=left * y, rx=right * x, ry=right * y))
        return out

    def pulls(n, lt, rt):
        return [pad(lt=lt * i / (n - 1), rt=rt * i / (n - 1)) for i in range(n)]

    def diagnose_case(rest, motion, triggers):
        d = diagnose.analyze(rest, motion, triggers)
        return {
            "rest": [row(s) for s in rest],
            "motion": [row(s) for s in motion],
            "triggers": [row(s) for s in triggers],
            "score": d.global_score,
            "scores": [
                {"name": s.name, "score": s.score, "hint": s.deadzone_hint, "x": s.center_x, "y": s.center_y}
                for s in d.scores
            ],
            "advice": [
                {
                    "key": r.key,
                    "name": r.params.get("name", ""),
                    "value": float(r.params.get("pct", r.params.get("offset", r.params.get("peak", 0)))),
                }
                for r in d.recommendations
            ],
        }

    def diagnose_cases():
        yield diagnose_case([], [], [])
        yield diagnose_case([pad()], [], [])
        yield diagnose_case([pad()] * 3, circle(8, 1.0, 1.0), pulls(3, 1.0, 1.0))
        for _ in range(40):
            drift = rng.choice((0.0, 0.03, 0.1, 0.3))
            center = [rng.uniform(-drift, drift) for _ in range(4)]
            rest = rest_samples(rng.randint(1, 10), center, rng.choice((0.0, 0.01, 0.05, 0.2)))
            motion = circle(rng.choice((0, 8, 12)), rng.uniform(0.6, 1.0), rng.uniform(0.6, 1.0))
            triggers = pulls(5, rng.uniform(0.6, 1.0), rng.uniform(0.6, 1.0)) if rng.random() < 0.8 else []
            yield diagnose_case(rest, motion, triggers)

    def stick_cal(wild):
        low, high = (-0.5, 1.5) if wild else (0.0, 0.3)
        return pipeline.StickCal(
            inner=f32(rng.uniform(low, high)),
            outer=f32(rng.uniform(low, high) if wild else rng.uniform(0.7, 1.0)),
            center_x=f32(rng.uniform(-0.2, 0.2)),
            center_y=f32(rng.uniform(-0.2, 0.2)),
            curve=f32(rng.uniform(0.0, 5.0) if wild else rng.uniform(0.5, 2.5)),
            invert_x=rng.random() < 0.3,
            invert_y=rng.random() < 0.3,
        )

    def trigger_cal(wild):
        s = stick_cal(wild)
        return pipeline.TriggerCal(inner=s.inner, outer=s.outer, curve=s.curve)

    def calibrate_cases():
        inputs = [pad(), pad(lx=1, ly=1, rx=-1, ry=-1, lt=1, rt=1), pad(lx=0.1, ry=-0.1, lt=0.04, rt=0.05)]
        for i in range(60):
            cal = pipeline.Calibration.default()
            if i:
                cal = pipeline.Calibration(*(make(i % 4 == 0) for make in (stick_cal, stick_cal, trigger_cal, trigger_cal)))
            extra = [
                pad(
                    held=rng.sample(digital, 2),
                    **{k: rng.uniform(-1, 1) for k in AXES[:4]},
                    **{k: rng.uniform(0, 1) for k in AXES[4:]},
                )
                for _ in range(4)
            ]
            states = inputs + extra
            yield {
                "cal": asdict(cal),
                "in": [row(s) for s in states],
                "out": [row(pipeline.apply_calibration(s, cal)) for s in states],
            }

    def guided_case(groups):
        clock = [0.0]
        guided.time = type("Clock", (), {"perf_counter": staticmethod(lambda: clock[0])})
        session = guided.GuidedSession()
        session.start()
        steps = []
        for samples in groups:
            for s in samples:
                clock[0] += 0.125
                session.feed(s)
            line = session.measure()
            entry = {
                "samples": [row(s) for s in samples],
                "phase": session.phase(),
                "line": line[0] if line else "",
                "values": [v for v in line[1].values() if isinstance(v, float)] if line else [],
                "answer": session.advance(),
                "error": session.error,
            }
            steps.append(entry)
        cal = session.apply(pipeline.Calibration.default())
        return {
            "steps": steps,
            "doubtful": [remap.BUTTONS.index(name) for name in session.doubtful()],
            "summary": session.summary(),
            "cal": asdict(copy.deepcopy(cal)),
        }

    def guided_cases():
        everything = [pad(held=[name]) for name in digital] + [pad(lt=1.0, rt=1.0)]
        for i in range(16):
            quiet = rest_samples(26, [rng.uniform(-0.08, 0.08) for _ in range(4)], rng.choice((0.0, 0.02, 0.04)))
            reach = [rng.uniform(0.86, 1.0) for _ in range(2)]
            buttons = everything if i % 2 == 0 else rng.sample(everything, 9)
            groups = [quiet, circle(12, reach[0], 0), circle(12, 0, reach[1]), pulls(4, 0.95, 1.0), buttons]
            if i % 4 == 1:
                groups.insert(0, quiet[:5])
            if i % 4 == 2:
                groups.insert(1, circle(12, 0.7, 0))
            if i % 4 == 3:
                groups.insert(3, pulls(4, 1.0, 0.5))
            yield guided_case(groups)

    def remap_case(rules, states, consume):
        engine = remap.RemapEngine(remap.RemapConfig(rules, 0.5, consume))
        index = remap.BUTTONS.index
        return {
            "consume": consume,
            "rules": [
                {
                    "sources": [index(s) for s in r.sources],
                    "dest": index(r.dest),
                    "hold": index(r.toggle_hold) if r.toggle_hold else -1,
                }
                for r in rules
            ],
            "in": [row(s) for s in states],
            "out": [row(engine.apply(s)) for s in states],
        }

    def remap_cases():
        for i in range(60):
            rules = [
                remap.RemapRule(
                    tuple(rng.sample(remap.BUTTONS, rng.choice((1, 1, 2, 3)))),
                    rng.choice(remap.BUTTONS),
                    rng.choice(remap.BUTTONS) if rng.random() < 0.3 else None,
                )
                for _ in range(rng.randint(0, 4))
            ]
            used = [name for r in rules for name in (*r.sources, *([r.toggle_hold] if r.toggle_hold else []))]
            states = []
            for _ in range(10):
                held = {name for name in used if rng.random() < 0.7} | set(rng.sample(digital, 1))
                triggers = {k: 0.9 if k in held else rng.uniform(0, 0.4) for k in ("lt", "rt")}
                states.append(pad(held=sorted(held - {"lt", "rt"}), lx=rng.uniform(-1, 1), **triggers))
            yield remap_case(rules, states, i % 5 != 0)

    def hid_cases():
        from engine.device import ds4, ds5, switch_pro

        families = (("ds4", ds4, (0x01,)), ("ds5", ds5, (0x01, 0x31)), ("switch_pro", switch_pro, (0x30,)))
        for name, family, ids in families:
            for i in range(200):
                number = ids[i % len(ids)]
                size = (0, 1, 9, 64)[i] if i < 4 else 78 if number == 0x31 else 64
                data = bytes([number, *(rng.randrange(256) for _ in range(77))])[:size]
                answer = row(family.parse_report(data)) if size > 9 else None
                # Version 0.2.3 reads these two triggers one byte late.
                if answer and name == "ds4":
                    answer[4:6] = data[8] / 255, data[9] / 255
                yield {"family": name, "data": list(data), "out": answer}

    out.mkdir(parents=True, exist_ok=True)
    for name, cases in (
        ("calibrate", calibrate_cases()),
        ("diagnose", diagnose_cases()),
        ("guided", guided_cases()),
        ("remap", remap_cases()),
        ("hid", hid_cases()),
    ):
        lines = ",\n".join(json.dumps(c, separators=(",", ":")) for c in cases)
        (out / f"{name}.json").write_text(f"[\n{lines}\n]\n", encoding="utf-8", newline="\n")

    # One profile exactly as the Python app saves it.
    with tempfile.TemporaryDirectory() as folder:
        profiles._DIR = Path(folder)
        cal = pipeline.Calibration(
            pipeline.StickCal(0.12, 0.95, 0.03, -0.02, 1.8, False, True), pipeline.StickCal(),
            pipeline.TriggerCal(0.1, 0.9, 0.55), pipeline.TriggerCal(),
        )
        rules = [remap.RemapRule(("a", "lb"), "dpad_up", "back"), remap.RemapRule(("rt",), "guide")]
        pad_id = state.DeviceIdentity(0x046D, 0xC21D, "xinput", "xinput:0", "Pad")
        saved = profiles.save_profile(pad_id, cal, rules, {"at": "2027-01-01 10:30", "summary": "LS +0.03,-0.02"})
        text = saved.read_text(encoding="utf-8")
    (out / "profile.json").write_text(text + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve(), Path(sys.argv[2]))
