"""Offline matched serial diagnostic comparison; Python 3, no device access.

Run from the directory containing the pinned transport_capture.py:
  python transport_pair_compare.py --count 60 --warmup 10 --out paired.json \
    local=off.txt radio-local=on.txt s3=s3.txt c3=c3.txt
Each invocation is ONE repetition/transport; do not pool outage and steady state.
Optional outage arm is not accepted here: retain separately timed recovery logs.
"""
import argparse
import hashlib
import json
from pathlib import Path

from transport_capture import read_jobs, stats

ARMS = ("local", "radio-local", "s3", "c3")


def paired(reference, candidate):
    """Positive delta means candidate took longer. Keep all completed jobs."""
    pairs = [(b["elapsed_us"] - a["elapsed_us"], b["mode"])
             for a, b in zip(reference, candidate)]
    def summarize(deltas):
        return {"delta_us": stats(deltas),
                "min_delta_us": min(deltas) if deltas else None,
                "faster": sum(d < 0 for d in deltas),
                "equal": sum(d == 0 for d in deltas),
                "slower": sum(d > 0 for d in deltas)}
    return {"all": summarize([d for d, _ in pairs]),
            "remote": summarize([d for d, mode in pairs if mode == "remote"]),
            "local_completion": summarize([d for d, mode in pairs if mode == "local"])}


def compare(captures, count, warmup):
    if set(captures) != set(ARMS) or not 0 <= warmup < count <= 100000:
        raise ValueError("require four named arms and 0 <= warmup < count <= 100000")
    identities = {label: hashlib.sha256(captures[label]).hexdigest() for label in ARMS}
    if len(set(identities.values())) != len(ARMS):
        raise ValueError("duplicate raw capture across arms")
    rows = {label: read_jobs(captures[label].decode("utf-8-sig"), count) for label in ARMS}
    for label in ARMS:
        if [r["grid"] for r in rows[label]] != [r["grid"] for r in rows["local"]]:
            raise ValueError(f"{label}: grid mismatch against radio-off reference")
    for label in ARMS[:2]:
        if any(r["mode"] != "local" for r in rows[label]):
            raise ValueError(f"{label}: reference must be all-local including warmup")
    timed = {label: rows[label][warmup:] for label in ARMS}
    return {"schema": 1, "evidence": "operator-supplied serial diagnostic; provenance not authenticated",
            "count": count, "warmup": warmup,
            "capture_sha256": identities,
            "radio_cost_vs_off": paired(timed["local"], timed["radio-local"]),
            "node_vs_radio_local": {label: paired(timed["radio-local"], timed[label]) for label in ARMS[2:]},
            "node_vs_radio_off": {label: paired(timed["local"], timed[label]) for label in ARMS[2:]},
            "limitations": ["Paired completion time, not kernel time, RF RTT or audio performance.",
                            "Local completion is not proof of timeout or fallback cause; inspect status and outage logs.",
                            "Remote-only results exclude local completions; use all-job results for net benefit.",
                            "Exact duplicate raw captures are rejected; distinct digests and labels do not establish independent captures, device identity or physical provenance.",
                            "Record local service costs and all failed/incomplete arms separately; do not pool repetitions."]}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--count", type=int, required=True)
    p.add_argument("--warmup", type=int, default=0)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("capture", nargs="+", metavar="LABEL=PATH")
    a = p.parse_args()
    try:
        captures, paths = {}, set()
        for item in a.capture:
            label, sep, raw = item.partition("=")
            if not sep or label not in ARMS or label in captures or not raw:
                raise ValueError("require one LABEL=PATH for each named arm")
            path = Path(raw).resolve(strict=True)
            if path in paths or path == a.out.resolve():
                raise ValueError("capture paths must be distinct and not the output")
            paths.add(path)
            captures[label] = path.read_bytes()
        report = compare(captures, a.count, a.warmup)
        with a.out.open("x", encoding="utf-8") as f:
            f.write(json.dumps(report, indent=2) + "\n")
    except (ValueError, OSError) as exc:
        p.exit(2, f"capture rejected: {exc}\n")


if __name__ == "__main__":
    main()
