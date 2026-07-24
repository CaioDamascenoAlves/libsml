#!/usr/bin/env python3
"""Structural correctness of libsml vs RDKit.

Methodological rule: correctness is judged by STRUCTURAL agreement between
the two parsers' molecular graphs — number of HEAVY atoms and number of
bonds — never by comparing canonical SMILES strings. Each toolkit has its
own canonical-SMILES algorithm, so string-to-string comparison is invalid;
heavy-atom count and bond count are toolkit-independent invariants of the
same molecular graph.

Definitions aligned on both sides:
  - libsml CSR nodes are heavy atoms only (implicit H are not graph nodes).
  - RDKit: mol.GetNumAtoms() (heavy atoms, no explicit Hs added) and
    mol.GetNumBonds().

Datasets: Tox21 (benchmarks/datasets/tox21/tox21.csv, column `smiles`) and
the first 100,000 lines of ChEMBL
(benchmarks/datasets/chembl/chembl_smiles_only.txt).

Usage: python3 correctness_vs_rdkit.py
"""
import csv
import ctypes
import os

from rdkit import Chem, RDLogger

RDLogger.DisableLog("rdApp.*")

HERE = os.path.dirname(os.path.abspath(__file__))
TOX21_PATH = os.path.join(HERE, "datasets", "tox21", "tox21.csv")
CHEMBL_PATH = os.path.join(HERE, "datasets", "chembl", "chembl_smiles_only.txt")
CHEMBL_LIMIT = 100_000
LIBSML_SO = os.path.join(HERE, "..", "bindings", "python", "libsml.so")
N_EXAMPLES = 10


def load_tox21(path):
    smiles = []
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        col = "smiles" if "smiles" in reader.fieldnames else "SMILES"
        for row in reader:
            s = row.get(col)
            if s:
                smiles.append(s.strip())
    return smiles


def load_chembl(path, limit):
    smiles = []
    with open(path) as f:
        for i, line in enumerate(f):
            if i >= limit:
                break
            s = line.strip()
            if s:
                smiles.append(s)
    return smiles


def load_libsml(so_path):
    lib = ctypes.CDLL(so_path)
    lib.smiles_parse.restype = ctypes.c_void_p
    lib.smiles_parse.argtypes = [ctypes.c_char_p]
    lib.smiles_atom_count.restype = ctypes.c_int
    lib.smiles_atom_count.argtypes = [ctypes.c_void_p]
    lib.smiles_bond_count.restype = ctypes.c_int
    lib.smiles_bond_count.argtypes = [ctypes.c_void_p]
    lib.smiles_graph_free.restype = None
    lib.smiles_graph_free.argtypes = [ctypes.c_void_p]
    return lib


def libsml_counts(lib, smi):
    """Return (atom_count, bond_count) or None if libsml fails to parse."""
    g = lib.smiles_parse(smi.encode("utf-8"))
    if not g:
        return None
    try:
        n_atoms = lib.smiles_atom_count(g)
        n_bonds = lib.smiles_bond_count(g)
    finally:
        lib.smiles_graph_free(g)
    return n_atoms, n_bonds


def rdkit_counts(smi):
    """Return (atom_count, bond_count) or None if RDKit fails to parse."""
    m = Chem.MolFromSmiles(smi)
    if m is None:
        return None
    return m.GetNumAtoms(), m.GetNumBonds()


def evaluate(name, smiles_list, lib):
    total = len(smiles_list)
    both_ok = 0
    atom_match = 0
    bond_match = 0
    only_rdkit = 0
    only_libsml = 0
    neither = 0
    atom_mismatches = []
    bond_mismatches = []

    # Characterization counters for the two systematic patterns found in this
    # dataset (see CANONICAL_RESULTS.md "Correctness vs RDKit" for the full
    # explanation):
    #   (1) atom-count mismatches on multi-fragment SMILES (contains '.') —
    #       libsml's parse loop treats the DOT token like EOF and stops,
    #       silently returning only the first fragment's graph.
    #   (2) bond-count "mismatches" that are exactly libsml == 2 * rdkit —
    #       smiles_bond_count() returns graph->num_edges, which is a DIRECTED
    #       edge count (each chemical bond is stored twice in the CSR, once
    #       per direction, for O(1) bidirectional adjacency). This is by
    #       design, not a parsing error; the true bond count is num_edges/2.
    atom_mismatch_with_dot = 0
    bond_mismatch_exact_2x = 0
    corrected_bond_match = 0  # rd_bonds == sm_bonds/2 (accounts for (2))
    # Metric flagged by prior review as missing: bond-count agreement is only
    # meaningful when the graphs actually correspond to the same molecule, i.e.
    # CONDITIONED on atom-count already matching. Mixing in atom-mismatched
    # molecules (e.g. DOT-truncated fragments) into a bond-count denominator
    # muddies what the 2x-directed-edge convention is actually being checked
    # against. This isolates: among molecules where atom counts agree, what
    # fraction have smiles_bond_count() == 2 * rdkit_bonds.
    atom_match_and_bond_2x = 0

    for smi in smiles_list:
        rd = rdkit_counts(smi)
        sm = libsml_counts(lib, smi)

        if rd is None and sm is None:
            neither += 1
            continue
        if rd is None and sm is not None:
            only_libsml += 1
            continue
        if rd is not None and sm is None:
            only_rdkit += 1
            continue

        both_ok += 1
        rd_atoms, rd_bonds = rd
        sm_atoms, sm_bonds = sm

        if rd_atoms == sm_atoms:
            atom_match += 1
            if sm_bonds == 2 * rd_bonds:
                atom_match_and_bond_2x += 1
        else:
            if "." in smi:
                atom_mismatch_with_dot += 1
            if len(atom_mismatches) < N_EXAMPLES:
                atom_mismatches.append((smi, rd_atoms, sm_atoms, rd_bonds, sm_bonds))

        if rd_bonds == sm_bonds:
            bond_match += 1
        else:
            if sm_bonds == 2 * rd_bonds:
                bond_mismatch_exact_2x += 1
            if len(bond_mismatches) < N_EXAMPLES:
                bond_mismatches.append((smi, rd_atoms, sm_atoms, rd_bonds, sm_bonds))

        if sm_bonds == 2 * rd_bonds:
            corrected_bond_match += 1

    print(f"\n=== {name} ===")
    print(f"total={total}")
    print(f"both parsed={both_ok} ({100.0 * both_ok / total:.2f}% of total)")
    print(f"only RDKit parsed (libsml failed)={only_rdkit}")
    print(f"only libsml parsed (RDKit failed)={only_libsml}")
    print(f"neither parsed={neither}")
    if both_ok:
        print(
            f"atom-count agreement: {atom_match}/{both_ok} "
            f"({100.0 * atom_match / both_ok:.4f}%)"
        )
        print(
            f"bond-count agreement (raw smiles_bond_count): {bond_match}/{both_ok} "
            f"({100.0 * bond_match / both_ok:.4f}%)"
        )
    n_atom_mismatch = both_ok - atom_match
    if n_atom_mismatch:
        print(
            f"  of {n_atom_mismatch} atom-count mismatches, "
            f"{atom_mismatch_with_dot} ({100.0 * atom_mismatch_with_dot / n_atom_mismatch:.2f}%) "
            f"are multi-fragment SMILES (contain '.')"
        )
    n_bond_mismatch = both_ok - bond_match
    if n_bond_mismatch:
        print(
            f"  of {n_bond_mismatch} raw bond-count mismatches, "
            f"{bond_mismatch_exact_2x} ({100.0 * bond_mismatch_exact_2x / n_bond_mismatch:.2f}%) "
            f"are exactly libsml == 2 x rdkit (CSR stores each bond bidirectionally; "
            f"smiles_bond_count() returns the directed-edge count, num_edges/2 is the "
            f"chemical bond count)"
        )
    if both_ok:
        print(
            f"corrected bond-count agreement (rdkit_bonds == smiles_bond_count()/2): "
            f"{corrected_bond_match}/{both_ok} ({100.0 * corrected_bond_match / both_ok:.4f}%)"
        )
    if atom_match:
        print(
            f"bond-count agreement CONDITIONED on atom-count match "
            f"(smiles_bond_count() == 2 x rdkit_bonds, among the {atom_match} "
            f"molecules whose atom counts already agree): "
            f"{atom_match_and_bond_2x}/{atom_match} "
            f"({100.0 * atom_match_and_bond_2x / atom_match:.4f}%)"
        )

    if atom_mismatches:
        print(f"\n-- atom-count discrepancy examples ({name}) --")
        print(f"{'SMILES':<60} {'rdkit_atoms':>11} {'libsml_atoms':>12} {'rdkit_bonds':>11} {'libsml_bonds':>12}")
        for smi, ra, sa, rb, sb in atom_mismatches:
            disp = smi if len(smi) <= 58 else smi[:55] + "..."
            print(f"{disp:<60} {ra:>11} {sa:>12} {rb:>11} {sb:>12}")

    if bond_mismatches:
        print(f"\n-- bond-count discrepancy examples ({name}) --")
        print(f"{'SMILES':<60} {'rdkit_atoms':>11} {'libsml_atoms':>12} {'rdkit_bonds':>11} {'libsml_bonds':>12}")
        for smi, ra, sa, rb, sb in bond_mismatches:
            disp = smi if len(smi) <= 58 else smi[:55] + "..."
            print(f"{disp:<60} {ra:>11} {sa:>12} {rb:>11} {sb:>12}")

    return {
        "total": total,
        "both_ok": both_ok,
        "atom_match": atom_match,
        "bond_match": bond_match,
        "only_rdkit": only_rdkit,
        "only_libsml": only_libsml,
        "neither": neither,
        "atom_mismatch_with_dot": atom_mismatch_with_dot,
        "bond_mismatch_exact_2x": bond_mismatch_exact_2x,
        "corrected_bond_match": corrected_bond_match,
        "atom_match_and_bond_2x": atom_match_and_bond_2x,
    }


def main():
    import rdkit as rdkit_pkg

    print(f"RDKit {rdkit_pkg.__version__} | libsml {LIBSML_SO}")
    lib = load_libsml(LIBSML_SO)

    tox21 = load_tox21(TOX21_PATH)
    chembl = load_chembl(CHEMBL_PATH, CHEMBL_LIMIT)

    r_tox21 = evaluate(f"Tox21 (n={len(tox21)})", tox21, lib)
    r_chembl = evaluate(f"ChEMBL first {CHEMBL_LIMIT}", chembl, lib)

    combined_total = r_tox21["total"] + r_chembl["total"]
    combined_both = r_tox21["both_ok"] + r_chembl["both_ok"]
    combined_atom = r_tox21["atom_match"] + r_chembl["atom_match"]
    combined_bond = r_tox21["bond_match"] + r_chembl["bond_match"]
    combined_only_rdkit = r_tox21["only_rdkit"] + r_chembl["only_rdkit"]
    combined_only_libsml = r_tox21["only_libsml"] + r_chembl["only_libsml"]
    combined_neither = r_tox21["neither"] + r_chembl["neither"]
    combined_atom_mismatch_with_dot = (
        r_tox21["atom_mismatch_with_dot"] + r_chembl["atom_mismatch_with_dot"]
    )
    combined_bond_mismatch_exact_2x = (
        r_tox21["bond_mismatch_exact_2x"] + r_chembl["bond_mismatch_exact_2x"]
    )
    combined_corrected_bond_match = (
        r_tox21["corrected_bond_match"] + r_chembl["corrected_bond_match"]
    )
    combined_atom_match_and_bond_2x = (
        r_tox21["atom_match_and_bond_2x"] + r_chembl["atom_match_and_bond_2x"]
    )

    print("\n=== COMBINED (Tox21 + ChEMBL 100k) ===")
    print(f"total={combined_total}")
    print(f"both parsed={combined_both} ({100.0 * combined_both / combined_total:.2f}% of total)")
    print(f"only RDKit parsed (libsml failed)={combined_only_rdkit}")
    print(f"only libsml parsed (RDKit failed)={combined_only_libsml}")
    print(f"neither parsed={combined_neither}")
    if combined_both:
        print(
            f"atom-count agreement: {combined_atom}/{combined_both} "
            f"({100.0 * combined_atom / combined_both:.4f}%)"
        )
        print(
            f"bond-count agreement (raw smiles_bond_count): {combined_bond}/{combined_both} "
            f"({100.0 * combined_bond / combined_both:.4f}%)"
        )
    combined_atom_mismatch = combined_both - combined_atom
    if combined_atom_mismatch:
        print(
            f"  of {combined_atom_mismatch} atom-count mismatches, "
            f"{combined_atom_mismatch_with_dot} "
            f"({100.0 * combined_atom_mismatch_with_dot / combined_atom_mismatch:.2f}%) "
            f"are multi-fragment SMILES (contain '.') -- libsml's parse loop treats the "
            f"DOT token like EOF and silently returns only the first fragment's graph"
        )
        print(
            f"  => single-fragment-only atom-count agreement: "
            f"{combined_atom}/{combined_atom + (combined_atom_mismatch - combined_atom_mismatch_with_dot)} "
            "(excluding known multi-fragment truncation cases)"
        )
    combined_bond_mismatch = combined_both - combined_bond
    if combined_bond_mismatch:
        print(
            f"  of {combined_bond_mismatch} raw bond-count mismatches, "
            f"{combined_bond_mismatch_exact_2x} "
            f"({100.0 * combined_bond_mismatch_exact_2x / combined_bond_mismatch:.2f}%) "
            f"are exactly libsml == 2 x rdkit (CSR bidirectional edge storage; "
            f"smiles_bond_count() returns num_edges, the directed-edge count)"
        )
    if combined_both:
        print(
            f"corrected bond-count agreement (rdkit_bonds == smiles_bond_count()/2): "
            f"{combined_corrected_bond_match}/{combined_both} "
            f"({100.0 * combined_corrected_bond_match / combined_both:.4f}%)"
        )
    if combined_atom:
        print(
            f"bond-count agreement CONDITIONED on atom-count match "
            f"(smiles_bond_count() == 2 x rdkit_bonds, among the {combined_atom} "
            f"molecules whose atom counts already agree): "
            f"{combined_atom_match_and_bond_2x}/{combined_atom} "
            f"({100.0 * combined_atom_match_and_bond_2x / combined_atom:.4f}%)"
        )


if __name__ == "__main__":
    main()
