"""Summarize the isolated Trial36 jump runs without counting terrain changes as jumps."""

import argparse
import re
from collections import defaultdict
from pathlib import Path


def summarize(log, player=False, extended=False):
    tasks = defaultdict(list)
    requests = defaultdict(list)
    motion = defaultdict(list)
    states = defaultdict(list)
    samples = defaultdict(list)
    ground = {}
    for line in log.splitlines():
        task = re.search(r"LabTask\[(\d+) m=\d+ t(\d+)\]: .*?(\w+) type=0x1B7 ", line)
        if task:
            seq, ms, status = task.groups()
            tasks[int(seq)].append((int(ms), status))
        request = re.search(r"NativeJump\[(\d+) t(\d+)\] .*?accepted=(\d)", line)
        if request:
            seq, ms, accepted = map(int, request.groups())
            requests[seq].append((ms, accepted))
        path = re.search(r"Path\[(\d+) t(\d+)\] P2Motion callRet=40D912A ", line)
        if path:
            seq, ms = map(int, path.groups())
            motion[seq].append(ms)
        state = re.search(r"Path\[(\d+) t(\d+)\] P2 callRet=(\w+) task=(\w+) a=1B5 b=(\w+)", line)
        if state:
            seq, ms, caller, task_id, step = state.groups()
            states[int(seq)].append((int(ms), caller, task_id, step))
        sample = re.search(r"Trial36: (\d+) t(\d+) .*? z=([-\d.]+) .*?J(\d)A(\d)", line)
        if sample:
            seq, ms, z, jump, air = sample.groups()
            samples[int(seq)].append((int(ms), float(z), int(jump), int(air)))

            surface = re.search(r"clearance=([-\d.]+) feet=([-\d.]+),([-\d.]+)", line)
            if surface:
                clearance, left, right = map(float, surface.groups())
                ground[int(seq), int(ms)] = clearance, min(left, right)

    cases = list(range(1, 20))
    if extended:
        cases.extend(range(23, 35))
    for seq in cases:
        route = "direct" if seq in (1, 12, 17, 18) else "controller"
        if player:
            if route == "direct":
                continue
            route = "player"
            if len(requests[seq]) != 1 or not requests[seq][0][1]:
                yield seq, route, "missing, repeated or rejected request"
                continue
            start = requests[seq][0][0]
            if tasks[seq] or motion[seq] != [start]:
                yield seq, route, "unexpected motion path"
                continue
            trace = [row for row in states[seq] if start <= row[0] <= start + 2000]
            if ([(r[1], r[3]) for r in trace] != [("2FDB2A5", "1"), ("2FE0E8A", "2")]
                    or trace[0][2] != trace[1][2] or trace[0][0] >= trace[1][0]):
                yield seq, route, "missing or inconsistent P2 animation states"
                continue
        elif len(tasks[seq]) != 1 or tasks[seq][0][1] != "ACCEPTED":
            yield seq, route, "missing, repeated or rejected task"
            continue
        else:
            start = tasks[seq][0][0]
        before = [row for row in samples[seq] if row[0] <= start]
        after = [row for row in samples[seq] if start <= row[0] <= start + 2000]
        if not before or start - before[-1][0] > 100 or not after or after[-1][0] < start + 1200:
            yield seq, route, "incomplete trace"
            continue
        jumping = [row for row in after if row[2]]
        rise = max((row[1] - before[-1][1] for row in jumping), default=0.)
        air = sum(row[3] for row in after)
        # Trial36 prints z to two decimal places. Compare in those units.
        result = "arc" if round(rise, 2) >= .10 else "flat" if jumping else "no jump"
        if player and jumping and not any(row[0] > jumping[-1][0] and not row[3] for row in after):
            result = "landing unconfirmed"
        metrics = f"J={len(jumping)} A={air} dz(J)={rise:+.2f} m"
        ref = ground.get((seq, before[-1][0]))
        if jumping and ref and all((seq, row[0]) in ground for row in jumping):
            # Report local clearance independently from the historical world-Z criterion.
            local = [ground[seq, row[0]] for row in jumping]
            metrics += f" dGround={max(h for h, _ in local) - ref[0]:+.3f}"
            metrics += f" dFeet={max(h + foot for h, foot in local) - sum(ref):+.3f}"
        elif extended and jumping:
            result = "missing ground trace"
        yield seq, route, result, metrics


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--player", action="store_true", help="require the P1 motion path on P2")
    parser.add_argument("--extended", action="store_true", help="check combined player runs with cases 23-34")
    args = parser.parse_args()
    rows = list(summarize(args.log.read_text(encoding="utf-8", errors="replace"),
                          args.player or args.extended, args.extended))
    for row in rows:
        print(*row, sep="\t")
    # Direct native calls are diagnostic controls, not controller acceptance tests.
    raise SystemExit(int(any(len(row) < 4 or (row[1] != "direct" and row[2] != "arc")
                             for row in rows)))
