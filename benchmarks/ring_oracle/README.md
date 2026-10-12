# Ring-perception oracle (ChEMBL-wide)

Acceptance harness for the ring-perception rewrite (design spec
`design/specs/2026-10-11-ring-perception-urf-design.md`, sections 8.4 and 8.5):

- **8.4 oracle** -- for every ChEMBL molecule, libsml's cyclomatic number,
  Unique Ring Families (atom and bond sets), relevant-cycle count and SSSR sizes
  are compared with RingDecomposerLib (via RDKit `FindRingFamilies`) and with an
  independent Horton + GF(2) minimum cycle basis. Acceptance: **0 divergences**.
- **8.5 chemical regression** -- aromatic atom count and TPSA before/after the
  change, plus agreement of the aromatic atom count with RDKit.

## Rule: RDKit is a test oracle only

RDKit is used here and nowhere else; the library never calls it. The oracle is
RingDecomposerLib (`rdmolops.FindRingFamilies`, `RingInfo.AtomRingFamilies`,
`BondRingFamilies`, `NumRelevantCycles`). **Never** use the legacy
`GetSSSR`/`GetSymmSSSR` as an oracle: they are known to be wrong on cages.
Use the system `python3` (RDKit 2025.09.3), not the project `venv/`.

## Commands

```bash
D=benchmarks/results/ring_oracle_$(date +%F); mkdir -p $D
gcc -std=c99 -O2 -Iinclude -o /tmp/dump_rings benchmarks/ring_oracle/dump_rings.c -lm
/tmp/dump_rings < benchmarks/datasets/chembl/chembl_smiles_only.txt > /tmp/rings_dump.tsv
python3 benchmarks/ring_oracle/compare_rdl.py benchmarks/datasets/chembl/chembl_smiles_only.txt /tmp/rings_dump.tsv $D --jobs 6

# chemical regression; BASE = master tip before the ring-perception branch
python3 benchmarks/ring_oracle/chem_regression.py e8564ee benchmarks/datasets/chembl/chembl_smiles_only.txt $D
```

The dump is a correctness run; its wall time is not a performance number.

## Dump format (`dump_rings`)

One line per non-empty input line, tab-separated:

```
idx  status  nu  nurf  nrc  sssr_sizes  urf_atom_sets  urf_bond_sets  mcb_sizes  natoms  elements
```

- `idx` -- 0-based input line number; `status` -- `ok` or `parse_error`
  (a `parse_error` line has only these two fields).
- `nu` -- `ring_count` (SSSR size = cyclomatic number); `nurf` -- number of
  URFs; `nrc` -- total number of relevant cycles (sum over URFs).
- `sssr_sizes` -- libsml SSSR ring sizes, sorted, comma-separated.
- `urf_atom_sets` -- per URF, sorted atom indices (`,`), URFs separated by `;`.
- `urf_bond_sets` -- per URF, bonds as `u-v` (u < v), URFs separated by `;`.
- `mcb_sizes` -- sorted sizes of a minimum cycle basis from an independent
  Horton candidate set + greedy GF(2) elimination; `skip` when V > 400.
- `natoms` -- libsml atom count.
- `elements` -- element symbol of every atom in index order (`,`-separated);
  `?` is `SMILES_ATOM_UNKNOWN`, which the parser assigns to bracket hydrogen
  (`[H]`, `[2H]`), and is accepted only against RDKit's `H`.

Both libsml and RDKit number atoms in SMILES order. Before comparing rings,
`compare_rdl.py` checks the per-index element sequence against RDKit's
`GetSymbol()` (unsanitized molecule); any difference is reported as
`atom_mapping_mismatch` and kept out of the ring comparison.
Molecules with V > 400 get `mcb_sizes = skip`: the Horton oracle holds
O(V*E) candidate cycles. Their nu, URFs and relevant-cycle count are still
compared, but the SSSR-size check is not; `summary.txt` counts them as
`sssr_unchecked_vlarge` (a subset of the other statuses, not exclusive).

`compare_rdl.py` writes `summary.txt` (counts per status) and
`divergences.txt` (every non-`agree` molecule with the reason).

## Result

Run of 2026-10-12 on ChEMBL (2,854,815 SMILES), RDKit 2025.09.3:

- Oracle (8.4): `agree=2854815`; 0 divergences, 0 unreadable, 0 atom-mapping
  mismatches. The atom correspondence was verified per element for every
  molecule; 38 distinct element symbols appear, and 1251 molecules have
  bracket hydrogens. Of the 2,854,815 agreeing molecules, **294**
  (`sssr_unchecked_vlarge`, V > 400) had the SSSR-size check against the
  independent Horton/GF(2) basis skipped, because that oracle holds O(V*E)
  candidate cycles. Their nu, URF atom/bond sets and relevant-cycle counts
  were still checked against RingDecomposerLib. Deliberately corrupted dump
  lines (ring fields, atom count, element symbols) were all flagged.
- Chemical regression (8.5, BASE `e8564ee`): RDKit aromatic-count agreement
  2,728,410 -> 2,850,304 of 2,854,798. Reaching this needed the sp2
  precondition in `is_ring_aromatic` (commits 250689d, cf17842).

See [`../results/ring_oracle_2026-10-12/summary.txt`](../results/ring_oracle_2026-10-12/summary.txt)
and [`../results/ring_oracle_2026-10-12/chem_regression.txt`](../results/ring_oracle_2026-10-12/chem_regression.txt).
