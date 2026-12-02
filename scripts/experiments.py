#!/usr/bin/env python3
# /// script
# dependencies = ["pandas", "matplotlib"]
# ///
"""Run Luby experiments and plot the results. Run from the repository root:

    uv run scripts/experiments.py run  results/<name> [target average degree, default 10]
    uv run scripts/experiments.py plot results/<name>
    uv run scripts/experiments.py shattering results/<name>
    uv run scripts/experiments.py plot-shattering results/<name>
"""

import subprocess
import sys
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from matplotlib.ticker import MaxNLocator

BINARY = "build-profile/benchmark_hrg"
NS = [10**3, 10**4, 10**5, 10**6, 10**7, 10**8]
VARIANTS = ["luby", "luby-highdeg", "luby-highdeg-classes", "luby-lowdeg", "luby-lowdeg-classes"]
# hypergirgs seeds each thread with seed + thread id, so seeds must lie further apart than the thread count
SEED_STRIDE = 1000
SHATTERING_CONSTANTS = [100, 1000]
# Fixed colour and marker per shattering constant, used in the shattering plots
CONSTANT_STYLE = {100: ("#4a3aa7", "X"), 1000: ("#1baf7a", "D")}

# Fixed colour and marker per variant, used throughout all plots
STYLE = {
    "luby":                 ("#2a78d6", "o"),
    "luby-highdeg":         ("#eb6834", "s"),
    "luby-highdeg-classes": ("#e87ba4", "v"),
    "luby-lowdeg":          ("#1baf7a", "D"),
    "luby-lowdeg-classes":  ("#eda100", "^"),
    "shattering":           ("#4a3aa7", "X"),
}

# Light (small n) to dark (large n)
N_BLUES = ["#86b6ef", "#5598e7", "#2a78d6", "#1c5cab", "#104281", "#0d366b"]

# --- Experiment Runner ---
def repetitions(n, deg):
    """Return (graphs, luby_runs_per_graph). Main experiment (deg=10) uses more graphs for large n."""
    is_main = deg == 10
    if n <= 10**6:
        return (20, 50)
    if n <= 10**7:
        return (20, 20) if is_main else (10, 20)
    return (10, 10) if is_main else (5, 10)

def repetitions_shattering(n):
    """Return (graphs, luby_runs_per_graph). Large n use less grapghs and less runs than small n."""
    if n <= 10**6:
        return (20, 50)
    if n <= 10**7:
        return (40, 20)
    return (20, 10)


def run_experiments(out, deg):
    if (out / "runs.csv").exists():
        sys.exit(f"{out} already contains results - choose another folder.")
    out.mkdir(parents=True, exist_ok=True)

    for n in NS:
        graphs, luby_runs = repetitions(n)
        for g in range(graphs):
            base = SEED_STRIDE * g
            for variant in VARIANTS:
                print(f"deg={deg} n={n} graph={g} variant={variant}", flush=True)
                # All variants run on the same graphs and Luby seeds, so runs can be compared pairwise
                subprocess.run([
                    BINARY,
                    "--n", str(n),
                    "--deg", str(deg),
                    "--rseed", str(base + 1),
                    "--aseed", str(base + 301),
                    "--sseed", str(base + 601),
                    "--variant", variant,
                    "--runs", str(luby_runs),
                    "--csv", out / "runs.csv",
                    "--round-csv", out / "rounds.csv",
                    "--degree-csv", out / "degrees.csv",
                ], check=True, stdout=subprocess.DEVNULL)

def run_shattering(out):
  if (out / "components.csv").exists():
    sys.exit(f"{out} already contains results - choose another folder.")
  out.mkdir(parents=True, exist_ok=True)

  for n in NS:
    graphs, luby_runs = repetitions_shattering(n)
    for g in range(graphs):
      base = SEED_STRIDE * g
      for c in SHATTERING_CONSTANTS:
        print(f"n={n} graph={g} shattering constant={c}", flush=True)
        subprocess.run([
            BINARY,
            "--n", str(n),
            "--rseed", str(base + 1),
            "--aseed", str(base + 301),
            "--sseed", str(base + 601),
            "--variant", "shattering",
            "--runs", str(luby_runs),
            "--shattering-constant", str(c),
            "--component-csv", out / "components.csv",
        ], check=True, stdout=subprocess.DEVNULL)

# --- Plotting Helpers ---
def n_label(n):
    """Format n in LaTeX powers of ten, e.g. $n = 10^{3}$ or $n = 2 \\cdot 10^{7}$."""
    mantissa, exp = f"{n:.0e}".split("e")
    power = f"10^{{{int(exp)}}}"
    return f"$n = {power}$" if mantissa == "1" else f"$n = {mantissa} \\cdot {power}$"


def n_colours(ns):
    ns = sorted(ns)
    step = (len(N_BLUES) - 1) / max(len(ns) - 1, 1)
    return {n: N_BLUES[round(i * step)] for i, n in enumerate(ns)}


def save_fig(fig, plots_dir, name):
    fig.tight_layout()
    fig.savefig(plots_dir / f"{name}.pdf")
    fig.savefig(plots_dir / f"{name}.png", dpi=150)
    plt.close(fig)


# --- Plots ---
def plot_rounds(runs, plots):
    fig, (ax_mean, ax_max) = plt.subplots(1, 2, figsize=(11, 4), sharey=True)

    for variant, data in runs.groupby("variant"):
        colour, marker = STYLE[variant]
        stats = data.groupby("n")["rounds"].agg(["mean", "max"])
        ax_mean.plot(stats.index, stats["mean"], color=colour, marker=marker, label=variant)
        ax_max.plot(stats.index, stats["max"], color=colour, marker=marker, linestyle="--", label=variant)

    ax_mean.set(title="mean", ylabel="rounds")
    ax_max.set(title="maximum")
    for ax in (ax_mean, ax_max):
        ax.set(xscale="log", xlabel="number of nodes n")
        ax.yaxis.set_major_locator(MaxNLocator(integer=True))
    ax_mean.legend()
    save_fig(fig, plots, "rounds_vs_n")


def plot_mis_size(runs, plots):
    fig, ax = plt.subplots()

    for variant, data in runs.groupby("variant"):
        colour, marker = STYLE[variant]
        share = data.groupby("n")["mis_share"].mean()
        ax.plot(share.index, share, color=colour, marker=marker, label=variant)

    ax.set(xscale="log", xlabel="number of nodes n", ylabel="MIS size / n")
    ax.legend()
    save_fig(fig, plots, "mis_size_vs_n")


def plot_decision_rounds(degrees, plots):
    # Pool all runs per bin: total decision rounds / total nodes
    pooled = degrees.groupby(["variant", "n", "degree_min"], as_index=False).agg(
        nodes=("nodes", "sum"),
        sum_round=("sum_decision_round", "sum"),
        max_round=("max_decision_round", "max"),
    )
    pooled["mean_round"] = pooled["sum_round"] / pooled["nodes"]
    pooled = pooled[pooled["degree_min"] > 0]  # required for log x-axis
    colours = n_colours(pooled["n"].unique())

    for variant, data in pooled.groupby("variant"):
        fig, (ax_mean, ax_max) = plt.subplots(1, 2, figsize=(11, 4))
        for n, d in data.groupby("n"):
            kw = dict(color=colours[n], marker="o", label=n_label(n))
            ax_mean.plot(d["degree_min"], d["mean_round"], **kw)
            ax_max.plot(d["degree_min"], d["max_round"], **kw)

        ax_mean.set(ylabel="mean decision round", title=f"{variant}: mean")
        ax_max.set(ylabel="latest decision round", title=f"{variant}: latest")
        for ax in (ax_mean, ax_max):
            ax.set(xscale="log", xlabel="degree (bin lower bound)")
            ax.yaxis.set_major_locator(MaxNLocator(integer=True))
        ax_max.legend()
        save_fig(fig, plots, f"decision_round_vs_degree_{variant}")


def plot_active(runs, rounds, plots):
    runs_per_n = runs.groupby(["variant", "n"]).size()
    colours = n_colours(rounds["n"].unique())

    for variant, data in rounds.groupby("variant"):
        fig, ax = plt.subplots()
        for n, d in data.groupby("n"):
            decided = d.groupby("round")["decided"].sum()
            active = 1 - decided.cumsum() / (n * runs_per_n[(variant, n)])
            active = active[active > 0]  # required for log y-axis
            ax.plot(active.index + 1, active, color=colours[n], marker="o", label=n_label(n))

        ax.set(yscale="log", xlabel="after round", ylabel="share of nodes still active", title=variant)
        ax.xaxis.set_major_locator(MaxNLocator(integer=True))
        ax.legend()
        save_fig(fig, plots, f"active_after_round_{variant}")

# --- Plots for shattering ---
def scaled_reference(ns, f, anchor_n, anchor_value):
    """Reference curve f(n), scaled so that it passes through (anchor_n, anchor_value)."""
    return f(ns) * anchor_value / f(anchor_n)


def plot_largest_component(stats, plots):
    fig, (ax_abs, ax_ratio) = plt.subplots(1, 2, figsize=(11, 4))

    for c, data in stats.groupby("shattering_constant"):
        colour, marker = CONSTANT_STYLE[c]
        ns = data["n"]
        ax_abs.plot(ns, data["mean_largest"], color=colour, marker=marker, label=f"c = {c}: mean")
        ax_abs.plot(ns, data["max_largest"], color=colour, marker=marker, linestyle="--", label=f"c = {c}: max")
        ax_ratio.plot(ns, data["mean_largest"] / np.log(ns), color=colour, marker=marker, label=f"c = {c}: mean")
        ax_ratio.plot(ns, data["max_largest"] / np.log(ns), color=colour, marker=marker, linestyle="--",
                      label=f"c = {c}: max")

    # References log n and log^2 n, both through the largest maximum at the smallest n
    ns = np.array(sorted(stats["n"].unique()), dtype=float)
    first = stats[stats["n"] == ns[0]]
    anchor = first["max_largest"].max()
    ax_abs.plot(ns, scaled_reference(ns, np.log, ns[0], anchor), color="grey", linestyle=":", label="$\\log n$ (scaled)")
    ax_abs.plot(ns, scaled_reference(ns, lambda x: np.log(x) ** 2, ns[0], anchor), color="grey", linestyle="-.",
                label="$\\log^2 n$ (scaled)")

    ax_abs.set(ylabel="largest undecided component", title="largest component")
    ax_ratio.set(ylabel="largest component / $\\ln n$", title="largest component relative to $\\ln n$")
    for ax in (ax_abs, ax_ratio):
        ax.set(xscale="log", xlabel="number of nodes n")
        ax.set_ylim(bottom=0)
    ax_abs.legend()
    save_fig(fig, plots, "shattering_largest_component_vs_n")


def plot_step1_share(stats, plots):
    fig, ax = plt.subplots()

    for c, data in stats.groupby("shattering_constant"):
        colour, marker = CONSTANT_STYLE[c]
        ns = data["n"].to_numpy(dtype=float)
        share = data["step1_share"].to_numpy()
        ax.plot(ns, share, color=colour, marker=marker, label=f"c = {c}")
        # Reference (log n)^-6 through the value at the largest n: compare the slope, not the height
        ax.plot(ns, scaled_reference(ns, lambda x: np.log(x) ** -6, ns[-1], share[-1]), color=colour,
                linestyle=":", label=f"$(\\ln n)^{{-6}}$ (scaled to c = {c})")

    ax.set(xscale="log", yscale="log", xlabel="number of nodes n", ylabel="$|W| / n$ (active in step 1)")
    ax.legend()
    save_fig(fig, plots, "shattering_step1_share_vs_n")


# --- Summary & CLI ---
def compare_to_luby(runs):
    """Compare each variant pairwise against plain Luby on the same (graph, seed)."""
    key = ["n", "rseed", "aseed", "sseed", "luby_seed"]
    luby = runs[runs["variant"] == "luby"].set_index(key)["rounds"]

    for variant, data in runs[runs["variant"] != "luby"].groupby("variant"):
        diff = data.set_index(key)["rounds"] - luby
        table = pd.DataFrame({
            "faster": (diff < 0).groupby("n").mean(),
            "equal": (diff == 0).groupby("n").mean(),
            "slower": (diff > 0).groupby("n").mean(),
            "mean diff": diff.groupby("n").mean(),
        })
        print(f"\n{variant} vs. luby (share of paired runs):")
        print(table.round(3))

def plot_results(out):
    runs = pd.read_csv(out / "runs.csv")
    runs["mis_share"] = runs["mis_size"] / runs["n"]
    rounds = pd.read_csv(out / "rounds.csv")
    degrees = pd.read_csv(out / "degrees.csv")

    plots = out / "plots"
    plots.mkdir(exist_ok=True)

    plot_rounds(runs, plots)
    plot_mis_size(runs, plots)
    plot_decision_rounds(degrees, plots)
    plot_active(runs, rounds, plots)

    summary = runs.groupby(["variant", "n"]).agg(
        runs=("rounds", "size"),
        mean_rounds=("rounds", "mean"),
        max_rounds=("rounds", "max"),
        mis_share=("mis_share", "mean"),
    )
    print(summary.round(3))
    if "luby" in runs["variant"].values:
        compare_to_luby(runs)

def plot_shattering(out):
    components = pd.read_csv(out / "components.csv")
    components["undecided_share"] = components["undecided_nodes"] / components["n"]
    components["step1_share"] = components["step1_active_nodes"] / components["n"]

    plots = out / "plots"
    plots.mkdir(exist_ok=True)

    # One row per (shattering constant, n); mean and max over all graphs and runs
    stats = components.groupby(["shattering_constant", "n"], as_index=False).agg(
        runs=("largest_component", "size"),
        mean_largest=("largest_component", "mean"),
        max_largest=("largest_component", "max"),
        mean_components=("number_of_components", "mean"),
        undecided_share=("undecided_share", "mean"),
        step1_share=("step1_share", "mean"),
    )

    plot_largest_component(stats, plots)
    plot_step1_share(stats, plots)

    print(stats.set_index(["shattering_constant", "n"]).round(4).to_string())


if __name__ == "__main__":
    is_run = len(sys.argv) in (3, 4) and sys.argv[1] == "run"
    is_plot = len(sys.argv) == 3 and sys.argv[1] == "plot"
    is_shattering = len(sys.argv) == 3 and sys.argv[1] == "shattering"
    is_plot_shattering = len(sys.argv) == 3 and sys.argv[1] == "plot-shattering"
    if not (is_run or is_plot or is_shattering or is_plot_shattering):
        sys.exit(__doc__)
    if is_run:
        run_experiments(Path(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) == 4 else 10.0)
    elif is_shattering:
        run_shattering(Path(sys.argv[2]))
    elif is_plot_shattering:
        plot_shattering(Path(sys.argv[2]))
    else:
        plot_results(Path(sys.argv[2]))
