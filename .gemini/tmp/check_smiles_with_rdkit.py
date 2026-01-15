import sys
from rdkit import Chem
from rdkit.Chem import AllChem

smiles_list = [
    # Telúrio/Selênio
    "CC(C)(C)C1=CC(=C/C=C/c2cc(C(C)(C)C)[te+]c(C(C)(C)C)c2)C=C(C(C)(C)C)[Se]1.[Cl-]", # CHEMBL13434
    "Cc1ccc([Te]CC(O)COc2ccc(S(N)(=O)=O)cc2)cc1", # CHEMBL4435078
    "CC1=C([Te]c2ccccc2)C(=O)c2ccccc2C1=O", # CHEMBL1256130
    
    # Boro Complexo
    "COC(=O)C1=CCCCC1C1=C(C)C2=Cc3c(C)cc(C)n3[B-](F)(F)[N+]2=C1C", # CHEMBL1093296
    "CN1CC[C@@H]2CCc3cc[n+]([BH2-]C#N)cc3[C@@H]21", # CHEMBL21553
    "CC(C)[C@H]1C(=O)O[B@-](F)(c2ccccc2)/[N+]1=C\N(C)C", # CHEMBL2310957
    
    # Halogênios Incomuns
    "CC(=O)OI1(OC(C)=O)(OC(C)=O)OC(=O)c2ccccc21", # CHEMBL116656
    "OC(C/C(=C\Cl)[Te](Cl)(Cl)Cl)c1ccccc1" # CHEMBL181211 (Este também tem Te)
]

print("Checking SMILES with RDKit:")
print("----------------------------")

for i, smiles in enumerate(smiles_list):
    mol = Chem.MolFromSmiles(smiles)
    if mol is None:
        print(f"SMILES {i+1} ('{smiles}') FAILED to parse with RDKit.")
    else:
        try:
            # Generate canonical SMILES or InChI for comparison
            # InChI might be better for complex cases but can be very long
            canonical_smiles = Chem.MolToSmiles(mol, isomericSmiles=True)
            print(f"SMILES {i+1} ('{smiles}') parsed successfully with RDKit.")
            print(f"  RDKit Canonical SMILES: {canonical_smiles}")
        except Exception as e:
            print(f"SMILES {i+1} ('{smiles}') parsed, but RDKit failed to generate canonical form: {e}")
    print("-" * 20)
