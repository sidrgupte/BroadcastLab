from flask import Flask, send_from_directory, request, jsonify
from pathlib import Path

import subprocess
import tempfile
from threading import Lock, Thread

import csv
import json

PRESENTATION_DIR = Path(__file__).resolve().parent
PROJECT_DIR = PRESENTATION_DIR.parent

BENCHMARK_EXE = PROJECT_DIR / "build" / "benchmark_broadcast"

CACHE_DIR = PRESENTATION_DIR / "data" / "local" / "cache"
CACHE_DIR.mkdir(parents=True, exist_ok=True)

app = Flask(
    __name__,
    static_folder=str(PRESENTATION_DIR),
    static_url_path="/assets-local"
)


@app.route("/")
def index():
    return send_from_directory(PRESENTATION_DIR, "index.html")

def read_benchmark_results(work_dir):
    summary_path = Path(work_dir) / "results/benchmark/summary.csv"

    results = {}

    with summary_path.open(newline="") as file:
        reader = csv.DictReader(file)

        for row in reader:
            results[row["method"]] = {
                "median_ms": float(row["median_s"]) * 1000,
                "mean_ms": float(row["mean_s"]) * 1000,
                "stddev_ms": float(row["stddev_s"]) * 1000,
                "iqr_ms": float(row["iqr_s"]) * 1000,
                "speedup": float(row["speedup"]),
                "bandwidth_gbs": float(row["bandwidth_gbps"])
            }

    return results

def get_cache_path(data):
    filename = (
        f"{data['topology']}_"
        f"p{data['processes']}_"
        f"n{data['count']}_"
        f"q{data['chunk_size']}_"
        f"w{WARMUPS}_r{REPETITIONS}.json"
    )

    return CACHE_DIR / filename


def load_cached_benchmark(data):
    path = get_cache_path(data)

    if not path.is_file():
        return None

    try:
        with path.open() as file:
            return json.load(file)

    except (OSError, json.JSONDecodeError):
        return None


def save_cached_benchmark(data, results):
    path = get_cache_path(data)
    temp_path = path.with_suffix(".tmp")

    payload = {
        "status": "completed",
        "parameters": data,
        "results": results
    }

    with temp_path.open("w") as file:
        json.dump(payload, file, indent=4)

    temp_path.replace(path)

    return payload

@app.route("/api/benchmark", methods=["POST"])
def benchmark():
    data = request.get_json(silent=True)

    if not isinstance(data, dict):
        return jsonify({"error": "Invalid JSON request"}), 400

    error = validate_parameters(data)

    if error is not None:
        return jsonify({"error": error}), 400

    # Check cached results
    if data.get("force") is not True:
        cached = load_cached_benchmark(data)

        if cached is not None:
            return jsonify({
                **cached,
                "source": "cache"
            })

    if data.get("cache_only") is True:
        return jsonify({
            "error": "Benchmark not cached yet. Please try again later."
        }), 404

    if not BENCHMARK_EXE.is_file():
        return jsonify({"error": "Benchmark executable not found"}), 500

    if not benchmark_lock.acquire(blocking=False):
        return jsonify({"error": "Another benchmark is running"}), 409

    try:
        with tempfile.TemporaryDirectory() as work_dir:
            run_benchmark(data, work_dir)

            results = read_benchmark_results(work_dir)

            payload = save_cached_benchmark(data, results)

            return jsonify({
                **payload,
                "source": "fresh"
            })

    except subprocess.TimeoutExpired:
        return jsonify({"error": "Benchmark timed out"}), 504

    except subprocess.CalledProcessError as exc:
        return jsonify({
            "error": "Benchmark execution failed",
            "details": exc.stderr
        }), 500

    except OSError as exc:
        return jsonify({"error": str(exc)}), 500

    finally:
        benchmark_lock.release()

def run_benchmark(data, work_dir):
    command = [
        "mpirun",
        "--oversubscribe",
        "-np", str(data["processes"]),
        str(BENCHMARK_EXE),
        data["topology"],
        str(data["count"]),
        str(data["chunk_size"]),
        str(WARMUPS),
        str(REPETITIONS),
        "local"
    ]

    return subprocess.run(
        command,
        cwd=work_dir,
        capture_output=True,
        text=True,
        timeout=BENCHMARK_TIMEOUT,
        check=True
    )

VALID_CONFIGURATIONS = {
    "torus_2d": {9, 64},
    "torus_3d": {27, 64},
    "hypercube": {8, 64}
}

MAX_BUFFER_BYTES = 512 * 1024**2
MAX_COUNT = 10_000_000
MIN_CHUNK_SIZE = 4096

WARMUPS = 2
REPETITIONS = 5

BENCHMARK_TIMEOUT = 120
# BENCHMARK_TIMEOUT = 0.1
benchmark_lock = Lock()

PRECOMPUTE_ON_STARTUP = False

def validate_parameters(data):
    topology = data.get("topology")
    processes = data.get("processes")
    count = data.get("count")
    chunk_size = data.get("chunk_size")

    if not isinstance(topology, str) or topology not in VALID_CONFIGURATIONS:
        return "Invalid topology"

    if type(processes) is not int:
        return "Invalid process count"

    if processes not in VALID_CONFIGURATIONS[topology]:
        return "Invalid topology-process combination"

    if type(count) is not int or not 1 <= count <= MAX_COUNT:
        return "Invalid message size"

    if type(chunk_size) is not int or not MIN_CHUNK_SIZE <= chunk_size <= count:
        return "Invalid chunk size"

    buffer_bytes = processes * count * 8

    if buffer_bytes > MAX_BUFFER_BYTES:
        return "Total buffer size exceeds 512 MiB"

    return None


def generate_benchmark_configurations():
    configurations = []

    # Prioritize default configurations
    for topology, process_counts in VALID_CONFIGURATIONS.items():
        for processes in sorted(process_counts):
            configurations.append({
                "topology": topology,
                "processes": processes,
                "count": 1_000_000,
                "chunk_size": 16384
            })

    # Remaining configurations
    for topology, process_counts in VALID_CONFIGURATIONS.items():
        for processes in sorted(process_counts):
            for count in [100_000, 1_000_000, 10_000_000]:
                for chunk in [4096, 16384, 65536, 262144]:

                    data = {
                        "topology": topology,
                        "processes": processes,
                        "count": count,
                        "chunk_size": chunk
                    }

                    if validate_parameters(data) is not None:
                        continue

                    if data not in configurations:
                        configurations.append(data)

    return configurations

def precompute_benchmarks():
    configurations = generate_benchmark_configurations()
    total = len(configurations)

    print(f"[CACHE] Preparing {total} configurations", flush=True)

    for idx, data in enumerate(configurations, start=1):

        with benchmark_lock:

            if load_cached_benchmark(data) is not None:
                print(f"[CACHE] {idx}/{total} Already cached", flush=True)
                continue

            print(f"[CACHE] {idx}/{total} Running {data}", flush=True)

            try:
                with tempfile.TemporaryDirectory() as work_dir:
                    run_benchmark(data, work_dir)

                    results = read_benchmark_results(work_dir)
                    save_cached_benchmark(data, results)

                print(f"[CACHE] {idx}/{total} Completed", flush=True)

            except Exception as exc:
                print(f"[CACHE] {idx}/{total} Failed: {exc}", flush=True)

    print("[CACHE] Precomputation finished", flush=True)


if __name__ == "__main__":

    worker = Thread(
        target=precompute_benchmarks,
        daemon=True
    )

    if PRECOMPUTE_ON_STARTUP:
        worker.start()

    app.run(
        host="127.0.0.1",
        port=5000,
        use_reloader=False
    )