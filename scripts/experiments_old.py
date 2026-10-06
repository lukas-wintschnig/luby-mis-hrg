#!/usr/bin/env python3
# /// script
# dependencies = ["pandas", "matplotlib"]
# ///
"""Run Luby experiments and plot the results. Run from the repository root:

    uv run scripts/experiments.py run  results/baseline
    uv run scripts/experiments.py plot results/baseline
"""

import subprocess
import sys
from pathlib import Path
from matplotlib.ticker import MaxNLocator

BINARY = "build-profile/benchmark_hrg"
NS = [10**3, 10**4, 10**5, 10**6, 10**7]
VARIANTS = ["luby", "luby-deg-hard", "luby-lowdeg"]


def repetitions(n):
    """(graphs, Luby runs per graph) - fewer repetitions for large n, where each run is expensive."""
    if n <= 10**6:
        return 20, 50
    if n <= 10**7:
        return 10, 20
    return 5, 10


def run(out):
    out.mkdir(parents=True, exist_ok=True)
    if (out / "runs.csv").exists():
        sys.exit(f"{out} already contains results - choose another folder.")

    for n in NS:
        graphs, luby_runs = repetitions(n)
        for g in range(graphs):
            for variant in VARIANTS:
                print(f"n={n} graph={g} variant={variant}", flush=True)
                # Every graph g gets its own seeds; all variants run on the same graphs and Luby seeds.
                # check=True stops the script if benchmark_hrg fails (e.g. invalid MIS -> exit code 1).
                subprocess.run([
                    BINARY, "--n", str(n),
                    "--rseed", str(3 * g + 1), "--aseed", str(3 * g + 2), "--sseed", str(3 * g + 3),
                    "--variant", variant, "--runs", str(luby_runs),
                    "--csv", str(out / "runs.csv"),
                    "--round-csv", str(out / "rounds.csv"),
                    "--degree-csv", str(out / "degrees.csv"),
                ], check=True, stdout=subprocess.DEVNULL)


def save(fig, plots, name):
    fig.tight_layout()
    fig.savefig(plots / f"{name}.pdf")  # for the thesis
    fig.savefig(plots / f"{name}.png", dpi=150)  # for a quick look


def plot(out):
    import matplotlib.pyplot as plt
    import pandas as pd

    runs = pd.read_csv(out / "runs.csv")
    rounds = pd.read_csv(out / "rounds.csv")
    degrees = pd.read_csv(out / "degrees.csv")
    plots = out / "plots"
    plots.mkdir(exist_ok=True)

    # 1) Rounds vs n: mean and maximum over all runs (all graphs x all Luby seeds)
    fig, ax = plt.subplots()
    ax.yaxis.set_major_locator(MaxNLocator(integer=True))
    for variant, data in runs.groupby("variant"):
        stats = data.groupby("n").rounds.agg(["mean", "max"])
        ax.plot(stats.index, stats["mean"], marker="o", label=f"{variant} (mean)")
        ax.plot(stats.index, stats["max"], marker="^", linestyle="--", label=f"{variant} (max)")
    ax.set(xscale="log", xlabel="number of nodes n", ylabel="rounds", title="Luby rounds vs. graph size")
    ax.legend()
    save(fig, plots, "rounds_vs_n")

    # 2) Decision round per degree bin, one line per n.
    #    Pool all runs: mean = sum of all decision rounds / number of nodes (not a mean of means).
    pooled = degrees.groupby(["variant", "n", "degree_min"]).agg(
        nodes=("nodes", "sum"), sum_round=("sum_decision_round", "sum"), max_round=("max_decision_round", "max"))
    pooled["mean_round"] = pooled.sum_round / pooled.nodes
    pooled = pooled.reset_index()
    pooled = pooled[pooled.degree_min > 0]  # degree 0 can't be shown on a log axis (always decided in round 0)

    for variant, data in pooled.groupby("variant"):
        fig, (ax_mean, ax_max) = plt.subplots(1, 2, figsize=(11, 4))
        for n, d in data.groupby("n"):
            ax_mean.plot(d.degree_min, d.mean_round, marker="o", label=f"n = {n:.0e}")
            ax_max.plot(d.degree_min, d.max_round, marker="o", label=f"n = {n:.0e}")
        ax_mean.set(xscale="log", xlabel="degree (bin lower bound)", ylabel="mean decision round",
                    title=f"{variant}: mean decision round")
        ax_max.set(xscale="log", xlabel="degree (bin lower bound)", ylabel="latest decision round",
                   title=f"{variant}: latest decision round")
        ax_max.legend()
        save(fig, plots, f"decision_round_vs_degree_{variant}")

    # 3) Share of nodes still active after each round (averaged over all runs), one line per n
    runs_per_n = runs.groupby(["variant", "n"]).size()
    for variant, data in rounds.groupby("variant"):
        fig, ax = plt.subplots()
        ax.xaxis.set_major_locator(MaxNLocator(integer=True))
        for n, d in data.groupby("n"):
            decided = d.groupby("round").decided.sum()
            active = 1 - decided.cumsum() / (n * runs_per_n[(variant, n)])
            active = active[active > 0]  # log axis: drop the final 0
            ax.plot(active.index + 1, active, marker="o", label=f"n = {n:.0e}")
        ax.set(yscale="log", xlabel="after round", ylabel="share of nodes still active",
               title=f"{variant}: how fast does the graph shrink?")
        ax.legend()
        save(fig, plots, f"active_after_round_{variant}")

    print(runs.groupby(["variant", "n"]).rounds.agg(["count", "mean", "max"]))


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ("run", "plot"):
        sys.exit(__doc__)
    {"run": run, "plot": plot}[sys.argv[1]](Path(sys.argv[2]))
