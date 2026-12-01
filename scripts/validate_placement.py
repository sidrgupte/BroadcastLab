import pandas as pd

df = pd.read_csv("results/seawulf/rank_placement.csv")

errors = []

for run_id, group in df.groupby("run_id"):
    group = group.sort_values("rank")
    placement = group["placement"].iloc[0]

    hosts = group["hostname"].tolist()
    num_nodes = group["hostname"].nunique()

    expected_nodes = (
        1 if placement == "single_node"
        else int(placement.split("_")[0])
    )

    valid = (
        len(group) == 64
        and group["rank"].tolist() == list(range(64))
        and num_nodes == expected_nodes
        and all(group["hostname"].value_counts() == 64 // expected_nodes)
    )

    if placement.endswith("_contiguous"):
        expected = [
            host
            for host in dict.fromkeys(hosts)
            for _ in range(64 // expected_nodes)
        ]
        valid = valid and hosts == expected

    elif placement.endswith("_interleaved"):
        expected = hosts[:expected_nodes] * (64 // expected_nodes)
        valid = valid and hosts == expected

    if not valid:
        errors.append(run_id)

print("Configurations checked:", df["run_id"].nunique())
print("Placement distribution:")
print(df.groupby("placement")["run_id"].nunique())
print("Invalid configurations:", len(errors))
print("PASSED" if not errors else "FAILED")