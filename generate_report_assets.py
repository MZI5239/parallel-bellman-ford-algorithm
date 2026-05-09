#!/usr/bin/env python3
import csv
import math
import os
from collections import defaultdict

RESULTS = "results.csv"
OUTDIR = "plots"
TABLES_TEX = "tables.tex"


def mean(xs):
    return sum(xs) / len(xs) if xs else float("nan")


def stdev(xs):
    if len(xs) < 2:
        return 0.0
    m = mean(xs)
    return math.sqrt(sum((x - m) ** 2 for x in xs) / (len(xs) - 1))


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


def avg_by(rows, key_fields):
    buckets = defaultdict(list)
    for r in rows:
        key = tuple(r[k] for k in key_fields)
        buckets[key].append(r["time"])
    out = {}
    for key, vals in buckets.items():
        out[key] = (mean(vals), stdev(vals))
    return out


def ensure_outdir(path):
    if not os.path.isdir(path):
        os.makedirs(path)


def write_tables(rows):
    avg = avg_by(rows, ["impl", "V", "p", "T"])

    def fmt(x):
        return f"{x:.6f}"

    lines = []

    # Table 1: Speedup vs density for V=10000, T=8
    V = 10000
    T = 8
    ps = [1.0, 0.05, 0.01, 0.001]
    lines.append("\\begin{table}[h]")
    lines.append("\\centering")
    lines.append("\\caption{Speedup of par-csr-opt vs par-optim at V=10000, T=8}")
    lines.append("\\begin{tabular}{lrrr}")
    lines.append("\\toprule")
    lines.append("p & par-optim time (s) & par-csr-opt time (s) & speedup \\")
    lines.append("\\midrule")
    for p in ps:
        base = avg.get(("par-optim", V, 1.0, T))
        test = avg.get(("par-csr-opt", V, p, T))
        if base and test:
            speedup = base[0] / test[0]
            lines.append(f"{p} & {fmt(base[0])} & {fmt(test[0])} & {speedup:.2f} \\")
    lines.append("\\bottomrule")
    lines.append("\\end{tabular}")
    lines.append("\\end{table}")
    lines.append("")

    # Table 2: Strong scaling for par-csr-opt at V=10000, p=0.01
    p = 0.01
    ts = [1, 2, 4, 8, 16]
    base = avg.get(("par-csr-opt", V, p, 1))
    base_time = base[0] if base else float("nan")
    lines.append("\\begin{table}[h]")
    lines.append("\\centering")
    lines.append("\\caption{Strong scaling for par-csr-opt at V=10000, p=0.01}")
    lines.append("\\begin{tabular}{rrrr}")
    lines.append("\\toprule")
    lines.append("T & mean time (s) & speedup & efficiency \\")
    lines.append("\\midrule")
    for T in ts:
        val = avg.get(("par-csr-opt", V, p, T))
        if val:
            speedup = base_time / val[0] if val[0] > 0 else float("nan")
            eff = speedup / T if T > 0 else float("nan")
            lines.append(f"{T} & {fmt(val[0])} & {speedup:.2f} & {eff:.2f} \\")
    lines.append("\\bottomrule")
    lines.append("\\end{tabular}")
    lines.append("\\end{table}")
    lines.append("")

    # Table 3: Dense comparison at V=10000, p=1.0
    p = 1.0
    ts = [1, 2, 4, 8, 16]
    lines.append("\\begin{table}[h]")
    lines.append("\\centering")
    lines.append("\\caption{Dense graph comparison at V=10000 (p=1.0)}")
    lines.append("\\begin{tabular}{lrrr}")
    lines.append("\\toprule")
    lines.append("T & par-optim time (s) & par-csr-opt time (s) & speedup \\")
    lines.append("\\midrule")
    for T in ts:
        base = avg.get(("par-optim", V, 1.0, T))
        test = avg.get(("par-csr-opt", V, p, T))
        if base and test:
            speedup = base[0] / test[0]
            lines.append(f"{T} & {fmt(base[0])} & {fmt(test[0])} & {speedup:.2f} \\")
    lines.append("\\bottomrule")
    lines.append("\\end{tabular}")
    lines.append("\\end{table}")
    lines.append("")

    with open(TABLES_TEX, "w", encoding="ascii") as f:
        f.write("\n".join(lines))


def main():
    rows = load_rows(RESULTS)
    ensure_outdir(OUTDIR)
    write_tables(rows)


if __name__ == "__main__":
    main()
