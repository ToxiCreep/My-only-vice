"""Summarize the isolated Trial36 jump runs without counting terrain changes as jumps."""

import argparse
import re
from collections import defaultdict
from pathlib import Path


def summarize(log):
    tasks = defaultdict(list)
    samples = defaultdict(list)
    for line in log.splitlines():
        task = re.search(r"LabTask\[(\d+) m=\d+ t(\d+)\]: .*?(\w+) type=0x1B7 ", line)
        if task:
            seq, ms, status = task.groups()
            tasks[int(seq)].append((int(ms), status))
        sample = re.search(r"Trial36: (\d+) t(\d+) .*? z=([-\d.]+) .*?J(\d)A(\d)", line)
        if sample:
            seq, ms, z, jump, air = sample.groups()
            samples[int(seq)].append((int(ms), float(z), int(jump), int(air)))

    for seq in range(1, 20):
        route = "direct" if seq in (1, 12, 17, 18) else "controller"
        if len(tasks[seq]) != 1 or tasks[seq][0][1] != "ACCEPTED":
            yield seq, route, "missing, repeated or rejected task"
            continue
        start = tasks[seq][0][0]
        before = [row for row in samples[seq] if row[0] <= start]
        after = [row for row in samples[seq] if start <= row[0] <= start + 2000]
        if not before or start - before[-1][0] > 100 or not after or after[-1][0] < start + 1200:
            yield seq, route, "incomplete trace"
            continue
        jumping = [row for row in after if row[2]]
        rise = max((row[1] - before[-1][1] for row in jumping), default=0.)
        air = sum(row[3] for row in after)
        result = "arc" if rise >= .10 else "flat" if jumping else "no jump"
        yield seq, route, result, f"J={len(jumping)} A={air} dz(J)={rise:+.2f} m"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    rows = list(summarize(args.log.read_text(encoding="utf-8", errors="replace")))
    for row in rows:
        print(*row, sep="\t")
    # Direct native calls are diagnostic controls, not controller acceptance tests.
    raise SystemExit(int(any(len(row) < 4 or (row[1] == "controller" and row[2] != "arc")
                             for row in rows)))
