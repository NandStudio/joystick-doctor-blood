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
        from engine.device import ds3

        for i in range(200):
            size = (19, 20, 49, 48)[i % 4]
            data = bytes([1, 0] if size == 49 else [0]) + bytes(rng.randrange(256) for _ in range(49))
            data = data[:size]
            if i % 5 == 0:
                data = data[:17] + bytes(len(data) - 17)
            answer = row(ds3.parse_native(data)) if size > 19 else None
            # The engine reads how hard the direction pad is pressed, one key before these triggers.
            if answer:
                body = data[1:] if data[0] == 1 else data
                for k, bit in ((0, 1), (1, 2)):
                    answer[4 + k] = body[17 + k] / 255 or float(bool(body[2] & bit))
            yield {"family": "ds3", "data": list(data), "out": answer}
        for i in range(200):
            size = (4, 5, 6, 7, 8, 27)[i % 6]
            data = bytes(rng.randrange(256) for _ in range(27))[:size]
            if i % 12 == 11:
                data = bytes([1]) + data[1:]
            answer = row(ds3.parse_clone_hid(data)) if size > 4 else None
            yield {"family": "clone", "data": list(data), "out": answer}
        for i in range(200):
            size = (8, 8, 7, 5)[i % 4]
            data = bytes([1 + i % 2, *(rng.randrange(256) for _ in range(7))])[:size]
            answer = row(ds3.parse_ps1_usb(data)) if size > 5 else None
            yield {"family": "ps1", "data": list(data), "out": answer}

    def generic_cases():
        from engine.device import hid_generic

        for i in range(600):
            size = rng.choice((1, 5, 6, 7, 8, 8, 9, 9, 10, 12, 15, 20))
            data = bytearray(rng.randrange(256) for _ in range(size))
            kind = i % 6
            # The engine fails on an F310 report that ends before its sticks do.
            if kind == 1 and size < 8:
                continue
            vendor, product = {0: (0x046D, 0xC216), 1: (0x046D, 0xC21D)}.get(kind, (1, 1))
            if kind == 2 and size >= 14:
                data[:2] = 0x00, 0x14
            if kind in (1, 3) and size >= 8:
                for k in (1, 3, 5, 7):
                    data[k] = data[k - 1]
                if size >= 10:
                    data[8:10] = rng.choice((0, 3, 4500, 31500, 36000, 0x8000, 0xFFFF)).to_bytes(2, "little")
            if kind in (0, 4, 5) and rng.random() < 0.5:
                data[0] = 1
            if kind >= 4 and size >= 9:
                at = data[0] == 1
                data[4 + at] = rng.choice((0, 7, 15, 120, 128, 200))
                data[5 + at] = rng.choice((0, 4, 90))
                data[6 + at] = rng.choice((0, 5, 8, 15, 128))
            mode = {"kind": rng.choice((None, None, "split"))}
            shared = mode["kind"] is not None
            answer = hid_generic.parse_report(bytes(data), state.DeviceIdentity(vendor, product, "hid_generic", "", ""), mode)
            values = row(answer)
            # Everywhere else the engine gives the negative side its own scale.
            if hid_generic._is_x360_report(bytes(data)):
                for k in range(4):
                    raw = int.from_bytes(data[6 + 2 * k:8 + 2 * k], "little", signed=True)
                    values[k] = raw / (32768 if raw < 0 else 32767)
            yield {"vendor": vendor, "product": product, "data": list(data), "shared": shared, "after": mode["kind"] is not None, "out": values}

    def trace_cases():
        """Reports with what is left of them to tell two apart."""
        from engine.device import hid_generic, hid_util

        for case in list(layout_cases())[::3]:
            layout = hid_util.layout_from_descriptor(bytes(case["descriptor"]))
            for read in case["reads"][:6]:
                data = bytes(read["data"])
                yield {"descriptor": case["descriptor"], "report": list(data), "key": list(hid_generic._trace_key(data, layout))}
        for size in (1, 2, 8, 20):
            data = bytes(rng.randrange(256) for _ in range(size))
            yield {"descriptor": [], "report": list(data), "key": list(hid_generic._trace_key(data, None))}

    def layout_cases():
        """Descriptors with the readings they give, one after another, since a short report keeps what came before."""
        from engine.device import hid_generic, hid_util

        # The engine reads a value below zero as a large one.
        def below_zero(read):
            def fixed(value, field):
                if field.logical_min < 0 and value >> (field.size - 1):
                    value -= 1 << field.size
                return read(value, field)
            return fixed

        hid_util._axis_from_field = below_zero(hid_util._axis_from_field)
        whole_trigger = hid_util._trigger_from_field

        def trigger(value, field):
            if field.logical_min >= 0:
                return whole_trigger(value, field)
            value = value - (1 << field.size) if value >> (field.size - 1) else value
            return clamp((value - field.logical_min) / (field.logical_max - field.logical_min), 0.0)

        hid_util._trigger_from_field = trigger

        def short(tag, value, size=1):
            return [tag | (1 if size == 1 else 2), *(value & (256 ** size - 1)).to_bytes(size, "little")]

        def made():
            wide = rng.choice((8, 8, 10, 12, 16))
            low, high = rng.choice(((0, 2 ** wide - 1), (0, 255), (-(2 ** (wide - 1)), 2 ** (wide - 1) - 1)))
            d = short(0x04, 1) + short(0x08, 5) + short(0xA0, 1)
            if rng.random() < 0.3:
                d += short(0x84, rng.choice((1, 3)))
            names = rng.choice(((0x30, 0x31, 0x32, 0x35), (0x30, 0x31, 0x33, 0x34, 0x32), (0x30, 0x31, 0x33, 0x34, 0x32, 0x35), (0x30, 0x31)))
            d += short(0x14, low, 2)
            d += short(0x24, high, 2)
            d += short(0x74, wide) + short(0x94, len(names))
            for name in names:
                d += short(0x08, name)
            d += short(0x80, 2)
            if (wide * len(names)) % 8:
                d += short(0x74, 8 - (wide * len(names)) % 8) + short(0x94, 1) + short(0x80, 3)
            if rng.random() < 0.3:
                d += [0xA4] + short(0x04, 2) + short(0x08, 0xC5) + short(0x08, 0xC4) + short(0x14, 0) + short(0x24, 255, 2)
                d += short(0x74, 8) + short(0x94, 2) + short(0x80, 2) + [0xB4]
            first = rng.choice((0, 1))
            d += short(0x08, 0x39) + short(0x14, first) + short(0x24, first + 7) + short(0x74, 4) + short(0x94, 1) + short(0x80, 0x42)
            keys = rng.choice((4, 12, 20))
            d += short(0x04, 9) + short(0x18, 1) + short(0x28, keys) + short(0x14, 0) + short(0x24, 1) + short(0x74, 1)
            return bytes(d + short(0x94, keys) + short(0x80, 2) + [0xC0])

        real = {
            hid_generic._A1WC_DESCRIPTOR: (
                "80 80 80 80 80 80 80 80 80 f2 00 00 00 00 00", "80 80 80 80 80 80 80 80 00 80 00 00 00 00 00",
                "80 80 80 80 80 80 80 80 80 84 00 00 00 00 00", "80 80 80 80 80 80 80 80 80 77 00 00 00 00 00",
                "80 80 80 80 80 80 80 80 00 bd 02 00 00 00 00", "80 80 80 80 80 80 80 80 00 80 02 00 07 00 00",
                "80 80 80 80 80 80 80 80 00 80 00 01 00 00 00", "ff ff d3 d3 ff ff 00 00 00 80 00 00 00 00 00",
                "00 00 9d 9d 80 80 80 80 80 88 00 00 00 00 00", "80 80 80 80 22 22 80 80 00 80 00 00 00 00 00",
            ),
            hid_generic._DBLUE_DESCRIPTOR: (
                "80 80 00 80 80 0f 00 00", "80 80 00 80 80 4f 00 00", "80 80 00 80 80 0f 40 00", "80 80 00 80 80 0f 80 00",
                "80 80 00 80 80 06 00 00", "80 80 00 48 ff 0f 00 00", "80 80 00 ff 9f 0f 00 00", "80 80 00 80 80 0f 08 00",
            ),
        }
        cases = [(d, [bytes.fromhex(r) for r in reports]) for d, reports in real.items()]
        for _ in range(60):
            d = made()
            found = hid_util.layout_from_descriptor(d)
            size = (max(f.bit_offset + f.size for f in found.fields) + 7) // 8 + found.numbered
            reports = []
            for i in range(8):
                data = bytearray(rng.randrange(256) for _ in range(size))
                if i == 3:
                    data = bytearray(v for v in data for _ in (0, 1))[:size]
                if found.numbered and i != 6:
                    data[0] = found.fields[0].report_id
                reports.append(bytes(data[: rng.randrange(1, size)] if i == 5 else data))
            cases.append((d, reports))
        for d, reports in cases:
            found = hid_util.layout_from_descriptor(d)
            last, mode, reads = None, {"kind": None}, []
            for data in reports:
                answer = hid_util.parse_hid_layout(data, found, last, mode)
                last = answer or last
                reads.append({"data": list(data), "out": row(answer) if answer else None})
            yield {
                "descriptor": list(d), "numbered": found.numbered, "reads": reads,
                "fields": [[f.report_id, f.page, f.usage, f.bit_offset, f.size, f.logical_min, f.logical_max, int(f.null_state)] for f in found.fields],
            }

    out.mkdir(parents=True, exist_ok=True)
    for name, cases in (
        ("calibrate", calibrate_cases()),
        ("diagnose", diagnose_cases()),
        ("guided", guided_cases()),
        ("remap", remap_cases()),
        ("hid", hid_cases()),
        ("layout", layout_cases()),
        ("generic", generic_cases()),
        ("trace", trace_cases()),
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
