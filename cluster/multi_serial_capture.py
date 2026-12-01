"""Offline matched cyd-multi serial benchmark capture; no hardware access."""
import argparse
import hashlib
import json
from pathlib import Path
import re

START = "60 matched batches; reference compute measured outside batch; stop ends new batches"
ROW = re.compile(r"batch seed=(\d{1,10}) nodes=([012]) elapsed_us=(\d{1,19}) "
                 r"verify_local_us=(\d{1,19}) remote=([012]) local=([012]) "
                 r"match=([01]) grid=([0-9a-f]{8})", re.ASCII)
STATUS = re.compile(r"configured=1 nodes=([012]) active=0 running=0 batches=(\d{1,10}) "
                    r"remote=(\d{1,10}) local=(\d{1,10}) heap=(\d{1,10}) "
                    r"min_heap=(\d{1,10}) tx_busy=(\d{1,10}) tx_fail=(\d{1,10}) "
                    r"rx_drop=(\d{1,10}) rx_reject=(\d{1,10})", re.ASCII)
ARMS = {"local": 0, "s3": 1, "c3": 1, "mixed": 2, "mixed-outage": 2}


def summary(values):
    ordered = sorted(values)
    return {**{f"p{p}": ordered[(len(ordered)*p+99)//100-1] for p in (50, 95, 99)},
            "max": ordered[-1], "sum": sum(ordered)}


def parse(raw, arm):
    rows, started, terminal = [], False, None
    for line_no, line in enumerate(raw.decode("utf-8").splitlines(), 1):
        if line == START:
            if started:
                raise ValueError("multiple run markers")
            started = True
        elif line.startswith("batch seed="):
            m = ROW.fullmatch(line)
            if not started or terminal is not None or not m:
                raise ValueError(f"unexpected/malformed batch at line {line_no}")
            seed, nodes, elapsed, ref, remote, local, match = map(int, m.groups()[:7])
            if (seed != len(rows)+1 or seed > 60 or nodes != ARMS[arm] or
                    elapsed > 2**63-1 or ref > 2**63-1 or remote+local != 2 or
                    (nodes == 0 and remote != 0) or match != 1):
                raise ValueError(f"batch contract failed at line {line_no}")
            rows.append(dict(seed=seed, elapsed_us=elapsed, verify_local_us=ref,
                             remote=remote, local=local, grid=m[8]))
        elif line.startswith("configured=") and len(rows) == 60:
            m = STATUS.fullmatch(line)
            if not m or terminal is not None:
                raise ValueError(f"invalid/duplicate terminal status at line {line_no}")
            vals = list(map(int, m.groups()))
            if (vals[0] != ARMS[arm] or any(x > 2**32-1 for x in vals[1:]) or
                    vals[1] < 60 or vals[2] < sum(x["remote"] for x in rows) or
                    vals[3] < sum(x["local"] for x in rows) or vals[5] > vals[4]):
                raise ValueError("terminal status inconsistent with batch evidence")
            terminal = dict(zip(("nodes", "batches", "remote", "local", "heap", "min_heap",
                                 "tx_busy", "tx_fail", "rx_drop", "rx_reject"), vals))
    if not started or len(rows) != 60 or terminal is None:
        raise ValueError("need one complete 60-batch run and terminal status")
    return dict(arm=arm, nodes=ARMS[arm], log_sha256=hashlib.sha256(raw).hexdigest(),
                elapsed_us=summary([x["elapsed_us"] for x in rows]),
                verify_local_us=summary([x["verify_local_us"] for x in rows]),
                remote_cohorts=sum(x["remote"] for x in rows),
                local_cohorts=sum(x["local"] for x in rows),
                terminal_lifetime_status=terminal, batches=rows)


def compare(captures, firmware, board):
    if not re.fullmatch(r"[0-9a-fA-F]{64}", firmware) or not board.strip():
        raise ValueError("firmware SHA256 and board identity required")
    arms = [arm for arm, _ in captures]
    if len(set(arms)) != len(arms) or "local" not in arms or len(arms) < 2:
        raise ValueError("need unique arms including local and at least one remote arm")
    runs = {arm: parse(raw, arm) for arm, raw in captures}
    expected = [x["grid"] for x in runs["local"]["batches"]]
    for arm, run in runs.items():
        if [x["grid"] for x in run["batches"]] != expected:
            raise ValueError(f"cross-arm grid digest mismatch: {arm}")
    return dict(schema=1, profile="cyd-multi", firmware_sha256=firmware.lower(),
                board=board, evidence="operator-supplied logs; provenance not verified",
                matched_grid_digests=True, runs=runs)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--capture", nargs=2, action="append", required=True, metavar=("ARM", "LOG"))
    p.add_argument("--firmware-sha256", required=True)
    p.add_argument("--board", required=True)
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()
    try:
        if any(arm not in ARMS for arm, _ in a.capture):
            raise ValueError("unknown arm (local, s3, c3, mixed, mixed-outage)")
        result = compare([(arm, Path(path).read_bytes()) for arm, path in a.capture],
                         a.firmware_sha256, a.board)
        with a.out.open("x", encoding="utf-8") as f:
            json.dump(result, f, indent=2)
            f.write("\n")
    except (ValueError, OSError) as e:
        p.exit(2, f"capture rejected: {e}\n")


if __name__ == "__main__":
    main()
