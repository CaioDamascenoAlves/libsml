"""
sml - Python bindings for libsml (high-performance SMILES parser)

Usage:
    from sml import Molecule

    mol = Molecule("c1ccccc1")  # benzene
    print(mol.num_atoms)        # 6
    print(mol.atom_types)       # [1, 1, 1, 1, 1, 1]  (Carbon)
    print(mol.logp)             # ~1.56
    print(mol.tpsa)             # 0.0
    print(mol.mw)               # ~78.11
    print(mol.rings)            # [(6, [0, 1, 2, 3, 4, 5])]
    print(mol.adjacency)        # CSR as (row_ptr, col_idx)

    # Batch processing
    from sml import parse_batch
    mols = parse_batch(["CCO", "c1ccccc1", "CC(=O)O"])
"""

import ctypes
import ctypes.util
import os
import sys
from pathlib import Path

# Find shared library
_LIB_NAMES = [
    Path(__file__).parent / "libsml.so",
    Path(__file__).parent / "libsml.dylib",
    "libsml.so",
]

_lib = None
for name in _LIB_NAMES:
    try:
        _lib = ctypes.CDLL(str(name))
        break
    except OSError:
        continue

if _lib is None:
    raise ImportError(
        "Cannot find libsml.so. Build it with:\n"
        "  gcc -std=c99 -O2 -shared -fPIC -o libsml.so "
        "bindings/python/libsml_shim.c src/parser.c src/graph.c "
        "src/tokenizer.c -Iinclude -lm"
    )

# ============================================================================
# C TYPE DEFINITIONS
# ============================================================================

# Enums
SMILES_AROMATIC_TRUE = 1

# SmilesAtom struct layout (matches smiles.h)
class _SmilesAtom(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_int),
        ("charge", ctypes.c_int),
        ("hydrogen_count", ctypes.c_int),
        ("stereochemistry", ctypes.c_int),
        ("isotope", ctypes.c_uint8),
        ("is_aromatic", ctypes.c_int),
        ("cip_chirality", ctypes.c_int),
    ]

# SmilesGraph struct layout (matches smiles.h)
class _SmilesGraph(ctypes.Structure):
    _fields_ = [
        ("atoms", ctypes.POINTER(_SmilesAtom)),
        ("num_atoms", ctypes.c_int),
        ("row_ptr", ctypes.POINTER(ctypes.c_int)),
        ("col_indices", ctypes.POINTER(ctypes.c_int)),
        ("bond_types", ctypes.POINTER(ctypes.c_int)),
        ("bond_stereos", ctypes.POINTER(ctypes.c_int)),
        ("num_edges", ctypes.c_int),
        ("ring_count", ctypes.c_int),
        ("ring_sizes", ctypes.POINTER(ctypes.c_int)),
        ("ring_atoms", ctypes.POINTER(ctypes.POINTER(ctypes.c_int))),
        ("ring_pool", ctypes.c_void_p),
        ("last_error", ctypes.c_uint),
        ("error_position", ctypes.c_size_t),
        ("is_arena_alloc", ctypes.c_bool),
        ("ring_info", ctypes.c_void_p),
    ]

# ============================================================================
# FUNCTION SIGNATURES
# ============================================================================

_lib.smiles_parse.argtypes = [ctypes.c_char_p]
_lib.smiles_parse.restype = ctypes.POINTER(_SmilesGraph)

_lib.smiles_graph_free.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_graph_free.restype = None

_lib.smiles_atom_count.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_atom_count.restype = ctypes.c_int

_lib.smiles_bond_count.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_bond_count.restype = ctypes.c_int

_lib.smiles_detect_rings.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_detect_rings.restype = ctypes.c_bool

_lib.smiles_detect_aromaticity.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_detect_aromaticity.restype = ctypes.c_bool

_lib.smiles_calculate_logp.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_calculate_logp.restype = ctypes.c_float

_lib.smiles_calculate_tpsa.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_calculate_tpsa.restype = ctypes.c_float

_lib.smiles_calculate_molecular_weight.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_calculate_molecular_weight.restype = ctypes.c_float

_lib.smiles_atom_hybridization.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_atom_hybridization.restype = ctypes.c_int

_lib.smiles_validate.argtypes = [ctypes.c_char_p]
_lib.smiles_validate.restype = ctypes.c_bool

_lib.smiles_canonicalize.argtypes = [ctypes.c_char_p]
_lib.smiles_canonicalize.restype = ctypes.c_void_p  # raw pointer, don't auto-convert

_lib.smiles_free_string.argtypes = [ctypes.c_void_p]
_lib.smiles_free_string.restype = None

_lib.smiles_urf_count.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_urf_count.restype = ctypes.c_int
_lib.smiles_urf_size.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_urf_size.restype = ctypes.c_int
_lib.smiles_urf_atoms.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int,
                                  ctypes.POINTER(ctypes.POINTER(ctypes.c_int))]
_lib.smiles_urf_atoms.restype = ctypes.c_int
_lib.smiles_urf_bonds.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int,
                                  ctypes.POINTER(ctypes.POINTER(ctypes.c_int))]
_lib.smiles_urf_bonds.restype = ctypes.c_int
_lib.smiles_urf_cycle_count.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_urf_cycle_count.restype = ctypes.c_double
_lib.smiles_atom_smallest_ring.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_atom_smallest_ring.restype = ctypes.c_int

# Atom type names
# Matches SmilesAtomType enum in smiles.h (SMILES_ATOM_C=0, ...)
ATOM_NAMES = {
    0: "C", 1: "N", 2: "O", 3: "S", 4: "P",
    5: "F", 6: "Cl", 7: "Br", 8: "I", 9: "Si", 10: "As",
    11: "Se", 12: "B",
}

# ============================================================================
# MOLECULE CLASS
# ============================================================================

class Molecule:
    """High-performance molecular representation powered by libsml."""

    def __init__(self, smiles):
        """Parse a SMILES string into a molecular graph.

        Args:
            smiles: SMILES notation string (e.g. "CCO" for ethanol)

        Raises:
            ValueError: If SMILES cannot be parsed
        """
        if isinstance(smiles, str):
            smiles = smiles.encode('utf-8')
        self._ptr = _lib.smiles_parse(smiles)
        if not self._ptr:
            raise ValueError(f"Cannot parse SMILES: {smiles.decode()}")
        self._smiles = smiles.decode()
        self._rings_detected = False
        self._arom_detected = False

    def __del__(self):
        if hasattr(self, '_ptr') and self._ptr:
            _lib.smiles_graph_free(self._ptr)
            self._ptr = None

    def __repr__(self):
        return f"Molecule('{self._smiles}', atoms={self.num_atoms}, bonds={self.num_bonds})"

    def _ensure_rings(self):
        if not self._rings_detected:
            _lib.smiles_detect_rings(self._ptr)
            self._rings_detected = True

    def _ensure_aromaticity(self):
        self._ensure_rings()
        if not self._arom_detected:
            _lib.smiles_detect_aromaticity(self._ptr)
            self._arom_detected = True

    @property
    def smiles(self):
        """Original SMILES string."""
        return self._smiles

    @property
    def num_atoms(self):
        """Number of heavy atoms."""
        return self._ptr.contents.num_atoms

    @property
    def num_bonds(self):
        """Number of bonds (directed edges / 2)."""
        return self._ptr.contents.num_edges // 2

    @property
    def atom_types(self):
        """List of atom type indices."""
        n = self.num_atoms
        return [self._ptr.contents.atoms[i].type for i in range(n)]

    @property
    def atom_symbols(self):
        """List of atom element symbols."""
        return [ATOM_NAMES.get(t, "?") for t in self.atom_types]

    @property
    def charges(self):
        """List of formal charges per atom."""
        n = self.num_atoms
        return [self._ptr.contents.atoms[i].charge for i in range(n)]

    @property
    def hydrogen_counts(self):
        """List of hydrogen counts per atom."""
        n = self.num_atoms
        return [self._ptr.contents.atoms[i].hydrogen_count for i in range(n)]

    @property
    def is_aromatic(self):
        """List of booleans: is each atom aromatic?"""
        self._ensure_aromaticity()
        n = self.num_atoms
        return [self._ptr.contents.atoms[i].is_aromatic == SMILES_AROMATIC_TRUE
                for i in range(n)]

    @property
    def hybridizations(self):
        """List of hybridization states (0=SP3, 1=SP2, 2=SP, 3=AROMATIC)."""
        n = self.num_atoms
        return [_lib.smiles_atom_hybridization(self._ptr, i) for i in range(n)]

    @property
    def degrees(self):
        """List of atom degrees (from CSR row_ptr)."""
        n = self.num_atoms
        rp = self._ptr.contents.row_ptr
        return [rp[i + 1] - rp[i] for i in range(n)]

    @property
    def adjacency(self):
        """CSR adjacency as (row_ptr, col_indices) tuple of lists."""
        n = self.num_atoms
        ne = self._ptr.contents.num_edges
        rp = [self._ptr.contents.row_ptr[i] for i in range(n + 1)]
        ci = [self._ptr.contents.col_indices[i] for i in range(ne)]
        return rp, ci

    @property
    def rings(self):
        """List of (ring_size, atom_indices) tuples."""
        self._ensure_rings()
        g = self._ptr.contents
        result = []
        for r in range(g.ring_count):
            size = g.ring_sizes[r]
            atoms = [g.ring_atoms[r][j] for j in range(size)]
            result.append((size, atoms))
        return result

    @property
    def ring_count(self):
        """Number of rings (SSSR)."""
        self._ensure_rings()
        return self._ptr.contents.ring_count

    def ring_families(self):
        """Unique Ring Families: list of dicts with size, atoms, bonds
        (as (u, v) atom pairs) and cycle_count (relevant cycles)."""
        self._ensure_rings()
        g = self._ptr
        col = g.contents.col_indices
        rp = g.contents.row_ptr
        n = g.contents.num_atoms
        def slot_src(e):
            lo, hi = 0, n - 1
            while lo < hi:
                mid = (lo + hi + 1) // 2
                if rp[mid] <= e:
                    lo = mid
                else:
                    hi = mid - 1
            return lo
        result = []
        for u in range(_lib.smiles_urf_count(g)):
            ap = ctypes.POINTER(ctypes.c_int)()
            bp = ctypes.POINTER(ctypes.c_int)()
            na = _lib.smiles_urf_atoms(g, u, ctypes.byref(ap))
            nb = _lib.smiles_urf_bonds(g, u, ctypes.byref(bp))
            result.append({
                "size": _lib.smiles_urf_size(g, u),
                "atoms": [ap[i] for i in range(na)],
                "bonds": [(slot_src(bp[i]), col[bp[i]]) for i in range(nb)],
                "cycle_count": _lib.smiles_urf_cycle_count(g, u),
            })
        return result

    def smallest_ring(self, atom):
        """Size of the smallest ring through atom (0 if acyclic)."""
        self._ensure_rings()
        return _lib.smiles_atom_smallest_ring(self._ptr, atom)

    @property
    def logp(self):
        """Calculated LogP (Wildman-Crippen)."""
        return _lib.smiles_calculate_logp(self._ptr)

    @property
    def tpsa(self):
        """Topological Polar Surface Area."""
        self._ensure_aromaticity()
        return _lib.smiles_calculate_tpsa(self._ptr)

    @property
    def mw(self):
        """Molecular Weight."""
        return _lib.smiles_calculate_molecular_weight(self._ptr)

    def canonicalize(self):
        """Return canonical SMILES string."""
        ptr = _lib.smiles_canonicalize(self._smiles.encode())
        if ptr:
            canon = ctypes.string_at(ptr).decode()
            _lib.smiles_free_string(ptr)
            return canon
        return None


def validate(smiles):
    """Check if a SMILES string is valid without parsing."""
    if isinstance(smiles, str):
        smiles = smiles.encode()
    return bool(_lib.smiles_validate(smiles))


def parse_batch(smiles_list):
    """Parse multiple SMILES strings. Returns list of Molecule (None for failures)."""
    results = []
    for smi in smiles_list:
        try:
            results.append(Molecule(smi))
        except ValueError:
            results.append(None)
    return results
