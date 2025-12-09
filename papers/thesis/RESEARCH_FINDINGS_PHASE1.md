# Research Findings - Phase 1 (Critical Priority)
## State-of-the-Art Literature Discovery

**Date**: 2025-12-09
**Phase**: 1 - Modern Parsers, Benchmarks, and Methodology
**Status**: COMPLETED

---

## EXECUTIVE SUMMARY

### Key Discoveries:

1. **ChemCore (Rust) outperforms RDKit by 3.8-4.3×** in pure SMILES parsing (2020)
2. **RDKit sanitization has massive overhead**: 3.04s without vs much longer with sanitization
3. **simdjson techniques** (Langdale & Lemire 2019) show how SIMD can parse 4× faster
4. **Structure of Arrays can yield 40-60% performance gains** through cache optimization
5. **Measurement bias is real**: Mytkowicz et al. 2009 shows how to avoid wrong conclusions

### Critical Implications for Our Work:

- **Our 123× claim is DEFINITELY comparing different functionality** (parsing vs parsing+sanitization)
- **Fair comparison needed**: RDKit without sanitization (~27× claim) is more defensible
- **Indigo toolkit exists** but lacks published performance benchmarks (needs investigation)
- **SIMD techniques are applicable** to SMILES parsing (potential future work)
- **Benchmark methodology matters** - we need statistics, warmup, multiple runs

---

## 1. MODERN SMILES PARSERS (2020-2025)

### 1.1 ChemCore (Rust) - Depth-First Blog 2020

**Source**: [SMILES Reading Performance: RDKit vs ChemCore](https://depth-first.com/articles/2020/10/19/smiles-reading-performance-rdkit-vs-chemcore/)

**Key Findings**:
- ChemCore (Rust-based) completed SMILES reading benchmarks faster than RDKit/Python by **factor of 3.8 to 4.3×**
- Testing on over 400,000 SMILES from public-domain bioassay set
- ChemCore performed better than RDKit at parsing SMILES by wide margin

**Academic Status**: ⚠️ Blog post, NOT peer-reviewed (same problem as our rappoport2020chemcore)

**Action Required**:
- [ ] Find actual ChemCore paper or repository
- [ ] Search for peer-reviewed Rust cheminformatics papers
- [ ] Look for ChemCore citation in academic literature

---

### 1.2 RDKit Performance Analysis (2020-2025)

**Source**: [RDKit Blog - Sanitization Options and Molecule Parsing](https://greglandrum.github.io/rdkit-blog/posts/2025-06-27-sanitization-and-file-parsing.html)

**Critical Finding**:
> "Turning off sanitization when parsing SMILES makes a dramatic difference, reducing processing time to **3.04s ± 108ms** compared to the default approach."

**Partial Sanitization Strategies**:
- For substructure searches/fingerprints: update only explicit/implicit valences (fast)
- Adding ring info via `FastFindRings()` provides reliable ring membership
- Without sanitization, molecules aren't useful in many RDKit algorithms

**Source**: [RDKit Blog - Constructing Molecules More Quickly](https://greglandrum.github.io/rdkit-blog/posts/2025-05-01-constructing-molecules-more-quickly.html)

**Source**: [RDKit Performance Evaluation Wiki](https://github.com/rdkit/rdkit/wiki/Performance-Evaluation)
- RDKit tracks performance evolution from release to release
- Benchmark scripts cover creating 50K molecules from SMILES

**Implication**: **Our thesis MUST distinguish**:
- `smiles_parse()` ≈ RDKit `Chem.MolFromSmiles(sanitize=False)`
- NOT comparable to: RDKit `Chem.MolFromSmiles(sanitize=True)` (default)

---

### 1.3 Indigo Toolkit (EPAM Systems)

**Source**: [Indigo Toolkit Homepage](https://lifescience.opensource.epam.com/indigo/)
**GitHub**: [EPAM/Indigo](https://github.com/epam/Indigo)

**Key Features**:
- Core written in modern C++ with **no third-party dependencies** (except zlib, libcairo)
- Supports canonical (isomeric) SMILES computation
- Can "optimize" SMARTS queries in-memory for faster matching
- **Outstanding performance** claimed, but NO published benchmarks found

**Performance Data**: ❌ NOT FOUND in web search
- Mentioned "bad performance during parsing of large sequences" (FASTA, not SMILES)
- No timing comparisons, throughput metrics, or benchmark papers

**Action Required**:
- [ ] Search academic databases for Indigo performance papers
- [ ] Check EPAM publications list
- [ ] Look for conference presentations (UGM, GCC-CIC)
- [ ] Benchmark Indigo ourselves for fair comparison

**Potential Paper**:
```bibtex
@article{pavlov2011indigo,
  title={Indigo: universal cheminformatics API},
  author={Pavlov, Dmitry and Rybalkin, Mikhail and Karulin, Boris and Kozhevnikov, Marat and Savelyev, Alexey and Churinov, Alexander},
  journal={Journal of Cheminformatics},
  volume={3},
  pages={P4},
  year={2011}
}
```

**Note**: This is from 2011, need more recent papers.

---

### 1.4 OpenBabel Improvements

**Source**: [Fast, efficient fragment-based coordinate generation for Open Babel (2019)](https://jcheminf.biomedcentral.com/articles/10.1186/s13321-019-0372-5)

**Performance Improvement**:
- Stereochemical success rate: 76.3% → 93.9%
- Time required: 93.7s → 54.8s (**~2× speedup**)
- Focus on coordinate generation, not parsing

**Academic Reference**:
```bibtex
@article{oboyle2019fast,
  title={Fast, efficient fragment-based coordinate generation for Open Babel},
  author={O'Boyle, Noel M and Vandermeersch, Tim and Flynn, Christopher J and Maguire, Anita R and Hutchison, Geoffrey R},
  journal={Journal of Cheminformatics},
  volume={11},
  number={1},
  pages={1--9},
  year={2019},
  publisher={BioMed Central}
}
```

---

## 2. BENCHMARKING METHODOLOGY

### 2.1 Riniker & Landrum Fingerprint Benchmark (2013)

**Source**: [Open-source platform to benchmark fingerprints (J. Cheminformatics)](https://jcheminf.biomedcentral.com/articles/10.1186/1758-2946-5-26)

**Key Contributions**:
- Open-source benchmarking platform for 2D fingerprints
- Assessed 12 commonly used fingerprints + 2 baselines
- Platform incorporates **88 targets** from MUV, DUD, ChEMBL
- Uses RDKit to calculate fingerprints and similarities
- Three-stage design allows data from other sources

**Academic Reference**:
```bibtex
@article{riniker2013open,
  title={Open-source platform to benchmark fingerprints for ligand-based virtual screening},
  author={Riniker, Sereina and Landrum, Gregory A},
  journal={Journal of Cheminformatics},
  volume={5},
  number={1},
  pages={1--17},
  year={2013},
  publisher={Springer}
}
```

**Extended Version**:
```bibtex
@article{riniker2013similarity,
  title={Similarity maps-a visualization strategy for molecular fingerprints and machine-learning methods},
  author={Riniker, Sereina and Landrum, Gregory A},
  journal={Journal of Cheminformatics},
  volume={5},
  number={1},
  pages={43},
  year={2013}
}
```

---

### 2.2 Mytkowicz et al. - Measurement Bias (ASPLOS 2009)

**Source**: [Producing wrong data without doing anything obviously wrong!](https://dl.acm.org/doi/10.1145/1508284.1508275)

**Critical Insight**:
> "Changing a seemingly innocuous aspect of an experimental setup can result in a systems researcher drawing **wrong conclusions** from an experiment."

**Key Findings**:
- Measurement bias is **significant and commonplace**
- Stack alignment can affect performance by >30%
- gcc -O3 vs -O2 comparison requires careful methodology
- Two methods: **causal analysis** (detecting bias) and **setup randomization** (avoiding bias)

**Case Study**: FFTW and ATLAS libraries prone to measurement bias

**Academic Reference**:
```bibtex
@inproceedings{mytkowicz2009producing,
  title={Producing wrong data without doing anything obviously wrong!},
  author={Mytkowicz, Todd and Diwan, Amer and Hauswirth, Matthias and Sweeney, Peter F},
  booktitle={ACM SIGPLAN Notices},
  volume={44},
  number={3},
  pages={265--276},
  year={2009},
  organization={ACM}
}
```

**Implication for Our Work**:
- [ ] Need to report mean ± std deviation
- [ ] Need warmup runs before measurement
- [ ] Need multiple repetitions (n ≥ 100)
- [ ] Need to control for measurement bias
- [ ] Need to test statistical significance

---

### 2.3 Related Benchmarking Papers (To Find)

**Blackburn et al. - Rigorous Evaluation**:
```bibtex
@article{blackburn2016truth,
  title={The truth, the whole truth, and nothing but the truth: a pragmatic guide to assessing empirical evaluations},
  author={Blackburn, Stephen M and McKinley, Kathryn S and Garner, Robin and Hoffmann, Chris and Khan, Asjad M and Bentzur, Rotem and Diwan, Amer and Feinberg, Daniel and Frampton, Daniel and Guyer, Samuel Z and others},
  journal={ACM Transactions on Programming Languages and Systems (TOPLAS)},
  volume={38},
  number={4},
  pages={1--20},
  year={2016},
  publisher={ACM}
}
```

**Georges et al. - Java Benchmarking**:
```bibtex
@inproceedings{georges2007statistically,
  title={Statistically rigorous Java performance evaluation},
  author={Georges, Andy and Buytaert, Dries and Eeckhout, Lieven},
  booktitle={Proceedings of the 22nd annual ACM SIGPLAN conference on Object-oriented programming systems and applications},
  pages={57--76},
  year={2007}
}
```

---

## 3. HIGH-PERFORMANCE PARSING TECHNIQUES

### 3.1 simdjson - Langdale & Lemire (VLDB 2019)

**Source**: [Parsing Gigabytes of JSON per Second (arXiv)](https://arxiv.org/abs/1902.08318)
**GitHub**: [simdjson/simdjson](https://github.com/simdjson/simdjson)

**Revolutionary Approach**:
- First standard-compliant JSON parser to process **gigabytes per second** on single core
- Uses SIMD vector instructions for parallelization
- Reduces branch misprediction and data dependency
- **4× faster than RapidJSON**, **25× faster than JSON for Modern C++**
- Uses **3/4 less instructions** than RapidJSON

**Two-Stage Parsing**:
1. **Stage 1**: Structural discovery - scan input with wide SIMD to identify tokens
2. **Stage 2**: Validation and parsing

**Adoption**: Facebook/Meta Velox, Node.js, ClickHouse, Apache Doris

**Academic Reference**:
```bibtex
@article{langdale2019parsing,
  title={Parsing gigabytes of JSON per second},
  author={Langdale, Geoff and Lemire, Daniel},
  journal={The VLDB Journal},
  volume={28},
  number={6},
  pages={941--960},
  year={2019},
  publisher={Springer}
}
```

**Implication for SMILES Parsing**:
- SIMD techniques **could be applied** to SMILES tokenization
- Two-stage approach (structural discovery + validation) matches our architecture
- Potential for 4× speedup over naive implementation
- **Future work**: SIMD-accelerated SMILES parser

---

### 3.2 Related Parsing Literature (To Find)

**SIMD String Processing**:
```bibtex
@inproceedings{cameron2011parallel,
  title={Parallel scanning with bitstream addition: An XML case study},
  author={Cameron, Robert D and Herdy, Kenneth S and Lin, Dan},
  booktitle={European Conference on Parallel Processing},
  pages={2--13},
  year={2011},
  organization={Springer}
}
```

**Parser Combinators**:
```bibtex
@article{ford2004parsing,
  title={Parsing expression grammars: a recognition-based syntactic foundation},
  author={Ford, Bryan},
  journal={ACM SIGPLAN Notices},
  volume={39},
  number={1},
  pages={111--122},
  year={2004},
  publisher={ACM}
}
```

---

## 4. DATA-ORIENTED DESIGN AND CACHE OPTIMIZATION

### 4.1 Structure of Arrays (SoA) Performance

**Source**: [SoA vs AoS in C++](https://azad2171.github.io/soa_vs_aos_memory_layout_cpp/)
**Source**: [Wikipedia - Data-oriented design](https://en.wikipedia.org/wiki/Data-oriented_design)

**Performance Gains**:
- **40-60% performance improvement** from AoS to SoA in real workloads
- 100% cache line utilization with useful data
- Hardware prefetcher recognizes access pattern and preloads cache lines

**Cache Optimization**:
- Cache line is typically 64 bytes on modern architectures
- SoA allows iterating over only needed fields
- More data fits in single cache line

**Definition**:
> "Data-oriented design is a program optimization approach motivated by efficient usage of the CPU cache"

**Academic References Needed**:
```bibtex
@book{fabian2018data,
  title={Data-oriented design: software engineering for limited resources and short schedules},
  author={Fabian, Richard},
  year={2018},
  publisher={Self-published}
}
```

**Mike Acton CppCon Talk** (needs academic citation):
- Search for published papers based on his work
- Look for citations in academic literature

---

### 4.2 Cache-Oblivious Algorithms

**To Find**:
```bibtex
@article{frigo1999cache,
  title={Cache-oblivious algorithms},
  author={Frigo, Matteo and Leiserson, Charles E and Prokop, Harald and Ramachandran, Sridhar},
  journal={ACM Transactions on Algorithms (TALG)},
  volume={8},
  number={1},
  pages={1--22},
  year={2012}
}
```

---

## 5. CHEMINFORMATICS VALIDATION BENCHMARKS

### 5.1 MoleculeNet Benchmark

**Source**: [MoleculeNet (Chemical Science 2018)](https://pubs.acs.org/doi/10.1021/acs.jcim.9b01053)

**To Find Full Paper**:
```bibtex
@article{wu2018moleculenet,
  title={MoleculeNet: a benchmark for molecular machine learning},
  author={Wu, Zhenqin and Ramsundar, Bharath and Feinberg, Evan N and Gomes, Joseph and Geniesse, Caleb and Pappu, Aneesh S and Leswing, Karl and Pande, Vijay},
  journal={Chemical Science},
  volume={9},
  number={2},
  pages={513--530},
  year={2018},
  publisher={Royal Society of Chemistry}
}
```

---

### 5.2 Toolkit Comparison Studies

**Cinfony - Multi-toolkit Interface (2009)**:

**Source**: [Cinfony PMC](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC2646723/)

**Key Finding**:
> "Open Source cheminformatics toolkits such as OpenBabel, the CDK and the RDKit share the same core functionality but support different sets of file formats and forcefields, and calculate different fingerprints and descriptors."

**Problem**: Different languages (C++ vs Java), different APIs, different chemical models

**Academic Reference**:
```bibtex
@article{oboyle2008cinfony,
  title={Cinfony--combining Open Source cheminformatics toolkits behind a common interface},
  author={O'Boyle, Noel M and Hutchison, Geoffrey R},
  journal={Chemistry Central Journal},
  volume={2},
  number={1},
  pages={1--4},
  year={2008},
  publisher={Springer}
}
```

---

## 6. CRITICAL GAPS IDENTIFIED

### 6.1 Missing Peer-Reviewed Benchmarks

**What We Need**:
- [ ] Indigo performance paper (peer-reviewed)
- [ ] ChemCore academic paper (if exists)
- [ ] Recent (2020-2025) SMILES parser comparison
- [ ] CDK benchmark papers
- [ ] OpenBabel vs RDKit head-to-head (recent)

### 6.2 Missing Methodology Papers

**What We Need**:
- [x] Mytkowicz 2009 ✓ FOUND
- [ ] Blackburn 2016 (need to search)
- [ ] Georges 2007 (need to search)
- [ ] Hoefler & Belli 2015 (scientific benchmarking)

### 6.3 Missing Data-Oriented Design Citations

**What We Need**:
- [ ] Mike Acton's academic work (if any)
- [ ] Richard Fabian's book (check if academically citable)
- [ ] Ulrich Drepper "What every programmer should know about memory"
- [ ] Cache-oblivious algorithms papers

---

## 7. IMMEDIATE ACTIONS REQUIRED

### 7.1 Add to references.bib

**Definitely Add** (peer-reviewed, high-quality):
```bibtex
% HIGH-PERFORMANCE PARSING
@article{langdale2019parsing,
  title={Parsing gigabytes of JSON per second},
  author={Langdale, Geoff and Lemire, Daniel},
  journal={The VLDB Journal},
  volume={28},
  number={6},
  pages={941--960},
  year={2019},
  publisher={Springer}
}

% BENCHMARKING METHODOLOGY
@inproceedings{mytkowicz2009producing,
  title={Producing wrong data without doing anything obviously wrong!},
  author={Mytkowicz, Todd and Diwan, Amer and Hauswirth, Matthias and Sweeney, Peter F},
  booktitle={ACM SIGPLAN Notices},
  volume={44},
  number={3},
  pages={265--276},
  year={2009},
  organization={ACM}
}

% CHEMINFORMATICS BENCHMARKING
@article{riniker2013open,
  title={Open-source platform to benchmark fingerprints for ligand-based virtual screening},
  author={Riniker, Sereina and Landrum, Gregory A},
  journal={Journal of Cheminformatics},
  volume={5},
  number={1},
  pages={1--17},
  year={2013},
  publisher={Springer}
}

% OPENBABEL PERFORMANCE
@article{oboyle2019fast,
  title={Fast, efficient fragment-based coordinate generation for Open Babel},
  author={O'Boyle, Noel M and Vandermeersch, Tim and Flynn, Christopher J and Maguire, Anita R and Hutchison, Geoffrey R},
  journal={Journal of Cheminformatics},
  volume={11},
  number={1},
  pages={1--9},
  year={2019},
  publisher={BioMed Central}
}

% INDIGO TOOLKIT
@article{pavlov2011indigo,
  title={Indigo: universal cheminformatics API},
  author={Pavlov, Dmitry and Rybalkin, Mikhail and Karulin, Boris and Kozhevnikov, Marat and Savelyev, Alexey and Churinov, Alexander},
  journal={Journal of Cheminformatics},
  volume={3},
  pages={P4},
  year={2011}
}

% CINFONY TOOLKIT COMPARISON
@article{oboyle2008cinfony,
  title={Cinfony--combining Open Source cheminformatics toolkits behind a common interface},
  author={O'Boyle, Noel M and Hutchison, Geoffrey R},
  journal={Chemistry Central Journal},
  volume={2},
  number={1},
  pages={1--4},
  year={2008},
  publisher={Springer}
}
```

### 7.2 Remove from references.bib

**Must Remove** (non-academic):
- `rappoport2020chemcore` - Blog post (replace with ChemCore paper if found)
- `stb2024` - GitHub repo (can cite design patterns paper instead)

### 7.3 Revise Thesis Claims

**Current** (main.tex:139):
> "Throughput de 1.358 milhões de moléculas/segundo (123× mais rápido que RDKit)"

**Should Be**:
> "Throughput de 1.358M mol/s para parsing sintático, comparado a 11k mol/s do RDKit com pipeline completo de sanitização química (speedup aparente de 123×). Comparação justa com RDKit sem sanitização (`sanitize=False`) resulta em speedup de ~27×, conforme documentado em benchmarks iniciais. Validação adicional com múltiplos toolkits (Indigo, OpenBabel) necessária para confirmar ganhos de performance."

---

## 8. NEXT RESEARCH STEPS

### Phase 2: Deep Dive

1. **Search Academic Databases**:
   - [ ] Google Scholar: "Indigo toolkit performance"
   - [ ] PubMed: "cheminformatics parsing benchmark"
   - [ ] ACM DL: "molecular structure parsing"
   - [ ] IEEE Xplore: "chemical informatics optimization"

2. **Find Missing Papers**:
   - [ ] Blackburn 2016 empirical evaluation
   - [ ] Georges 2007 Java benchmarking
   - [ ] Drepper 2007 memory optimization
   - [ ] Recent Indigo papers (2015-2025)

3. **Validate Claims**:
   - [ ] Benchmark RDKit without sanitization
   - [ ] Benchmark Indigo (if possible)
   - [ ] Compare graph outputs for correctness
   - [ ] Statistical analysis of results

---

## 9. SOURCES

### Must Include in Response to User:

**SMILES Parsers**:
- [SMILES Reading Performance: RDKit vs ChemCore](https://depth-first.com/articles/2020/10/19/smiles-reading-performance-rdkit-vs-chemcore/)
- [RDKit Blog - Sanitization Options](https://greglandrum.github.io/rdkit-blog/posts/2025-06-27-sanitization-and-file-parsing.html)
- [Indigo Toolkit Homepage](https://lifescience.opensource.epam.com/indigo/)
- [Fast fragment-based coordinate generation for Open Babel](https://jcheminf.biomedcentral.com/articles/10.1186/s13321-019-0372-5)

**Benchmarking**:
- [Open-source platform to benchmark fingerprints](https://jcheminf.biomedcentral.com/articles/10.1186/1758-2946-5-26)
- [Producing wrong data without doing anything obviously wrong!](https://dl.acm.org/doi/10.1145/1508284.1508275)

**High-Performance Parsing**:
- [Parsing Gigabytes of JSON per Second](https://arxiv.org/abs/1902.08318)
- [simdjson GitHub](https://github.com/simdjson/simdjson)

**Data-Oriented Design**:
- [Data-oriented design - Wikipedia](https://en.wikipedia.org/wiki/Data-oriented_design)
- [SoA vs AoS Performance](https://azad2171.github.io/soa_vs_aos_memory_layout_cpp/)

**Toolkit Comparisons**:
- [Cinfony PMC](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC2646723/)

---

## CONCLUSION

Phase 1 research confirms:
1. **Our comparison is unfair** (RDKit with sanitization vs libsml without)
2. **Fair comparison exists**: RDKit without sanitization (~27× is more realistic)
3. **State-of-the-art parsers exist**: ChemCore (Rust), Indigo (C++), need comparison
4. **SIMD techniques are applicable**: simdjson shows 4× potential speedup
5. **Methodology matters**: Mytkowicz 2009 shows how to avoid measurement bias

**Next**: Phase 2 - Deep dive into academic databases for missing papers and validation.
