from pathlib import Path

import pandas as pd
import matplotlib.pyplot as plt

DATA_PATH = Path("data/data.csv")
OUTPUT_DIR = Path("report")
MERGE_COLUMN = "MergeSortMs"
COUNTING_COLUMN = "CountingSortMatchMs"

df = pd.read_csv(DATA_PATH)
required_columns = {"Size", MERGE_COLUMN, COUNTING_COLUMN}
missing_columns = required_columns.difference(df.columns)
if missing_columns:
    raise ValueError(f"{DATA_PATH} is missing required columns: {', '.join(sorted(missing_columns))}")
if df.empty:
    raise ValueError(f"{DATA_PATH} contains no benchmark measurements.")

df = df.sort_values("Size")
OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

# Derive the crossover from the current run rather than using a stale constant.
faster_counting = df.loc[df[COUNTING_COLUMN] < df[MERGE_COLUMN], "Size"]
crossover_x = int(faster_counting.iloc[0]) if not faster_counting.empty else None

graphs = [
    (OUTPUT_DIR / "small_inputs.png", 5, 100, "Small Inputs (5-100)"),
    (OUTPUT_DIR / "transition_region.png", 500, 1200, "Transition Region (500-1200)"),
    (OUTPUT_DIR / "large_inputs.png", 1000, 20000, "Large Inputs (1000-20000)"),
]

for filename, low, high, title in graphs:
    subset = df[(df["Size"] >= low) & (df["Size"] <= high)]
    if subset.empty:
        continue

    plt.figure(figsize=(10, 6))
    plt.plot(subset["Size"], subset[MERGE_COLUMN], marker="o", linewidth=2,
             markersize=6, label="Merge Sort O(n log n)")
    plt.plot(subset["Size"], subset[COUNTING_COLUMN], marker="s", linewidth=2,
             markersize=6, label="Counting Sort O(n + K)")

    if crossover_x is not None and low <= crossover_x <= high:
        plt.axvline(x=crossover_x, color="red", linestyle="--", linewidth=2,
                    label=f"Observed crossover ({crossover_x})")

    plt.title(title)
    plt.xlabel("Dataset Size (records)")
    plt.ylabel("Average Matching Time (ms)")
    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(filename, dpi=300)
    plt.close()

plt.figure(figsize=(10, 6))
plt.plot(df["Size"], df[MERGE_COLUMN], marker="o", linewidth=2,
         label="Merge Sort O(n log n)")
plt.plot(df["Size"], df[COUNTING_COLUMN], marker="s", linewidth=2,
         label="Counting Sort O(n + K)")

if crossover_x is not None:
    plt.axvline(x=crossover_x, color="red", linestyle="--", linewidth=2,
                label=f"Observed crossover ({crossover_x})")

plt.yscale("log")
plt.title("Matching Performance Comparison (Logarithmic Scale)")
plt.xlabel("Dataset Size (records)")
plt.ylabel("Average Matching Time (ms, log scale)")
plt.grid(True, which="both", linestyle="--", alpha=0.5)
plt.legend()
plt.tight_layout()
plt.savefig(OUTPUT_DIR / "logarithmic_comparison.png", dpi=300)
plt.close()

if crossover_x is None:
    print("Counting Sort did not outperform Merge Sort at any measured input size.")
else:
    print(f"First measured size where Counting Sort is faster: {crossover_x}")

print("Benchmark graphs generated in report/.")
