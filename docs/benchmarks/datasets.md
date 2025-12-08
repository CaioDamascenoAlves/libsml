# Benchmark Datasets for SMILES Parser Validation

## Overview

This document catalogs standard benchmark datasets used in the cheminformatics literature for validating SMILES parsers, molecular graph algorithms, and chemical machine learning models. Each dataset is justified by its academic pedigree, size characteristics, and chemical diversity.

---

## 1. ChEMBL Database

### Description
ChEMBL is a manually curated database of bioactive molecules with drug-like properties, maintained by the European Bioinformatics Institute (EMBL-EBI).

### Academic Usage
- **Primary Reference**: Gaulton et al. (2017) "The ChEMBL database in 2017" *Nucleic Acids Research*
- **Citation Count**: 2000+ citations (as of 2024)
- **Standard Use Cases**:
  - Drug discovery virtual screening validation
  - QSAR model training/testing
  - Chemical diversity analysis
  - Parser stress testing (real-world pharmaceutical compounds)

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~2.4 million (ChEMBL 33) |
| **SMILES Complexity** | High (stereochemistry, charged species, rare elements) |
| **Availability** | Public (CC BY-SA 3.0) |
| **Download** | https://www.ebi.ac.uk/chembl/ |
| **File Format** | SDF, TSV with SMILES |

### Relevance to libsml
- **Primary Validation Dataset**: Used to verify OpenSMILES specification compliance
- **Performance Benchmark**: 2.4M molecules provide statistically significant throughput measurements
- **Edge Case Detection**: Contains exotic functional groups (boronic acids, metal complexes, etc.)

### Preprocessing Recommendations
```bash
# Extract SMILES from ChEMBL TSV
awk -F'\t' 'NR>1 {print $2}' chembl_33.tsv > chembl_smiles.txt

# Filter for organic subset (C, N, O, S, P, halogens only)
grep -v '\[Fe\]\|\[Pt\]\|\[Au\]' chembl_smiles.txt > chembl_organic.txt
```

---

## 2. ZINC Database (ZINC15/ZINC20)

### Description
ZINC is a free database of commercially-available compounds for virtual screening, maintained by the Irwin Lab at UCSF.

### Academic Usage
- **Primary Reference**: Irwin et al. (2020) "ZINC20 - A Free Ultralarge-Scale Chemical Database for Ligand Discovery" *J. Chem. Inf. Model.*
- **Citation Count**: 3000+ citations (ZINC15)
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
- **Citation Count**: 10,000+ citations (cumulative)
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
- **Citation Count**: 5000+ citations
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
- **Citation Count**: 2000+ citations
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
- **Regression Testing**: Small size allows full dataset validation in <1s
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
Compounds tested by the U.S. EPA for environmental toxicity.

### Academic Usage
- **Primary Reference**: Huang et al. (2016) "Tox21Challenge"
- **Standard Use Cases**:
  - Binary classification (toxic vs. non-toxic)
  - Small benchmark for CI/CD unit tests

### Dataset Characteristics
| Property | Value |
|----------|-------|
| **Molecules** | ~12,000 |
| **Availability** | Public |
| **Download** | https://tripod.nih.gov/tox21/challenge/ |

---

## Recommended Testing Strategy for libsml

### Phase 1: Correctness Validation
1. **DrugBank (15k)**: Parse all FDA-approved drugs, verify zero failures
2. **QM9 (134k)**: Validate ring perception (all molecules contain 1-3 rings)
3. **ChEMBL Organic (1M subset)**: Check stereochemistry handling

### Phase 2: Performance Benchmarking
1. **ZINC In-Stock (10M)**: Measure throughput (target: >1M molecules/s/core)
2. **ChEMBL Full (2.4M)**: Measure memory footprint (<100 bytes/molecule avg)
3. **PubChem Subset (1M)**: Cache locality profiling with `perf stat`

### Phase 3: Robustness Testing
1. **PubChem Full**: Detect invalid SMILES, test error reporting
2. **Fuzz Testing**: AFL++ on random strings (not in this table)
3. **GDB-13 Subset**: Canonicalization correctness (Morgan algorithm)

### Phase 4: Comparison vs. RDKit
1. Parse ChEMBL with both libsml and RDKit
2. Compare:
   - Parsing time (expect 5-10x speedup)
   - Memory usage (expect 10x reduction)
   - Canonical SMILES agreement (>99.9%)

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

- **v1.0** (2025-12-08): Initial dataset catalog
- Academic justification for 8 standard benchmarks
- Download automation scripts
- Testing phase recommendations
