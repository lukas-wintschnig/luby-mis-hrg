#!/usr/bin/env python3
# /// script
# dependencies = ["pandas", "matplotlib"]
# ///
"""Run Luby experiments and plot the results. Run from the repository root:

    uv run scripts/experiments.py run  results/<name> [target average degree, default 10]
    uv run scripts/experiments.py plot results/<name>
"""

import subprocess
import sys
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd
from matplotlib.ticker import MaxNLocator

BINARY = "build-profile/benchmark_hrg"
NS = [10**3, 10**4, 10**5, 10**6, 10**7, 10**8]
VARIANTS = ["luby", "luby-highdeg", "luby-highdeg-classes", "luby-lowdeg", "luby-lowdeg-classes"]

# Fixed color per luby variant which is then used throughout all plots
STYLE = {
    "luby":                 ("#2a78d6", "o"),
    "luby-highdeg":         ("#eb6834", "s"),
    "luby-lowdeg":          ("#1baf7a", "D"),
    "luby-lowdeg-classes":  ("#eda100", "^"),
    "luby-highdeg-classes": ("#e87ba4", "v"),
}
EXTRA_STYLES = [("#eda100", "v"), ("#e87ba4", "P"), ("#4a3aa7", "X")]

# One blue per n, light (small n) to dark (large n)
N_BLUES = ["#86b6ef", "#5598e7", "#2a78d6", "#1c5cab", "#104281", "#0d366b"]


def repetitions(n, deg):
    """(graphs, Luby runs per graph). The main experiment (deg = 10) uses more graphs for large n"""
    main = deg == 10
    if n <= 10**6:
        return 20, 50
    if n <= 10**7:
        return (20, 20) if main else (10, 20)
    return (10, 10) if main else (5, 10)


def run(out, deg):
    if (out / "runs.csv").exists():
        sys.exit(f"{out} already contains results - choose another folder.")
    out.mkdir(parents=True, exist_ok=True)

    for n in NS:
        graphs, luby_runs = repetitions(n, deg)
        for g in range(graphs):
            for variant in VARIANTS:
                print(f"deg={deg} n={n} graph={g} variant={variant}", flush=True)
                # All variants run on the same graphs and Luby seeds, so runs can be compared pairwise
                # hypergirgs seeds each thread with seed + thread id, so seeds must lie further apart than the thread count
                subprocess.run([
                    BINARY, "--n", str(n), "--deg", str(deg),
                    "--rseed", str(1000 * g + 1), "--aseed", str(1000 * g + 301), "--sseed", str(1000 * g + 601),
                    "--variant", variant, "--runs", str(luby_runs),
                    "--csv", out / "runs.csv",
                    "--round-csv", out / "rounds.csv",
                    "--degree-csv", out / "degrees.csv",
                ], check=True, stdout=subprocess.DEVNULL)


def style(variant):
    if variant not in STYLE:
        STYLE[variant] = EXTRA_STYLES.pop(0)
    return STYLE[variant]


def n_label(n):
    """Legend label in powers of ten, e.g. n = 10^3 or n = 2·10^7"""
    mantissa, exponent = f"{n:.0e}".split("e")
    power = f"10^{{{int(exponent)}}}"
    return f"$n = {power}$" if mantissa == "1" else f"$n = {mantissa} \\cdot {power}$"


def n_colours(ns):
    ns = sorted(ns)
    step = (len(N_BLUES) - 1) / max(len(ns) - 1, 1)
    return {n: N_BLUES[round(i * step)] for i, n in enumerate(ns)}


def save(fig, plots, name):
    fig.tight_layout()
    fig.savefig(plots / f"{name}.pdf")
    fig.savefig(plots / f"{name}.png", dpi=150)
    plt.close(fig)


def plot_rounds(runs, plots):
    fig, (ax_mean, ax_max) = plt.subplots(1, 2, figsize=(11, 4), sharey=True)
    for variant, data in runs.groupby("variant"):
        colour, marker = style(variant)
        stats = data.groupby("n").rounds.agg(["mean", "max"])
        ax_mean.plot(stats.index, stats["mean"], color=colour, marker=marker, label=variant)
        ax_max.plot(stats.index, stats["max"], color=colour, marker=marker, linestyle="--", label=variant)
    ax_mean.set(title="mean", ylabel="rounds")
    ax_max.set(title="maximum")
    for ax in (ax_mean, ax_max):
        ax.set(xscale="log", xlabel="number of nodes n")
        ax.yaxis.set_major_locator(MaxNLocator(integer=True))
    ax_mean.legend()
    save(fig, plots, "rounds_vs_n")


def plot_mis_size(runs, plots):
    fig, ax = plt.subplots()
    for variant, data in runs.groupby("variant"):
        colour, marker = style(variant)
        share = (data.mis_size / data.n).groupby(data.n).mean()
        ax.plot(share.index, share, color=colour, marker=marker, label=variant)
    ax.set(xscale="log", xlabel="number of nodes n", ylabel="MIS size / n")
    ax.legend()
    save(fig, plots, "mis_size_vs_n")


def plot_decision_rounds(degrees, plots):
    # Pool all runs per bin: total decision rounds / total nodes, not a mean of per-run means
    pooled = degrees.groupby(["variant", "n", "degree_min"]).agg(
        nodes=("nodes", "sum"), sum_round=("sum_decision_round", "sum"),
        max_round=("max_decision_round", "max")).reset_index()
    pooled["mean_round"] = pooled.sum_round / pooled.nodes
    pooled = pooled[pooled.degree_min > 0]  # log axis
    colours = n_colours(pooled.n.unique())

    for variant, data in pooled.groupby("variant"):
        fig, (ax_mean, ax_max) = plt.subplots(1, 2, figsize=(11, 4))
        for n, d in data.groupby("n"):
            ax_mean.plot(d.degree_min, d.mean_round, color=colours[n], marker="o", label=n_label(n))
            ax_max.plot(d.degree_min, d.max_round, color=colours[n], marker="o", label=n_label(n))
        ax_mean.set(ylabel="mean decision round", title=f"{variant}: mean")
        ax_max.set(ylabel="latest decision round", title=f"{variant}: latest")
        for ax in (ax_mean, ax_max):
            ax.set(xscale="log", xlabel="degree (bin lower bound)")
            ax.yaxis.set_major_locator(MaxNLocator(integer=True))
        ax_max.legend()
        save(fig, plots, f"decision_round_vs_degree_{variant}")


def plot_active(runs, rounds, plots):
    runs_per_n = runs.groupby(["variant", "n"]).size()
    colours = n_colours(rounds.n.unique())

    for variant, data in rounds.groupby("variant"):
        fig, ax = plt.subplots()
        for n, d in data.groupby("n"):
            decided = d.groupby("round").decided.sum()
            active = 1 - decided.cumsum() / (n * runs_per_n[(variant, n)])
            active = active[active > 0]  # log axis
            ax.plot(active.index + 1, active, color=colours[n], marker="o", label=n_label(n))
        ax.set(yscale="log", xlabel="after round", ylabel="share of nodes still active", title=variant)
        ax.xaxis.set_major_locator(MaxNLocator(integer=True))
        ax.legend()
        save(fig, plots, f"active_after_round_{variant}")


def compare_to_luby(runs):
    """Per (graph, seed): is the variant faster, equal or slower than plain Luby?"""
    key = ["n", "rseed", "aseed", "sseed", "luby_seed"]
    luby = runs[runs.variant == "luby"].set_index(key).rounds
    for variant, data in runs[runs.variant != "luby"].groupby("variant"):
        diff = data.set_index(key).rounds - luby
        table = pd.DataFrame({
            "faster": (diff < 0).groupby("n").mean(),
            "equal": (diff == 0).groupby("n").mean(),
            "slower": (diff > 0).groupby("n").mean(),
            "mean diff": diff.groupby("n").mean(),
        })
        print(f"\n{variant} vs. luby (share of paired runs):")
        print(table.round(3))


def plot(out):
    runs = pd.read_csv(out / "runs.csv")
    rounds = pd.read_csv(out / "rounds.csv")
    degrees = pd.read_csv(out / "degrees.csv")
    plots = out / "plots"
    plots.mkdir(exist_ok=True)

    plot_rounds(runs, plots)
    plot_mis_size(runs, plots)
    plot_decision_rounds(degrees, plots)
    plot_active(runs, rounds, plots)

    summary = runs.groupby(["variant", "n"]).agg(
        runs=("rounds", "size"), mean_rounds=("rounds", "mean"), max_rounds=("rounds", "max"),
        mis_share=("mis_size", "sum"))
    summary["mis_share"] /= summary.runs * summary.index.get_level_values("n")
    print(summary.round(3))
    if "luby" in set(runs.variant):
        compare_to_luby(runs)


if __name__ == "__main__":
    is_run = len(sys.argv) in (3, 4) and sys.argv[1] == "run"
    is_plot = len(sys.argv) == 3 and sys.argv[1] == "plot"
    if not (is_run or is_plot):
        sys.exit(__doc__)
    if is_run:
        run(Path(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) == 4 else 10.0)
    else:
        plot(Path(sys.argv[2]))
