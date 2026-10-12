"""Compare libsml ring data (dump_rings output) with RingDecomposerLib via
RDKit FindRingFamilies (test oracle only; never GetSSSR/GetSymmSSSR).

usage: python3 compare_rdl.py SMILES_FILE DUMP_FILE OUT_DIR [--jobs N]
"""
import sys, os, multiprocessing as mp
from rdkit import Chem, RDLogger
from rdkit.Chem import rdmolops

RDLogger.DisableLog("rdApp.*")


def rdl_data(smi):
    m = Chem.MolFromSmiles(smi, sanitize=False)
    if m is None:
        return None
    m.UpdatePropertyCache(False)
    rdmolops.FindRingFamilies(m)
    ri = m.GetRingInfo()
    nu = m.GetNumBonds() - m.GetNumAtoms() + len(Chem.GetMolFrags(m))
    atoms = sorted(tuple(sorted(f)) for f in ri.AtomRingFamilies())
    bonds = []
    for f in ri.BondRingFamilies():
        pairs = []
        for b in f:
            bd = m.GetBondWithIdx(b)
            u, v = bd.GetBeginAtomIdx(), bd.GetEndAtomIdx()
            pairs.append((min(u, v), max(u, v)))
        bonds.append(tuple(sorted(pairs)))
    symbols = [a.GetSymbol() for a in m.GetAtoms()]
    return nu, ri.NumRingFamilies(), ri.NumRelevantCycles(), atoms, sorted(bonds), symbols


def compare(args):
    smi, dump = args
    f = dump.rstrip("\n").split("\t")
    if f[1] != "ok":
        return ("libsml_parse_error", smi, "", False)
    r = rdl_data(smi)
    if r is None:
        return ("rdkit_unreadable", smi, "", False)
    nu, nurf, nrc, atoms, bonds, symbols = r
    # Atom correspondence by index, per element (spec 8.4). libsml dumps "?" only
    # for bracket hydrogen ([H], [2H]), so "?" must face RDKit's "H".
    lib_symbols = f[10].split(",") if f[10] else []
    if int(f[9]) != len(lib_symbols) or len(lib_symbols) != len(symbols) or any(
            a != b and not (a == "?" and b == "H") for a, b in zip(lib_symbols, symbols)):
        return ("atom_mapping_mismatch", smi, f"elements {f[10]} != {','.join(symbols)}", False)
    lib_nu, lib_nurf, lib_nrc = int(f[2]), int(f[3]), int(float(f[4]))
    sssr = f[5]
    lib_atoms = sorted(tuple(int(x) for x in s.split(",")) for s in f[6].split(";")) if f[6] else []
    lib_bonds = sorted(tuple(tuple(int(y) for y in p.split("-")) for p in s.split(",")) for s in f[7].split(";")) if f[7] else []
    problems = []
    if lib_nu != nu: problems.append(f"nu {lib_nu}!={nu}")
    if lib_nurf != nurf: problems.append(f"urf {lib_nurf}!={nurf}")
    if lib_nrc != nrc: problems.append(f"rc {lib_nrc}!={nrc}")
    if lib_atoms != atoms: problems.append("urf atom sets differ")
    if lib_bonds != bonds: problems.append("urf bond sets differ")
    if f[8] != "skip" and sssr != f[8]: problems.append(f"sssr {sssr} != mcb {f[8]}")
    return ("diverge" if problems else "agree", smi, "; ".join(problems), f[8] == "skip")


def main():
    smi_path, dump_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
    jobs = int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else os.cpu_count()
    os.makedirs(out, exist_ok=True)
    smiles = [l.strip() for l in open(smi_path) if l.strip()]
    dumps = [l for l in open(dump_path)]
    assert len(smiles) == len(dumps), (len(smiles), len(dumps))
    counts = {}
    with mp.Pool(jobs) as pool, open(os.path.join(out, "divergences.txt"), "w") as dv:
        for status, smi, why, unchecked in pool.imap(compare, zip(smiles, dumps), chunksize=2000):
            counts[status] = counts.get(status, 0) + 1
            # V > 400: the Horton oracle needs O(V*E) candidates, so the SSSR-size
            # check was skipped; nu/URF/RC were still compared. Not exclusive of agree.
            if unchecked:
                counts["sssr_unchecked_vlarge"] = counts.get("sssr_unchecked_vlarge", 0) + 1
            if status != "agree":
                dv.write(f"{status}\t{smi}\t{why}\n")
    with open(os.path.join(out, "summary.txt"), "w") as s:
        for k in sorted(counts):
            s.write(f"{k}={counts[k]}\n")
    print(open(os.path.join(out, "summary.txt")).read())


if __name__ == "__main__":
    main()
