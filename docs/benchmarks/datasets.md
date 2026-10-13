# Benchmark Datasets for SMILES Parser Validation

## Overview

This document catalogs standard benchmark datasets used in the cheminformatics literature for validating SMILES parsers, molecular graph algorithms, and chemical machine learning models. Each dataset is justified by its academic pedigree, size characteristics, and chemical diversity.

libsml's published measurements use two of them: **ChEMBL 36** (2,854,815 SMILES, `benchmarks/datasets/chembl/chembl_smiles_only.txt`) and **Tox21** (7,831 molecules, `benchmarks/datasets/tox21/tox21.csv`). All results are in [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md). The other datasets are candidates for future validation.

---

## 1. ChEMBL Database

### Description
ChEMBL is a manually curated database of bioactive molecules with drug-like properties, maintained by the European Bioinformatics Institute (EMBL-EBI).

### Academic Usage
- **Primary Reference**: Gaulton et al. (2017) "The ChEMBL database in 2017" *Nucleic Acids Research*
- **Standard Use Cases**:
  - Drug discovery virtual screening validation
  - QSAR model training/testing
  - Chemical diversity analysis
  - Parser stress testing (real-world pharmaceutical compounds)

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | 2,854,815 SMILES in the ChEMBL 36 extract used by libsml |
| **SMILES Complexity** | High (stereochemistry, charged species, rare elements) |
| **Availability** | Public (CC BY-SA 3.0) |
| **Download** | https://www.ebi.ac.uk/chembl/ |
| **File Format** | SDF, TSV with SMILES |

### Relevance to libsml
- **Primary Validation Dataset**: libsml parses 2,854,815/2,854,815 (100.0%) molecules; ring perception shows 0 divergences against RingDecomposerLib on the full set
- **Performance Benchmark**: the 2.85M molecules are the dataset of libsml's canonical parse-throughput matrix
- **Edge Case Detection**: Contains exotic functional groups (boronic acids, metal complexes, etc.)

### Preprocessing Recommendations
```bash
# Extract SMILES from ChEMBL TSV
awk -F'\t' 'NR>1 {print $2}' chembl_36.tsv > chembl_smiles.txt

# Filter for organic subset (C, N, O, S, P, halogens only)
grep -v '\[Fe\]\|\[Pt\]\|\[Au\]' chembl_smiles.txt > chembl_organic.txt
```

---

## 2. ZINC Database (ZINC15/ZINC20)

### Description
ZINC is a free database of commercially-available compounds for virtual screening, maintained by the Irwin Lab at UCSF.

### Academic Usage
- **Primary Reference**: Irwin et al. (2020) "ZINC20 - A Free Ultralarge-Scale Chemical Database for Ligand Discovery" *J. Chem. Inf. Model.*
- **Standard Use Cases**:
  - High-throughput virtual screening (HTVS) benchmarks
  - Parallel parsing stress tests
  - Memory footprint optimization validation

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~1.4 billion (ZINC20, "In Stock" subset: 10M+) |
| **SMILES Complexity** | Moderate (drug-like, Lipinski compliant) |
| **Availability** | Public (subset downloads) |
| **Download** | https://zinc15.docking.org/ |
| **File Format** | `.smi` (SMILES + ID) |

### Relevance to libsml
- **Scalability Testing**: ZINC "In Stock" (10M molecules) validates $O(N)$ parsing complexity
- **Cache Locality Benchmarks**: Repeated parsing measures L1/L2 cache performance
- **Zero-Dependency FFI**: Popular for Python/Julia bindings in virtual screening pipelines

### Preprocessing Recommendations
```bash
# Download ZINC In-Stock subset
wget http://files.docking.org/2D/EA/EAED.smi

# Count unique SMILES (detect duplicates)
sort EAED.smi | uniq | wc -l
```

---

## 3. PubChem Compound Database

### Description
PubChem is the world's largest collection of freely accessible chemical information, maintained by NCBI.

### Academic Usage
- **Primary Reference**: Kim et al. (2023) "PubChem 2023 update" *Nucleic Acids Research*
- **Standard Use Cases**:
  - Parser robustness testing (malformed SMILES detection)
  - Chemical diversity coverage (contains non-drug compounds)
  - Canonicalization validation (same molecule, multiple SMILES)

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~110 million |
| **SMILES Complexity** | Extreme (isotopes, organometallics, polymers) |
| **Availability** | Public domain |
| **Download** | https://ftp.ncbi.nlm.nih.gov/pubchem/Compound/ |
| **File Format** | SDF, JSON, CSV with SMILES |

### Relevance to libsml
- **Stress Testing**: Contains pathological cases (1000+ atom polymers, nested branches)
- **Error Handling**: Invalid SMILES in user-submitted data validate error reporting
- **Morgan Algorithm Testing**: Highly symmetric molecules (buckyballs, fullerenes)

### Preprocessing Recommendations
```bash
# Extract first 1M SMILES for fast testing
zcat Compound_000000001_000500000.sdf.gz | \
  grep -A 1 '> <SMILES>' | grep -v '^--$' | head -1000000 > pubchem_1M.smi
```

---

## 4. DrugBank (Approved Drugs)

### Description
A comprehensive database of FDA-approved and experimental drugs.

### Academic Usage
- **Primary Reference**: Wishart et al. (2018) "DrugBank 5.0" *Nucleic Acids Research*
- **Standard Use Cases**:
  - Pharmaceutical relevance validation
  - Chirality handling tests (>60% of drugs are chiral)
  - Aromaticity detection (heterocycles common in drugs)

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~15,000 (approved + investigational) |
| **SMILES Complexity** | High (stereochemistry, charged groups) |
| **Availability** | Academic license required |
| **Download** | https://go.drugbank.com/releases/latest |
| **File Format** | XML, CSV with SMILES |

### Relevance to libsml
- **Gold Standard Validation**: Parser must correctly handle 100% of FDA-approved drugs
- **Stereochemistry Tests**: Contains extensive @/@@ (chiral) and E/Z notation
- **Small Dataset**: Suitable for unit tests in CI/CD pipelines

---

## 5. QM9 Dataset (Quantum Chemistry)

### Description
134k small organic molecules (≤9 heavy atoms) with DFT-computed quantum properties.

### Academic Usage
- **Primary Reference**: Ramakrishnan et al. (2014) "Quantum chemistry structures and properties of 134 kilo molecules" *Scientific Data*
- **Standard Use Cases**:
  - Machine learning model validation
  - Small molecule parsing correctness
  - Ring perception algorithm testing

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | 134,000 |
| **SMILES Complexity** | Low-Moderate (C, N, O, F only; ≤9 heavy atoms) |
| **Availability** | CC BY 4.0 |
| **Download** | https://figshare.com/collections/Quantum_chemistry_structures_and_properties_of_134_kilo_molecules/978904 |
| **File Format** | XYZ with SMILES in metadata |

### Relevance to libsml
- **Regression Testing**: Small size allows full-dataset validation in CI
- **Aromaticity Tests**: Contains benzene, pyrrole, furan derivatives
- **Scientific Reproducibility**: Widely used in ML papers, ensures comparability

---

## 6. BindingDB (Protein-Ligand Complexes)

### Description
Database of measured binding affinities for protein-ligand complexes.

### Academic Usage
- **Primary Reference**: Gilson et al. (2016) "BindingDB in 2015" *Nucleic Acids Research*
- **Standard Use Cases**:
  - Drug-target interaction modeling
  - SMILES-based structure-activity relationships

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~2.8 million |
| **SMILES Complexity** | High (bioactive molecules) |
| **Availability** | Public (CC BY 4.0) |
| **Download** | https://www.bindingdb.org/rwd/bind/chemsearch/marvin/Download.jsp |

---

## 7. GDB-13/GDB-17 (Generated Databases)

### Description
Exhaustive enumeration of small organic molecules up to 13/17 atoms.

### Academic Usage
- **Primary Reference**: Reymond et al. (2012) "Chemical Space Enumeration"
- **Standard Use Cases**:
  - Chemical space coverage analysis
  - Canonicalization stress testing (isomers)

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~1 billion (GDB-13), ~166 billion (GDB-17) |
| **SMILES Complexity** | Low (organic subset, no metals) |
| **Availability** | Academic license |
| **Download** | http://gdb.unibe.ch/ |

### Relevance to libsml
- **Scalability Limits**: Tests parser on unprecedented molecule counts
- **Isomer Testing**: Same molecular formula, different SMILES

---

## 8. Tox21 (Toxicity Prediction Challenge)

### Description
Compounds screened by the Tox21 collaboration (U.S. EPA, NIH and FDA) in toxicity assays.

### Academic Usage
- **Primary Reference**: Huang et al. (2016) "Tox21Challenge"
- **Standard Use Cases**:
  - Binary classification (toxic vs. non-toxic)
  - Small benchmark for CI/CD unit tests

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~12,000 (challenge); libsml uses the 7,831-molecule MoleculeNet release (`tox21.csv`) |
| **Availability** | Public |
| **Download** | https://tripod.nih.gov/tox21/challenge/ |

---

## Recommended Testing Strategy for libsml

### Phase 1: Correctness Validation
1. **DrugBank (15k)**: Parse all FDA-approved drugs, verify zero failures
2. **QM9 (134k)**: Validate ring perception on small molecules
3. **ChEMBL Organic (1M subset)**: Check stereochemistry handling

Done so far: ring perception validated against RingDecomposerLib on all 2,854,815 ChEMBL 36 molecules (0 divergences).

### Phase 2: Performance Benchmarking
1. **ZINC In-Stock (10M)**: Measure throughput at larger scale (not yet done)
2. **ChEMBL Full (2.85M)**: Throughput measured: 0.83M mol/s single-thread, 5.04M mol/s on 12 threads (syntactic level)
3. **ChEMBL (first 100k)**: Memory footprint measured (~1,870 bytes/molecule) and cache locality profiled with `perf stat` (4.32% cache-miss rate vs 20.41% for RDKit)

### Phase 3: Robustness Testing
1. **PubChem Full**: Detect invalid SMILES, test error reporting
2. **Fuzz Testing**: AFL++ on random strings (not in this table)
3. **GDB-13 Subset**: Canonicalization correctness (Morgan algorithm)

### Phase 4: Comparison vs. RDKit
Measured results ([`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):
- Parsing speed (Tox21, 1 thread): ~19× faster than RDKit `sanitize=False` (syntactic parse) and ~59× faster than RDKit `sanitize=True` (full pipeline, provisional †)
- Memory usage (100k ChEMBL): ~1,870 vs ~23,298 bytes/molecule (~12.5× smaller)
- Structural agreement (107,819 molecules from Tox21 and ChEMBL parsed by both): 100.0000% on heavy-atom and bond counts. Canonical SMILES strings are not compared, because each toolkit uses its own canonicalization.

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

---

## Dataset Download Automation

```bash
#!/bin/bash
# datasets_download.sh - Fetch standard benchmark datasets

DATASET_DIR="data/benchmarks"
mkdir -p "$DATASET_DIR"

# 1. ChEMBL (requires manual download from EBI)
echo "Download ChEMBL manually: https://ftp.ebi.ac.uk/pub/databases/chembl/ChEMBLdb/latest/"

# 2. ZINC In-Stock (10M subset)
wget -P "$DATASET_DIR" http://files.docking.org/2D/EA/EAED.smi

# 3. QM9
wget -P "$DATASET_DIR" https://springernature.figshare.com/ndownloader/files/3195389
unzip -d "$DATASET_DIR/qm9" "$DATASET_DIR/3195389"

# 4. Tox21
wget -P "$DATASET_DIR" https://tripod.nih.gov/tox21/challenge/download?id=tox21_10k_data_all.sdf

echo "Datasets ready in $DATASET_DIR"
```

---

## References

1. Gaulton, A., et al. (2017). "The ChEMBL database in 2017". *Nucleic Acids Research*, 45(D1), D945-D954.
2. Irwin, J.J., et al. (2020). "ZINC20 - A Free Ultralarge-Scale Chemical Database". *J. Chem. Inf. Model.*, 60(12), 6065-6073.
3. Kim, S., et al. (2023). "PubChem 2023 update". *Nucleic Acids Research*, 51(D1), D1373-D1380.
4. Wishart, D.S., et al. (2018). "DrugBank 5.0". *Nucleic Acids Research*, 46(D1), D1074-D1082.
5. Ramakrishnan, R., et al. (2014). "Quantum chemistry structures and properties of 134 kilo molecules". *Scientific Data*, 1, 140022.
6. Gilson, M.K., et al. (2016). "BindingDB in 2015". *Nucleic Acids Research*, 44(D1), D1045-D1053.
7. Reymond, J.L., et al. (2012). "Exploring chemical space for drug discovery using the chemical universe database". *ACS Chemical Neuroscience*, 3(9), 649-657.
8. Huang, R., et al. (2016). "Tox21Challenge". *Clin. Pharmacol. Ther.*, 99(2), 206-213.

---

## Version History

- **v1.1** (2026-10-13): libsml's datasets (ChEMBL 36, Tox21) and measured results from `CANONICAL_RESULTS.md`; unsourced expectations and citation counts removed
- **v1.0** (2025-12-08): Initial dataset catalog
- Academic justification for 8 standard benchmarks
- Download automation scripts
- Testing phase recommendations
