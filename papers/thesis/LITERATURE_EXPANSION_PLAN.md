# Literature Expansion Plan
## State-of-the-Art Research Strategy

**Created**: 2025-12-09
**Goal**: Expand literature review to include 2020-2025 state-of-the-art
**Target**: 50-80 additional academic references

---

## PHASE 1: IMMEDIATE RESEARCH (Priority: CRITICAL)

### 1.1 Modern SMILES Parsers and Toolkits

**Objective**: Find recent papers on SMILES parsing performance and implementations.

**Search Strategy**:
```
Google Scholar:
- "SMILES parser" performance 2020..2025
- "molecular structure" parsing optimization 2020..2025
- Indigo toolkit performance 2020..2025
- RDKit benchmark 2020..2025

ACM Digital Library:
- SMILES AND (parsing OR performance) AND year:[2020 TO 2025]
- cheminformatics AND toolkit AND benchmark

PubMed:
- SMILES[Title] AND (performance OR benchmark)
- cheminformatics AND software AND evaluation
```

**Target Papers** (to find):
- [ ] Indigo toolkit papers (EPAM Systems)
- [ ] RDKit performance analysis (2020+)
- [ ] OpenBabel optimization papers
- [ ] CDK (Chemistry Development Kit) benchmarks
- [ ] Rust/modern language cheminformatics libraries
- [ ] WebAssembly SMILES parsers
- [ ] GPU-accelerated chemical informatics

**Expected Output**: 10-15 papers on modern toolkits

---

### 1.2 Benchmarking Methodology in Cheminformatics

**Objective**: Learn how to properly benchmark chemical informatics tools.

**Search Strategy**:
```
Google Scholar:
- cheminformatics benchmark methodology
- molecular database performance evaluation
- "virtual screening" throughput measurement

Journal of Chemical Information and Modeling:
- Browse 2020-2025 issues for benchmark papers
- Look for "performance evaluation" sections
```

**Key Papers to Find**:
- [ ] MoleculeNet and successor benchmarks (2020+)
- [ ] Virtual screening performance studies
- [ ] Molecular fingerprint comparison benchmarks
- [ ] QSAR/QSPR computational efficiency studies

**Expected Output**: 8-12 papers on benchmarking methodology

---

### 1.3 Fair Comparison: What Does RDKit Actually Do?

**Objective**: Understand RDKit's sanitization pipeline to make fair comparison.

**Search Strategy**:
```
Google Scholar:
- RDKit sanitization algorithm
- RDKit molecule validation
- "chemical validity" checking performance

RDKit Documentation + Papers:
- Search RDKit GitHub for technical papers
- Look for RDKit UGM (User Group Meeting) presentations
- Check RDKit-devel mailing list archives
```

**Target Information**:
- [ ] Detailed breakdown of RDKit sanitization steps
- [ ] Performance analysis of each validation stage
- [ ] Papers comparing RDKit with/without sanitization
- [ ] RDKit benchmarking best practices

**Expected Output**: 5-8 references on RDKit internals

---

## PHASE 2: HIGH-PERFORMANCE PARSING LITERATURE

### 2.1 Modern Parsing Techniques

**Objective**: Understand state-of-the-art in high-performance parsing.

**Search Strategy**:
```
ACM Digital Library:
- "parallel parsing" high performance
- SIMD parsing techniques
- "zero-copy" parsing optimization
- "incremental parsing" performance

Google Scholar:
- simdjson (Langdale & Lemire) - cite their methodology
- "parser combinator" performance
- PEG parser optimization
- packrat parsing efficiency
```

**Key Topics**:
- [ ] SIMD-accelerated parsing (simdjson approach)
- [ ] Parallel parsing strategies
- [ ] Zero-copy parsing techniques
- [ ] Parser generator performance
- [ ] Incremental/streaming parsing

**Expected Output**: 10-15 papers on parsing optimization

---

### 2.2 Data-Oriented Design Literature

**Objective**: Properly cite data-oriented design principles.

**Search Strategy**:
```
Google Scholar:
- "data-oriented design" performance
- "cache-friendly" data structures
- "structure of arrays" performance
- CPU cache optimization programming

IEEE Xplore:
- data locality AND performance
- memory access patterns AND optimization
```

**Key Papers/Books**:
- [ ] Mike Acton's CppCon talks (find papers)
- [ ] Richard Fabian's DOD book (academic citations?)
- [ ] Cache-oblivious algorithms papers
- [ ] SIMD and vectorization techniques
- [ ] Memory bandwidth optimization

**Expected Output**: 8-10 papers on DOD and cache optimization

---

### 2.3 Graph Data Structures

**Objective**: Properly contextualize CSR in chemistry, not just sparse matrices.

**Search Strategy**:
```
Google Scholar:
- "compressed sparse row" molecular graph
- graph data structures cheminformatics
- "adjacency list" vs "adjacency matrix" chemistry
- molecular graph database optimization

Journal of Chemical Information and Modeling:
- Search for "graph representation" papers
- Look for molecular database indexing papers
```

**Key Topics**:
- [ ] CSR specifically for molecular graphs
- [ ] Graph database optimizations for chemistry
- [ ] Substructure search data structures
- [ ] Trie/suffix structures for SMILES
- [ ] Canonical graph labeling algorithms

**Expected Output**: 6-10 papers on graph structures in chemistry

---

## PHASE 3: VALIDATION AND CORRECTNESS

### 3.1 Chemical Validity and Sanitization

**Objective**: Understand what "correct" parsing means in chemistry.

**Search Strategy**:
```
PubMed:
- chemical structure validation
- SMILES canonicalization algorithms
- molecular sanitization procedures
- valence checking algorithms

Google Scholar:
- Weininger canonical SMILES algorithm
- InChI vs SMILES comparison
- chemical structure standardization
```

**Key Papers**:
- [ ] Canonical SMILES algorithms (Morgan, CANGEN)
- [ ] Chemical validity rules (VSEPR, valence)
- [ ] Aromaticity detection algorithms (Huckel rule)
- [ ] Ring perception (SSSR, MCB algorithms)
- [ ] Stereochemistry validation (CIP rules)

**Expected Output**: 10-12 papers on chemical validation

---

### 3.2 Correctness Testing in Cheminformatics

**Objective**: Learn how others validate parser correctness.

**Search Strategy**:
```
Journal of Cheminformatics:
- software validation papers
- toolkit comparison studies
- "gold standard" dataset papers

GitHub/Software Papers:
- Look for "test suites" in cheminformatics
- Find papers describing validation datasets
```

**Key Topics**:
- [ ] ChEMBL as validation dataset
- [ ] PubChem quality control papers
- [ ] Toolkit comparison methodologies
- [ ] Chemical structure error rates
- [ ] False positive/negative rates in parsing

**Expected Output**: 6-8 papers on validation

---

## PHASE 4: ADVANCED TOPICS (State-of-the-Art)

### 4.1 Machine Learning for Molecular Parsing

**Objective**: Understand cutting-edge approaches to molecular representation.

**Search Strategy**:
```
arXiv (cs.LG + q-bio.QM):
- molecular representation learning
- SMILES generation neural networks
- graph neural networks chemistry

NeurIPS/ICML/ICLR (2020-2025):
- molecular machine learning workshops
- chemical informatics papers
```

**Key Topics**:
- [ ] Transformer models for SMILES
- [ ] Graph neural networks for molecules
- [ ] SELFIES and alternatives to SMILES
- [ ] Variational autoencoders for chemistry
- [ ] Learned representations vs traditional parsing

**Expected Output**: 8-10 papers on ML approaches

---

### 4.2 Specialized Hardware for Chemistry

**Objective**: Understand hardware acceleration in cheminformatics.

**Search Strategy**:
```
IEEE Xplore:
- GPU cheminformatics
- FPGA molecular simulation
- quantum computing chemistry

Google Scholar:
- CUDA molecular docking
- GPU virtual screening
- hardware acceleration drug discovery
```

**Key Topics**:
- [ ] GPU-accelerated similarity search
- [ ] FPGA for molecular dynamics
- [ ] Quantum computing for chemistry
- [ ] ASIC/custom silicon for drug discovery

**Expected Output**: 5-8 papers on hardware acceleration

---

## PHASE 5: COMPARATIVE BENCHMARKING STUDIES

### 5.1 Toolkit Comparison Papers

**Objective**: Find papers that compare multiple cheminformatics toolkits.

**Search Strategy**:
```
Journal of Cheminformatics:
- "comparison" OR "benchmark" (last 5 years)
- software AND evaluation AND toolkit

Google Scholar:
- RDKit vs OpenBabel comparison
- cheminformatics toolkit benchmark
- molecular software performance evaluation
```

**Target Papers**:
- [ ] Multi-toolkit performance studies
- [ ] Feature comparison papers
- [ ] Accuracy comparison studies
- [ ] Use case evaluations (docking, screening, etc.)

**Expected Output**: 8-12 comparative studies

---

### 5.2 Performance Evaluation Methodology

**Objective**: Learn rigorous performance evaluation practices.

**Search Strategy**:
```
ACM SIGPLAN/SIGSOFT:
- performance evaluation methodology
- benchmark design and analysis
- statistical methods for systems research

Google Scholar:
- Mytkowicz "producing wrong data"
- Blackburn "truth whole truth"
- performance measurement pitfalls
```

**Critical Papers**:
- [ ] Mytkowicz et al. 2009 (measurement bias)
- [ ] Blackburn et al. 2016 (empirical evaluation guide)
- [ ] Georges et al. 2007 (rigorous Java benchmarking)
- [ ] Hoefler & Belli 2015 (scientific benchmarking)

**Expected Output**: 6-8 papers on methodology

---

## EXECUTION STRATEGY

### Tools to Use:

1. **Connected Papers** (https://www.connectedpapers.com/)
   - Start with Weininger 1988, OpenSMILES 2016
   - Explore citation graph forward in time

2. **Semantic Scholar** (https://www.semanticscholar.org/)
   - AI recommendations based on current refs
   - Citation context analysis

3. **Litmaps** (https://www.litmaps.com/)
   - Visual citation network
   - Identify clusters and gaps

4. **Google Scholar Alerts**
   - Set alerts for key terms
   - Weekly digests

5. **Scite.ai** (https://scite.ai/)
   - Smart citation analysis
   - See how papers cite each other (supporting/contrasting)

6. **Research Rabbit** (https://www.researchrabbit.ai/)
   - Paper recommendations
   - Collection management

---

## ORGANIZATION STRATEGY

### 1. Create Bibliography Database

Use Zotero or JabRef to organize:
- Tag by category (parsing, benchmarking, validation, etc.)
- Track read/unread status
- Extract key findings
- Link related papers

### 2. Literature Matrix

Create spreadsheet with:
- Paper citation
- Year
- Key contribution
- Methodology
- Results relevant to our work
- Where to cite in thesis

### 3. Synthesis Notes

For each category, write:
- What is state-of-the-art?
- What are open problems?
- How does our work fit?
- What claims can we make?
- What claims should we avoid?

---

## TIMELINE

**Week 1 (Now - Dec 16)**:
- Phase 1: Modern parsers and toolkits (Critical)
- Phase 1: Benchmarking methodology (Critical)
- Phase 1: RDKit internals (Critical)

**Week 2 (Dec 17-23)**:
- Phase 2: Parsing techniques
- Phase 2: Data-oriented design
- Phase 3: Validation and correctness

**Week 3 (Dec 24-30)**:
- Phase 3: Correctness testing
- Phase 4: Advanced topics (selective)
- Phase 5: Comparative studies

**Week 4 (Dec 31 - Jan 6)**:
- Phase 5: Methodology papers
- Synthesis and integration
- Update references.bib
- Revise literature chapter

---

## SUCCESS METRICS

**Quantitative**:
- [ ] Add 50-80 new academic references
- [ ] 80%+ from peer-reviewed journals/conferences
- [ ] 50%+ from 2020-2025
- [ ] Cover all major toolkits (Indigo, RDKit, OpenBabel, CDK)
- [ ] Include 10+ benchmarking methodology papers

**Qualitative**:
- [ ] Can defend every performance claim with citations
- [ ] Can explain why our approach is valid despite limitations
- [ ] Can position work relative to clear state-of-the-art
- [ ] Can identify 3-5 papers for "fair comparison" benchmark

---

## RED FLAGS TO AVOID

**Do NOT cite**:
- Blog posts (unless by recognized experts AND no paper alternative)
- Stack Overflow answers
- GitHub README files
- Software documentation (cite papers about the software)
- Tutorials or "how-to" guides
- Preprints without peer review (unless very recent and relevant)

**DO cite**:
- Peer-reviewed journal articles
- Conference papers (ACM, IEEE, RSC, ACS)
- Books from academic publishers
- Technical reports from research institutions
- Theses/dissertations (sparingly, prefer published versions)

---

## RESEARCH QUESTIONS TO ANSWER

By end of literature expansion, we should know:

1. **What is fastest known SMILES parser?**
   - Is it Indigo? RDKit without sanitization? Something else?
   - What techniques do they use?

2. **What is fair comparison baseline?**
   - What functionality must be equivalent?
   - What can we reasonably exclude?

3. **How do experts benchmark cheminformatics?**
   - What datasets do they use?
   - What metrics do they report?
   - What statistical methods do they use?

4. **What is state-of-the-art in parsing generally?**
   - Can we apply SIMD techniques from simdjson?
   - Can we parallelize? How?

5. **What validation is necessary?**
   - What tests prove correctness?
   - What error rates are acceptable?

6. **Where does our work fit?**
   - What is genuinely novel?
   - What is incremental improvement?
   - What is reimplementation?

---

## DOCUMENTATION

For each paper read, create note with:

```markdown
# [Paper Title] (Year)

**Authors**: [Names]
**Venue**: [Journal/Conference]
**Citations**: [Count from Google Scholar]
**URL**: [DOI or link]

## Key Contributions:
- Point 1
- Point 2

## Methodology:
- Approach used
- Datasets
- Metrics

## Relevant Results:
- Finding relevant to our work

## How to Cite in Our Thesis:
- Section: [Literature/Methodology/Results]
- Context: [Why we cite this]
- Quote: [Specific claim to reference]

## Related Papers:
- [Papers that cite this]
- [Papers cited by this]
```

Save in: `papers/thesis/literature_notes/`

---

## FINAL OUTPUT

Update `papers/bib/references.bib` with:
- 50-80 new academic references
- Proper BibTeX formatting
- DOI when available
- Complete metadata

Revise `papers/thesis/chapters/literature.tex`:
- Expand to 15-20 pages
- Add subsections for each major topic
- Cite state-of-the-art from 2020-2025
- Position our work clearly
- Honest about limitations

---

## NEXT STEPS AFTER LITERATURE EXPANSION

1. **Redo Benchmarks**:
   - Fair comparison (RDKit without sanitization)
   - Multiple toolkits (Indigo, OpenBabel)
   - Proper statistics (mean ± std, n=100+)
   - Larger datasets (ChEMBL 2.4M)

2. **Validate Correctness**:
   - Compare graphs with RDKit
   - Report agreement rate
   - Investigate disagreements

3. **Rewrite Claims**:
   - Remove "123× faster" unless justified
   - Add caveats and limitations
   - Compare to appropriate baselines

4. **Revise Thesis**:
   - Update literature chapter
   - Revise methodology section
   - Add threats to validity
   - Rebalance content (more validation, less docs)

---

**Let's start researching! Phase 1 begins now.**
