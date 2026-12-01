import numpy as np
import pandas as pd

raw = pd.read_csv("results/seawulf/raw_timings.csv")
summary = pd.read_csv("results/seawulf/summary.csv")

errors = []

for _, row in summary.iterrows():
    run_id = row["run_id"]
    method = row["method"]

    times = raw.loc[
        (raw["run_id"] == run_id) &
        (raw["method"] == method),
        "time_s"
    ].to_numpy()

    mpi_times = raw.loc[
        (raw["run_id"] == run_id) &
        (raw["method"] == "mpi"),
        "time_s"
    ].to_numpy()

    median = np.median(times)

    expected = {
        "median_s": median,
        "mean_s": np.mean(times),
        "stddev_s": np.std(times, ddof=1),
        "iqr_s": np.percentile(times, 75)
                 - np.percentile(times, 25),
        "speedup": np.median(mpi_times) / median,
        "bandwidth_gbps": 8 * row["count"] / (1e9 * median)
    }

    for metric, value in expected.items():
        if not np.isclose(row[metric], value,
                          rtol=1e-9, atol=1e-12):
            errors.append((run_id, method, metric))

print("Summary rows checked:", len(summary))
print("Statistics checked:", len(summary) * 6)
print("Mismatches:", len(errors))

for error in errors:
    print(error)

print("PASSED" if not errors else "FAILED")