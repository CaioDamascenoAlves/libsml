import csv
import subprocess

RDKIT_PYTHON_SCRIPT = """
import sys
from rdkit import Chem
from rdkit import RDLogger
RDLogger.DisableLog('rdApp.*')
smiles = sys.argv[1]
mol = Chem.MolFromSmiles(smiles)
if mol:
    sys.exit(0) # Success
else:
    sys.exit(1) # Failure
"""

DATASET_PATH = "benchmarks/datasets/tox21_smiles.csv"
LIBSML_BENCH_EXECUTABLE = "./build/benchmarks/benchmark_suite"

def check_rdkit(smiles):
    """Verifica se o RDKit consegue fazer o parse de um SMILES."""
    try:
        # Usa um script python inline para isolar a chamada ao RDKit
        subprocess.check_output(['python3', '-c', RDKIT_PYTHON_SCRIPT, smiles], stderr=subprocess.PIPE)
        return True
    except subprocess.CalledProcessError:
        return False

def check_libsml(smiles):
    """Verifica se a libsml consegue fazer o parse de um SMILES."""
    try:
        output = subprocess.check_output([LIBSML_BENCH_EXECUTABLE, '--debug', smiles], stderr=subprocess.PIPE)
        return "Resultado: SUCESSO" in output.decode('utf-8')
    except subprocess.CalledProcessError:
        return False

def main():
    print("Procurando por SMILES com isótopos que falham na libsml mas passam no RDKit...")
    
    smiles_to_test = []
    with open(DATASET_PATH, 'r') as f:
        reader = csv.reader(f)
        next(reader) # Pular cabeçalho
        for row in reader:
            if row and '[' in row[-1]: # Filtra candidatos a terem isótopos
                smiles_to_test.append(row[-1])

    found_count = 0
    for i, smiles in enumerate(smiles_to_test):
        if i % 100 == 0:
            print(f"  Analisando... {i}/{len(smiles_to_test)}")

        if check_rdkit(smiles):
            if not check_libsml(smiles):
                print(f"\nEncontrado SMILES problemático: {smiles}")
                found_count += 1
                if found_count >= 5: # Pega os 5 primeiros exemplos
                    break
    
    if found_count == 0:
        print("\nNenhum SMILES problemático encontrado com a amostragem atual.")
    else:
        print(f"\nAnálise concluída. Encontrados {found_count} exemplos.")

if __name__ == "__main__":
    main()
