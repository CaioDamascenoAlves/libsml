"""Before/after chemical regression for the ring-perception change.
usage: python3 chem_regression.py BASE_COMMIT SMILES_FILE OUT_DIR"""
import os, subprocess, sys, tempfile
from rdkit import Chem, RDLogger
RDLogger.DisableLog("rdApp.*")

PROG = r'''
#include <stdio.h>
#include <string.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
int main(void) {
    static char line[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n\t ")] = 0;
        if (!line[0]) { printf("-\t-\n"); continue; }
        SmilesGraph* g = smiles_parse_ex(line, SMILES_PARSE_FULL_VALIDATION);
        if (!g) { printf("-\t-\n"); continue; }
        int ar = 0;
        for (int i = 0; i < g->num_atoms; i++) ar += g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE;
        printf("%d\t%.3f\n", ar, smiles_calculate_tpsa(g));
        smiles_graph_free(g);
    }
    return 0;
}
'''

def build(include_dir, out):
    src = os.path.join(tempfile.gettempdir(), "chem_prog.c")
    open(src, "w").write(PROG)
    subprocess.check_call(["gcc", "-std=c99", "-O2", "-I", include_dir, "-o", out, src, "-lm"])

def run(binary, smi_path):
    with open(smi_path) as f:
        return subprocess.run([binary], stdin=f, capture_output=True, text=True, check=True).stdout.splitlines()

def main():
    base, smi_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
    old_inc = os.path.join(tempfile.gettempdir(), "old_include")
    os.makedirs(old_inc, exist_ok=True)
    for h in ("smiles.h", "smiles_properties.h"):
        data = subprocess.check_output(["git", "show", f"{base}:include/{h}"])
        open(os.path.join(old_inc, h), "wb").write(data)
    build(old_inc, "/tmp/chem_old")
    build("include", "/tmp/chem_new")
    old, new = run("/tmp/chem_old", smi_path), run("/tmp/chem_new", smi_path)
    smiles = [l.strip() for l in open(smi_path)]
    d_ar, d_tp, rd_old, rd_new, rd_n = [], [], 0, 0, 0
    for s, o, n in zip(smiles, old, new):
        if o.startswith("-") or n.startswith("-"):
            continue
        oa, ot = o.split("\t"); na, nt = n.split("\t")
        if oa != na: d_ar.append((s, oa, na))
        if abs(float(ot) - float(nt)) > 0.01: d_tp.append((s, ot, nt))
        m = Chem.MolFromSmiles(s)
        if m is not None:
            ra = sum(a.GetIsAromatic() for a in m.GetAtoms())
            rd_n += 1; rd_old += (ra == int(oa)); rd_new += (ra == int(na))
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "chem_regression.txt"), "w") as f:
        f.write(f"base={base}\nmolecules={len(smiles)}\n")
        f.write(f"aromatic_count_changed={len(d_ar)}\ntpsa_changed={len(d_tp)}\n")
        f.write(f"rdkit_aromatic_agreement_old={rd_old}/{rd_n}\nrdkit_aromatic_agreement_new={rd_new}/{rd_n}\n\n")
        f.write("# first 50 aromatic changes: smiles old new\n")
        for r in d_ar[:50]: f.write("\t".join(r) + "\n")
        f.write("\n# first 50 TPSA changes: smiles old new\n")
        for r in d_tp[:50]: f.write("\t".join(r) + "\n")
    print(open(os.path.join(out, "chem_regression.txt")).read().split("\n\n")[0])

if __name__ == "__main__":
    main()
