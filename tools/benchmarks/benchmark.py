import subprocess
import re
import time
import statistics
from rdkit import Chem # Assumindo RDKit instalado

# --- Configuration ---
LIBSML_BENCHMARKS = {
    "tox21": "./libsml-git/tests/benchmark_tox21",
    "canonicalization": "./libsml-git/tests/benchmark_canonicalization",
    "stereochemistry": "./libsml-git/tests/benchmark_stereochemistry",
}
DATASET_PATH = "./libsml-git/tests/datasets/tox21_smiles.csv"
NUM_REPETITIONS = 5
TARGET_THROUGHPUT_MOL_PER_SEC = 1_000_000

# --- Helper Functions ---
def run_c_benchmark(command, name):
    print(f"Running C benchmark: {name} ({NUM_REPETITIONS} repetitions)...")
    results = []
    for i in range(NUM_REPETITIONS):
        print(f"  Repetition {i+1}/{NUM_REPETITIONS}...")
        process = subprocess.run([command], capture_output=True, text=True, check=True)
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

def print_summary(benchmark_name, results):
    throughputs = [r["throughput"] for r in results]
    latencies = [r["latency"] for r in results]
    success_rates = [r["success_rate"] for r in results]

    avg_throughput = statistics.mean(throughputs)
    std_throughput = statistics.stdev(throughputs) if len(throughputs) > 1 else 0
    
    avg_latency = statistics.mean(latencies)
    std_latency = statistics.stdev(latencies) if len(latencies) > 1 else 0

    avg_success_rate = statistics.mean(success_rates)

    print(f"\n--- Results for {benchmark_name} ---")
    print(f"  Avg Throughput: {avg_throughput:,.0f} mol/s (Std Dev: {std_throughput:,.0f})")
    print(f"  Avg Latency:    {avg_latency:.2f} us/mol (Std Dev: {std_latency:.2f})")
    print(f"  Avg Success Rate: {avg_success_rate:.1f}%")
    print(f"  Target Gap:     {(TARGET_THROUGHPUT_MOL_PER_SEC / avg_throughput):.2f}x slower than target (Target: {TARGET_THROUGHPUT_MOL_PER_SEC:,.0f} mol/s)")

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

def benchmark_rdkit_with_tox21(smiles_list):
    print(f"\nRunning RDKit benchmark with Tox21 dataset ({len(smiles_list)} molecules)...")
    results = []
    for i in range(NUM_REPETITIONS):
        print(f"  Repetition {i+1}/{NUM_REPETITIONS}...")
        start_time = time.perf_counter()
        success_count = 0
        for smi in smiles_list:
            mol = Chem.MolFromSmiles(smi)
            if mol is not None:
                success_count += 1
        end_time = time.perf_counter()
        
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

    all_results = {}

    # 1. Run libsml C benchmarks
    for bench_name, bench_command in LIBSML_BENCHMARKS.items():
        results = run_c_benchmark(bench_command, bench_name)
        all_results[bench_name] = results
        
    # 2. Run RDKit benchmark with Tox21
    print("\n--- RDKit Benchmark ---")
    tox21_smiles = load_smiles_from_csv(DATASET_PATH)
    rdkit_tox21_results = benchmark_rdkit_with_tox21(tox21_smiles)
    all_results["rdkit_tox21"] = rdkit_tox21_results

    print("\n=== Benchmark Summary ===")
    for name, results_list in all_results.items():
        if results_list:
            avg_throughput = statistics.mean([r["throughput"] for r in results_list])
            avg_latency = statistics.mean([r["latency"] for r in results_list])
            avg_success = statistics.mean([r["success_rate"] for r in results_list])
            print(f"- {name.ljust(15)}: {avg_throughput:,.0f} mol/s | {avg_latency:.2f} us/mol | {avg_success:.1f}% success")
        else:
            print(f"- {name.ljust(15)}: No data")

    print("\nBenchmark pipeline completed.")