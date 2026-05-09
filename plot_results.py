#!/usr/bin/env python3
import csv
import math
import os
from collections import defaultdict

import matplotlib.pyplot as plt

RESULTS = "results.csv"
OUTDIR = "plots"


def mean(xs):
    return sum(xs) / len(xs) if xs else float("nan")


def load_rows(path):
    rows = []
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rows.append({
                "impl": row["impl"],
                "V": int(row["V"]),
                "p": float(row["p"]),
                "T": int(row["T"]),
                "rep": int(row["rep"]),
                "time": float(row["time_s"]),
            })
    return rows


def ensure_outdir(path):
    if not os.path.isdir(path):
        os.makedirs(path)


def avg_by(rows, key_fields):
    buckets = defaultdict(list)
    for r in rows:
        key = tuple(r[k] for k in key_fields)
        buckets[key].append(r["time"])
    out = {}
    for key, vals in buckets.items():
        out[key] = mean(vals)
    return out


def plot_speedup_vs_threads(rows, V, p, baseline_impl, target_impl, outdir, baseline_p=None):
    avg = avg_by(rows, ["impl", "V", "p", "T"])
    ts = sorted({r["T"] for r in rows if r["V"] == V and r["p"] == p})
    if baseline_p is None:
        baseline_p = p
    base_t = avg.get((baseline_impl, V, baseline_p, 1))
    if base_t is None:
        return
    speedups = []
    for T in ts:
        t = avg.get((target_impl, V, p, T))
        if t is None:
            speedups.append(float("nan"))
        else:
            speedups.append(base_t / t)

    plt.figure(figsize=(6, 4))
    plt.plot(ts, speedups, marker="o")
    plt.xlabel("Threads (T)")
    plt.ylabel("Speedup vs {} T=1".format(baseline_impl))
    plt.title("Speedup vs Threads (V={}, p={}, base p={})".format(V, p, baseline_p))
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    out = os.path.join(outdir, "speedup_threads_V{}_p{}_base{}.png".format(V, p, baseline_p))
    plt.savefig(out)
    plt.close()


def plot_time_vs_threads(rows, V, p, impls, outdir):
    avg = avg_by(rows, ["impl", "V", "p", "T"])
    ts = sorted({r["T"] for r in rows if r["V"] == V and r["p"] == p})

    plt.figure(figsize=(6, 4))
    for impl in impls:
        ys = [avg.get((impl, V, p, T), float("nan")) for T in ts]
        plt.plot(ts, ys, marker="o", label=impl)

    plt.xlabel("Threads (T)")
    plt.ylabel("Time (s)")
    plt.title("Time vs Threads (V={}, p={})".format(V, p))
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    out = os.path.join(outdir, "time_threads_V{}_p{}.png".format(V, p))
    plt.savefig(out)
    plt.close()


def plot_speedup_vs_density(rows, V, T, baseline_impl, target_impl, outdir):
    avg = avg_by(rows, ["impl", "V", "p", "T"])
    ps = sorted({r["p"] for r in rows if r["V"] == V and r["T"] == T})
    base_t = avg.get((baseline_impl, V, 1.0, T))
    if base_t is None:
        return

    speedups = []
    for p in ps:
        t = avg.get((target_impl, V, p, T))
        if t is None:
            speedups.append(float("nan"))
        else:
            speedups.append(base_t / t)

    plt.figure(figsize=(6, 4))
    plt.plot(ps, speedups, marker="o")
    plt.xlabel("Edge probability (p)")
    plt.ylabel("Speedup vs {}".format(baseline_impl))
    plt.title("Speedup vs Density (V={}, T={})".format(V, T))
    plt.xscale("log")
    plt.gca().invert_xaxis()
    plt.grid(True, alpha=0.3, which="both")
    plt.tight_layout()
    out = os.path.join(outdir, "speedup_density_V{}_T{}.png".format(V, T))
    plt.savefig(out)
    plt.close()


def main():
    rows = load_rows(RESULTS)
    ensure_outdir(OUTDIR)

    # Example plots
    plot_speedup_vs_threads(rows, V=10000, p=0.01, baseline_impl="par-optim", target_impl="par-csr-opt", outdir=OUTDIR, baseline_p=1.0)
    plot_time_vs_threads(rows, V=10000, p=0.01, impls=["par-optim", "par-csr-opt"], outdir=OUTDIR)
    plot_speedup_vs_density(rows, V=10000, T=8, baseline_impl="par-optim", target_impl="par-csr-opt", outdir=OUTDIR)

    print("Plots written to", OUTDIR)


if __name__ == "__main__":
    main()
