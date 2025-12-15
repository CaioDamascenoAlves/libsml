import subprocess
import re
import time
import statistics
from rdkit import Chem
import os


# --- Configuration ---
script_dir = os.path.dirname(os.path.abspath(__file__))
build_dir_path = os.path.join(script_dir, "../../build/benchmarks")

LIBSML_BENCHMARKS = {
    "tox21": os.path.realpath(os.path.join(script_dir, "../../build/benchmarks/benchmark_tox21")),
    "canonicalization": os.path.realpath(os.path.join(script_dir, "../../build/benchmarks/benchmark_canonicalization")),
    "stereochemistry": os.path.realpath(os.path.join(script_dir, "../../build/benchmarks/benchmark_stereochemistry")),
}
DATASET_PATH = "benchmarks/datasets/tox21_smiles.csv"
NUM_REPETITIONS = 5
TARGET_THROUGHPUT_MOL_PER_SEC = 1_000_000

# --- Helper Functions ---
def run_c_benchmark(command, name):
    print(f"Running C benchmark: {name} ({NUM_REPETITIONS} repetitions)...")
    results = []
    for i in range(NUM_REPETITIONS):
        print(f"  Repetition {i+1}/{NUM_REPETITIONS}...", end="", flush=True)
        start_time = time.perf_counter()
        try:
            process = subprocess.run([command], capture_output=True, text=True, check=True, cwd=os.getcwd())
        except subprocess.CalledProcessError as e:
            print(f"  Error running C benchmark '{name}':")
            print(f"  Command: {e.cmd}")
            print(f"  Return Code: {e.returncode}")
            print(f"  Stdout: {e.stdout}")
            print(f"  Stderr: {e.stderr}")
            raise

        end_time = time.perf_counter()
        print(f" done in {end_time - start_time:.2f}s")
        output = process.stdout

        # Extract metrics
        throughput_match = re.search(r"Throughput:\s+([\d,]+)\s+molecules/second", output)
        latency_match = re.search(r"Average latency:\s+([\d.]+)\s+us/molecule", output)
        success_match = re.search(r"Successfully parsed:\s+\d+\s+\(([\d.]+)%\)", output)
        canon_success_match = re.search(r"Successfully canonicalized:\s+\d+\s+\(([\d.]+)%\)", output)
        
        current_throughput = float(throughput_match.group(1).replace(",", "")) if throughput_match else 0
        current_latency = float(latency_match.group(1)) if latency_match else 0

        if success_match:
            current_success = float(success_match.group(1))
        elif canon_success_match:
            current_success = float(canon_success_match.group(1))
        else:
            current_success = 0

        results.append({
            "throughput": current_throughput,
            "latency": current_latency,
            "success_rate": current_success,
        })
    return results

def load_smiles_from_csv(filepath):
    smiles_list = []
    with open(filepath, 'r') as f:
        # Skip header
        f.readline()
        for line in f:
            line = line.strip()
            if line:
                smiles = line.rsplit(',', 1)[-1] # Get last column
                smiles_list.append(smiles)
    return smiles_list

def benchmark_rdkit_with_tox21(smiles_list, sanitize):
    mode = "sanitized" if sanitize else "unsanitized"
    print(f"\nRunning RDKit benchmark ({mode}) with Tox21 dataset ({len(smiles_list)} molecules)...")
    results = []
    for i in range(NUM_REPETITIONS):
        print(f"  Repetition {i+1}/{NUM_REPETITIONS}...", end="", flush=True)
        start_time = time.perf_counter()
        success_count = 0
        for smi in smiles_list:
            mol = Chem.MolFromSmiles(smi, sanitize=sanitize)
            if mol is not None:
                success_count += 1
        end_time = time.perf_counter()
        print(f" done in {end_time - start_time:.2f}s")
        
        elapsed_time_s = (end_time - start_time)
        throughput = len(smiles_list) / elapsed_time_s if elapsed_time_s > 0 else 0
        latency = (elapsed_time_s * 1_000_000) / len(smiles_list) if len(smiles_list) > 0 else 0
        success_rate = (success_count / len(smiles_list)) * 100 if len(smiles_list) > 0 else 0

        results.append({
            "throughput": throughput,
            "latency": latency,
            "success_rate": success_rate,
        })
    return results

# --- Main Execution ---
if __name__ == "__main__":
    print("=== Unified libsml & RDKit Benchmark Pipeline ===\n")
    print(f"Current PATH: {os.environ.get('PATH')}")
    print(f"PYTHONPATH: {os.environ.get('PYTHONPATH')}")
    print(f"Current Working Directory (Python): {os.getcwd()}")

    all_results = {}

    # 1. Run libsml C benchmarks
    for bench_name, bench_command in LIBSML_BENCHMARKS.items():
        results = run_c_benchmark(bench_command, bench_name)
        all_results[bench_name] = results
        
    # 2. Run RDKit benchmarks
    tox21_smiles = load_smiles_from_csv(DATASET_PATH)
    all_results["rdkit_sanitized"] = benchmark_rdkit_with_tox21(tox21_smiles, sanitize=True)
    all_results["rdkit_unsanitized"] = benchmark_rdkit_with_tox21(tox21_smiles, sanitize=False)

    print("\n=== Benchmark Summary ===")
    print(f"{'Benchmark':<20} | {'Throughput (mol/s)':>20} | {'Latency (us/mol)':>18} | {'Success Rate':>15}")
    print("-" * 80)
    
    for name, results_list in all_results.items():
        if results_list:
            avg_throughput = statistics.mean([r["throughput"] for r in results_list])
            avg_latency = statistics.mean([r["latency"] for r in results_list])
            avg_success = statistics.mean([r["success_rate"] for r in results_list])
            print(f"- {name:<18} | {avg_throughput:>17,.0f} | {avg_latency:>18.2f} | {avg_success:>14.1f}%")
        else:
            print(f"- {name:<18} | {'No data':>17} | {'No data':>18} | {'No data':>15}")

    print("\nBenchmark pipeline completed.")