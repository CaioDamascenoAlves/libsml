/*
 * smiles.h - SMILES Parser Library (stb-style header-only)
 * 
 * Author: Caio Damasceno Alves
 * License: MIT
 * Version: 0.1.0
 * 
 * Usage:
 *   #define SMILES_IMPLEMENTATION
 *   #include "smiles.h"
 * 
 * Features:
 *   - Zero dependencies
 *   - Single header file
 *   - CSR graph representation
 */

#ifndef SMILES_H
#define SMILES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <string.h>
#include <math.h>

/* Library version (Semantic Versioning 2.0.0). Keep in sync with
 * CITATION.cff and CHANGELOG.md. */
#define SMILES_VERSION_MAJOR 0
#define SMILES_VERSION_MINOR 1
#define SMILES_VERSION_PATCH 0
#define SMILES_VERSION_STRING "0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

/* ===== PUBLIC API ===== */

/* SMILES Parsing Flags */
typedef enum {
    SMILES_PARSE_SYNTAX_ONLY      = 0x00,
    SMILES_PARSE_VALIDATE_VALENCE  = 0x01,
    SMILES_PARSE_DETECT_RINGS     = 0x02,
    SMILES_PARSE_DETECT_AROMATICITY = 0x04,
    SMILES_PARSE_FULL_VALIDATION  = 0x07
} SmilesParseFlags;

/* Token Types (DDD: Value Objects do domínio léxico) */
typedef enum {
    SMILES_TOKEN_ATOM_ORGANIC,    /* C, N, O, S, P, etc */
    SMILES_TOKEN_ATOM_BRACKET,    /* [NH4+], [O-], etc */
    SMILES_TOKEN_BOND_SINGLE,     /* - */
    SMILES_TOKEN_BOND_DOUBLE,     /* = */
    SMILES_TOKEN_BOND_TRIPLE,     /* # */
    SMILES_TOKEN_BOND_AROMATIC,   /* : */
    SMILES_TOKEN_BOND_UP,         /* / */
    SMILES_TOKEN_BOND_DOWN,       /* \ */
    SMILES_TOKEN_BRANCH_OPEN,     /* ( */
    SMILES_TOKEN_BRANCH_CLOSE,    /* ) */
    SMILES_TOKEN_RING_CLOSURE,    /* 1-9, %10-%99 */
    SMILES_TOKEN_DOT,             /* . */
    SMILES_TOKEN_EOF,             /* End of input */
    SMILES_TOKEN_ERROR            /* Invalid token */
} SmilesTokenType;

/* Stereochemistry Types */
typedef enum {
    SMILES_STEREO_NONE,
    SMILES_STEREO_TETRA_CW,     /* Clockwise (@) */
    SMILES_STEREO_TETRA_CCW     /* Counter-clockwise (@@) */
} SmilesStereo;

/* CIP Stereochemistry Assignment (Cahn-Ingold-Prelog) */
typedef enum {
    SMILES_CIP_NONE,    /* Not a chiral center or not assigned */
    SMILES_CIP_R,       /* Rectus (clockwise priority decrease) */
    SMILES_CIP_S,       /* Sinister (counterclockwise priority decrease) */
    SMILES_CIP_E,       /* Entgegen (opposite sides of double bond) */
    SMILES_CIP_Z        /* Zusammen (same side of double bond) */
} SmilesCIPChirality;

typedef enum {
    SMILES_BOND_STEREO_NONE = 0,
    SMILES_BOND_STEREO_UP   = 1, /* / */
    SMILES_BOND_STEREO_DOWN = 2,  /* \ */
    SMILES_BOND_STEREO_CIS  = 3, /* Cis (Z) - calculated */
    SMILES_BOND_STEREO_TRANS = 4  /* Trans (E) - calculated */
} SmilesBondStereo;

/* Token (DDD: Aggregate Root do domínio léxico) */
typedef struct {
    SmilesTokenType type;
    const char* start;      /* Ponteiro para início do lexema (zero-copy) */
    size_t length;          /* Tamanho do lexema */
    int ring_number;        /* Para RING_CLOSURE: número do anel */
    SmilesStereo stereochemistry;     /* Para átomos */
    SmilesBondStereo bond_stereochemistry; /* Para ligações direcional (E/Z) */
} SmilesToken;

/* Tokenizer State (DDD: Entity) */
typedef struct {
    const char* input;
    size_t pos;
    size_t length;
} SmilesTokenizer;

/* Error Codes (for i18n support) */
typedef enum {
    SMILES_SUCCESS = 0,
    
    /* Lexical errors (100-199) */
    SMILES_ERR_INVALID_CHARACTER = 100,
    SMILES_ERR_UNEXPECTED_EOF = 101,
    SMILES_ERR_INVALID_BRACKET_ATOM = 102,
    SMILES_ERR_INVALID_RING_NUMBER = 103,
    
    /* Syntactic errors (200-299) */
    SMILES_ERR_UNBALANCED_PARENTHESES = 200,
    SMILES_ERR_UNCLOSED_RING = 201,
    SMILES_ERR_DUPLICATE_RING_NUMBER = 202,
    SMILES_ERR_INVALID_BOND_SYNTAX = 203,
    SMILES_ERR_EMPTY_INPUT = 204,
    SMILES_ERR_DUPLICATE_BOND = 205,
    SMILES_ERR_SELF_BOND = 206,
    
    /* Semantic/Chemical errors (300-399) */
    SMILES_ERR_VALENCE_EXCEEDED = 300,
    SMILES_ERR_INVALID_STEREOCHEMISTRY = 301,
    SMILES_ERR_INVALID_AROMATICITY = 302,
    
    /* Memory/Resource errors (400-499) */
    SMILES_ERR_OUT_OF_MEMORY = 400,
    SMILES_ERR_STACK_OVERFLOW = 401
} SmilesError;

typedef enum {
    SMILES_ATOM_C,
    SMILES_ATOM_N,
    SMILES_ATOM_O,
    SMILES_ATOM_S,
    SMILES_ATOM_P,
    SMILES_ATOM_F,      /* Fluorine */
    SMILES_ATOM_Cl,     /* Chlorine */
    SMILES_ATOM_Br,     /* Bromine */
    SMILES_ATOM_I,      /* Iodine */
    SMILES_ATOM_Si,     /* Silicon */
    SMILES_ATOM_As,     /* Arsenic */
    SMILES_ATOM_Se,     /* Selenium */
    SMILES_ATOM_B,      /* Boron */
    SMILES_ATOM_Zn,     /* Zinc */
    SMILES_ATOM_Al,     /* Aluminum */
    SMILES_ATOM_Hg,     /* Mercury */
    SMILES_ATOM_Sn,     /* Tin */
    SMILES_ATOM_Cr,     /* Chromium */
    SMILES_ATOM_Au,     /* Gold */
    SMILES_ATOM_Fe,     /* Iron */
    SMILES_ATOM_Co,     /* Cobalt */
    SMILES_ATOM_Ni,     /* Nickel */
    SMILES_ATOM_Sb,     /* Antimony */
    SMILES_ATOM_In,     /* Indium */
    SMILES_ATOM_Cd,     /* Cadmium */
    SMILES_ATOM_Ti,     /* Titanium */
    SMILES_ATOM_Pt,     /* Platinum */
    SMILES_ATOM_Cu,     /* Copper */
    SMILES_ATOM_Zr,     /* Zirconium */
    SMILES_ATOM_Ba,     /* Barium */
    SMILES_ATOM_Ca,     /* Calcium */
    SMILES_ATOM_Na,     /* Sodium */
    SMILES_ATOM_Bi,     /* Bismuth */
    SMILES_ATOM_V,      /* Vanadium */
    SMILES_ATOM_Nd,     /* Neodymium */
    SMILES_ATOM_Ga,     /* Gallium */
    SMILES_ATOM_Gd,     /* Gadolinium */
    SMILES_ATOM_Pd,     /* Palladium */
    SMILES_ATOM_Yb,     /* Ytterbium */
    SMILES_ATOM_Dy,     /* Dysprosium */
    SMILES_ATOM_Pb,     /* Lead */
    SMILES_ATOM_Mn,     /* Manganese */
    SMILES_ATOM_Tl,     /* Thallium */
    SMILES_ATOM_Mo,     /* Molybdenum */
    SMILES_ATOM_Be,     /* Beryllium */
    SMILES_ATOM_Ge,     /* Germanium */
    SMILES_ATOM_Te,     /* Tellurium */
    SMILES_ATOM_Ag,     /* Silver */
    SMILES_ATOM_K,      /* Potassium */
    SMILES_ATOM_Li,     /* Lithium */
    SMILES_ATOM_Mg,     /* Magnesium */
    SMILES_ATOM_At,     /* Astatine */
    SMILES_ATOM_Ar,     /* Argon */
    SMILES_ATOM_Ra,     /* Radium */
    SMILES_ATOM_Cs,     /* Cesium */
    SMILES_ATOM_He,     /* Helium */
    SMILES_ATOM_Xe,     /* Xenon */
    SMILES_ATOM_Sr,     /* Strontium */
    SMILES_ATOM_Rb,     /* Rubidium */
    SMILES_ATOM_Kr,     /* Krypton */
    SMILES_ATOM_UNKNOWN
} SmilesAtomType;

typedef enum {
    SMILES_BOND_UNDEFINED = 0,
    SMILES_BOND_SINGLE = 1,
    SMILES_BOND_DOUBLE = 2,
    SMILES_BOND_TRIPLE = 3,
    SMILES_BOND_AROMATIC = 4,
    SMILES_BOND_UP = 5,
    SMILES_BOND_DOWN = 6
} SmilesBondType;

/* Aromaticity Detection Results */
typedef enum {
    SMILES_AROMATIC_NONE = 0,      /* Not aromatic or not yet determined */
    SMILES_AROMATIC_TRUE = 1,      /* Aromatic (Hückel rule: 4n+2 π electrons) */
    SMILES_AROMATIC_UNKNOWN = 2    /* Aromatic detection failed or inconclusive */
} SmilesAromaticity;

/* Atomic Hybridization States (VSEPR Theory) */
typedef enum {
    SMILES_SP3,        /* Tetrahedral (109.5°) - 4 σ bonds, 0 π bonds */
    SMILES_SP2,        /* Trigonal planar (120°) - 3 σ bonds, 1 π bond */
    SMILES_SP,         /* Linear (180°) - 2 σ bonds, 2 π bonds */
    SMILES_AROMATIC,   /* Aromatic sp2 (delocalized π system) */
    SMILES_UNKNOWN     /* Cannot determine hybridization */
} SmilesHybridization;

typedef struct {
    SmilesAtomType type;
    int charge;
    int hydrogen_count;
    SmilesStereo stereochemistry;
    uint8_t isotope;  /* 0 = no isotope (natural abundance), e.g. 13 for [13C], 2 for [2H] */
    SmilesAromaticity is_aromatic; /* Aromaticity status (determined by smiles_detect_aromaticity) */
    SmilesCIPChirality cip_chirality; /* CIP R/S/E/Z assignment (determined by smiles_assign_cip_chirality) */
} SmilesAtom;

/**
 * Ring perception results beyond the SSSR, filled by smiles_detect_rings().
 * Read it through the smiles_urf_* and smiles_*_smallest_ring accessors; the
 * layout is internal and may change between versions.
 * Unique Ring Families: Kolodzik, Urbaczek & Rarey (2012), doi:10.1021/ci200629w.
 */
typedef struct SmilesRingInfo {
    int num_urfs;
    int* urf_size;          /* [num_urfs] ring size of every cycle in the URF */
    int* urf_atom_ptr;      /* [num_urfs + 1] offsets into urf_atoms */
    int* urf_atoms;         /* atoms of each URF, ascending */
    int* urf_bond_ptr;      /* [num_urfs + 1] offsets into urf_bonds */
    int* urf_bonds;         /* CSR slot (direction u < v) of each bond, ascending */
    double* urf_rc_count;   /* [num_urfs] relevant cycles; exact up to 2^53, rounded
                               above that, INFINITY on overflow */
    int* atom_urf_ptr;      /* [num_atoms + 1] offsets into atom_urfs */
    int* atom_urfs;         /* URF ids containing each atom, ascending */
    int* atom_min_ring;     /* [num_atoms] smallest relevant cycle through the atom, 0 = acyclic */
    int* edge_min_ring;     /* [num_edges] same per CSR slot (both directions), 0 = bridge */
    int num_rcfs;           /* relevant cycle families (for enumeration) */
    int* rcf_urf;           /* [num_rcfs] owning URF */
    int* rcf_desc;          /* [num_rcfs * 6] system, r, p, q, x, length (global atoms;
                               x = -1 odd family, -2 single-cycle system) */
    int num_systems;        /* biconnected ring systems */
    int* sys_edge_ptr;      /* [num_systems + 1] offsets into sys_edges */
    int* sys_edges;         /* CSR slots (u < v) of each system */
    int* atom_rank;         /* [num_atoms] canonical WL ranks, or NULL if never needed */
    bool aromaticity_approximate; /* set when a URF exceeded the aromaticity cycle cap */
} SmilesRingInfo;

typedef struct SmilesGraph {
    SmilesAtom* atoms;
    int num_atoms;
    
    // CSR (Compressed Sparse Row) format
    int* row_ptr;       // Tamanho: num_atoms + 1
    int* col_indices;   // Tamanho: num_edges
    SmilesBondType* bond_types;
    SmilesBondStereo* bond_stereos; // Novo array para estereoquímica de ligação (E/Z)
    int num_edges;
    
    // Ring perception (SSSR - Smallest Set of Smallest Rings)
    int ring_count;           // Number of rings found (cyclomatic number)
    int* ring_sizes;          // Size of each ring (e.g., 6 for benzene)
    int** ring_atoms;         // Atom indices for each ring
    void* ring_pool;          // Memory pool for ring storage (internal)
    
    // Error tracking (for i18n)
    SmilesError last_error;
    size_t error_position;  // Position in input string where error occurred
    
    // Memory management flags
    bool is_arena_alloc;    // True if allocated from arena (do not free individual pointers)

    // Ring families and ring membership (NULL = no rings or not computed)
    SmilesRingInfo* ring_info;
} SmilesGraph;

/* Memory Arena (High Performance) */
typedef struct {
    unsigned char* buffer;
    size_t capacity;
    size_t used;
    size_t peak_used;
    bool owns_buffer; /* If true, arena frees buffer on destroy */
} SmilesArena;

/* Arena API */
void smiles_arena_init(SmilesArena* arena, size_t size);
void smiles_arena_reset(SmilesArena* arena);
void smiles_arena_destroy(SmilesArena* arena);
void* smiles_arena_alloc(SmilesArena* arena, size_t size);
void* smiles_arena_alloc_align(SmilesArena* arena, size_t size, size_t alignment);

/* Batch Parsing API */
SmilesGraph* smiles_parse_into(const char* smiles_string, SmilesArena* arena, SmilesParseFlags flags);

/* Tokenizer API (DDD: Domain Services) */
void smiles_tokenizer_init(SmilesTokenizer* tokenizer, const char* input);
SmilesToken smiles_tokenizer_next(SmilesTokenizer* tokenizer);
SmilesToken smiles_tokenizer_peek(SmilesTokenizer* tokenizer);

/* Core Functions */
SmilesGraph* smiles_parse(const char* smiles_string);
SmilesGraph* smiles_parse_ex(const char* smiles_string, SmilesParseFlags flags);
void smiles_graph_free(SmilesGraph* graph);
bool smiles_validate(const char* smiles_string);

/* String cleanup utility */
void smiles_free_string(char* str);

/* Utility Functions */
int smiles_atom_count(const SmilesGraph* graph);
int smiles_bond_count(const SmilesGraph* graph);
void smiles_print_graph(const SmilesGraph* graph);

/* Ring Perception: SSSR, Relevant Cycles, Unique Ring Families */
/**
 * @brief Perceive rings: a minimum cycle basis (SSSR) in ring_count/ring_sizes/
 *        ring_atoms (each ring an ordered cycle) and Unique Ring Families plus
 *        smallest-ring membership in ring_info
 * @note SSSR choice is deterministic and independent of atom order except among
 *       atoms Weisfeiler-Lehman refinement cannot separate; use URFs (not the
 *       SSSR) for order-invariant features. Rejects non-simple graphs.
 * @note Idempotent for an unchanged graph. Calling it again after
 *       smiles_detect_aromaticity (which may extend is_aromatic, one of the WL
 *       initial labels) can select a different, equally minimal SSSR; URFs,
 *       relevant cycles and smallest rings are unaffected.
 * @param graph Parsed molecular graph (modified in place)
 * @return true on success (ring_info NULL for acyclic graphs); false for NULL,
 *         an empty graph, a non-simple graph or allocation failure (then no
 *         ring data is kept)
 * @complexity O(V + E) acyclic; if some ring system has nu >= 2, plus
 *             O(k (V + E) log V) for WL refinement, k <= the vertex count of
 *             the largest such system; per ring system with nu >= 2,
 *             O(n(n + m)) plus O(F nu m / 64), F = cycle families
 *             (F <= 2m^2 + nu n)
 * @reference Vismara (1997) doi:10.37236/1294; Kolodzik et al. (2012)
 *            doi:10.1021/ci200629w; Flachsenberg et al. (2017) doi:10.1021/acs.jcim.6b00736
 */
bool smiles_detect_rings(SmilesGraph* graph);

/* Aromaticity Detection (Hückel Rule) */
/**
 * @brief Detect aromatic atoms in molecular graph using Hückel's rule
 * @note Candidates are the relevant cycles of size 3..SMILES_AROMATIC_MAX_RING (8)
 *       of every Unique Ring Family (a unique set, unlike one particular SSSR).
 *       At most SMILES_AROMATIC_CYCLE_CAP (default 1000, overridable by a #define
 *       before the implementation) cycles are tested per URF; if a URF has more,
 *       the result is approximate and smiles_aromaticity_is_approximate() is true.
 *       Policy: aromaticity written in the SMILES is never removed, only extended
 *       (so c1ccc1 stays aromatic; cyclobutadiene handling is out of scope).
 *       A candidate cycle needs >= 1 aromatic bond and every atom not aromatic
 *       in the input must be sp2-capable in it: a carbon needs a double bond in
 *       the cycle (1 pi e-) or an exocyclic double bond (0 pi e-), a heteroatom
 *       fewer than 4 neighbours; so tetralin or phthalimide rings are rejected.
 *       Limitation: does not handle metals.
 *
 * @param graph Parsed molecular graph (ring_info is filled by smiles_detect_rings)
 * @return true if aromaticity detection succeeded, false on error
 *
 * @example
 *   SmilesGraph* g = smiles_parse("c1ccccc1");  // Benzene
 *   smiles_detect_rings(g);        // Must call first
 *   smiles_detect_aromaticity(g);
 *   // g->atoms[0].is_aromatic == SMILES_AROMATIC_TRUE
 *
 * @complexity O(sum over URFs of size <= 8 of cycles * size), cycles capped per URF
 * @reference Weininger (1988) - SMILES specification
 * @reference Hückel (1931) - Molecular orbital theory
 */
bool smiles_detect_aromaticity(SmilesGraph* graph);

/* ===== Unique Ring Families and ring membership ===== */

/**
 * @brief Number of Unique Ring Families found by smiles_detect_rings()
 * @param graph Molecular graph (may be NULL)
 * @return URF count; 0 for NULL, acyclic, or rings not detected
 * @complexity O(1)
 */
int smiles_urf_count(const SmilesGraph* graph);

/**
 * @brief Ring size shared by every relevant cycle of a URF
 * @param graph Molecular graph
 * @param urf URF index in [0, smiles_urf_count(graph))
 * @return Ring size, or -1 for invalid input
 * @complexity O(1)
 */
int smiles_urf_size(const SmilesGraph* graph, int urf);

/**
 * @brief Atoms covered by a URF (union of its relevant cycles)
 * @param graph Molecular graph
 * @param urf URF index
 * @param atoms Receives a pointer to the ascending atom list (owned by the graph); may be NULL
 * @return Number of atoms, or -1 for invalid input (then *atoms = NULL)
 * @complexity O(1)
 */
int smiles_urf_atoms(const SmilesGraph* graph, int urf, const int** atoms);

/**
 * @brief Bonds covered by a URF, as CSR slots of the direction u < v
 * @param graph Molecular graph
 * @param urf URF index
 * @param edges Receives a pointer to the ascending slot list (owned by the graph); may be NULL
 * @return Number of bonds, or -1 for invalid input (then *edges = NULL)
 * @complexity O(1)
 */
int smiles_urf_bonds(const SmilesGraph* graph, int urf, const int** edges);

/**
 * @brief Number of relevant cycles in a URF
 * @param graph Molecular graph
 * @param urf URF index
 * @return Cycle count (exact up to 2^53, rounded above that, INFINITY on
 *         overflow), or -1.0 for invalid input
 * @complexity O(1)
 */
double smiles_urf_cycle_count(const SmilesGraph* graph, int urf);

/**
 * @brief URFs that contain an atom
 * @param graph Molecular graph
 * @param atom Atom index
 * @param urfs Receives a pointer to the ascending URF id list (owned by the graph); may be NULL
 * @return Number of URFs (0 if acyclic), or -1 for invalid input
 * @complexity O(1)
 */
int smiles_atom_urfs(const SmilesGraph* graph, int atom, const int** urfs);

/**
 * @brief Size of the smallest ring through an atom (exact, atom-order invariant)
 * @param graph Molecular graph
 * @param atom Atom index
 * @return Ring size, 0 if the atom is in no ring, -1 for invalid input
 * @complexity O(1)
 */
int smiles_atom_smallest_ring(const SmilesGraph* graph, int atom);

/**
 * @brief Size of the smallest ring through a bond (exact, atom-order invariant)
 * @param graph Molecular graph
 * @param u First atom
 * @param v Second atom
 * @return Ring size, 0 for a non-ring bond, -1 if u and v are not bonded or invalid
 * @complexity O(deg(u))
 */
int smiles_bond_smallest_ring(const SmilesGraph* graph, int u, int v);

/**
 * @brief Whether aromaticity used a truncated set of candidate rings
 * @param graph Molecular graph
 * @return true if some URF had more relevant cycles than SMILES_AROMATIC_CYCLE_CAP
 * @complexity O(1)
 */
bool smiles_aromaticity_is_approximate(const SmilesGraph* graph);

/** Callback for smiles_urf_enumerate_cycles: ordered ring atoms; return false to stop. */
typedef bool (*SmilesCycleCallback)(const int* atoms, int size, void* ctx);

/**
 * @brief Enumerate the relevant cycles of a URF as ordered atom lists
 * @param graph Molecular graph (rings detected)
 * @param urf URF index
 * @param max_cycles Maximum number of cycles to deliver (>= 0)
 * @param callback Called once per cycle with consecutive bonded atoms
 * @param ctx User pointer passed to callback
 * @return Cycles delivered; -1 if max_cycles was reached before the URF was
 *         exhausted (or the callback stopped early); -2 on invalid input or
 *         allocation failure
 * @complexity O(cycles * ring size + V_s + E_s) time and O(V_s + E_s) memory per
 *             family (V_s/E_s = ring system size), independent of max_cycles
 */
int smiles_urf_enumerate_cycles(const SmilesGraph* graph, int urf, int max_cycles,
                                SmilesCycleCallback callback, void* ctx);


/* Molecular Properties - CIP Stereochemistry */
/**
 * @brief Assign Cahn-Ingold-Prelog (CIP) R/S chirality to all chiral centers
 * @note Implements CIP priority rules:
 *       1. Higher atomic number = higher priority
 *       2. For ties, recurse to next atom layer
 *       3. @ (CCW) or @@ (CW) determines spatial arrangement
 *       4. Assign R (clockwise priority decrease) or S (counterclockwise)
 *
 * @param graph Parsed molecular graph with stereochemistry markers
 * @return true if assignment succeeded, false on error
 *
 * @example
 *   SmilesGraph* g = smiles_parse("C[C@H](O)CC");  // (R)-2-butanol
 *   smiles_assign_cip_chirality(g);
 *   SmilesCIPChirality cip = smiles_get_cip_chirality(g, 1);
 *   // cip == SMILES_CIP_R
 *
 * @complexity O(V·degree²) - priority sorting per chiral center
 * @reference Cahn, Ingold, Prelog (1966) - "Specification of Molecular Chirality"
 * @application Drug design, chemical databases, enantioselective synthesis
 */
bool smiles_assign_cip_chirality(SmilesGraph* graph);

/**
 * @brief Get CIP chirality assignment for a specific atom
 * @param graph Parsed molecular graph (after smiles_assign_cip_chirality)
 * @param atom_index Index of atom to query
 * @return CIP assignment (R, S, E, Z, or NONE)
 */
SmilesCIPChirality smiles_get_cip_chirality(
    const SmilesGraph* graph,
    int atom_index
);



/* Chemical Validation (DDD: Domain Rules) */
/**
 * @brief Validate chemical valence rules for all atoms in graph
 * @note Follows VSEPR theory and standard valence rules:
 *       - Carbon: 4 bonds (can be adjusted by charge)
 *       - Nitrogen: 3 bonds (5 with positive charge)
 *       - Oxygen: 2 bonds
 *       - Sulfur: 2-6 bonds (hypervalent)
 *       - Phosphorus: 3-5 bonds (hypervalent)
 * 
 * @param graph Parsed molecular graph
 * @return true if all atoms have valid valence, false otherwise
 */
bool smiles_validate_valence(const SmilesGraph* graph);

/* Error Handling */
/**
 * @brief Get last error from graph
 * @param graph Parsed graph (can be NULL if parse failed)
 * @return Error code, or SMILES_SUCCESS if no error
 */
SmilesError smiles_get_last_error(const SmilesGraph* graph);

/* Internal cross-module helpers (not part of public API) */
/**
 * @brief Get standard (uncharged) valence for an atom type
 * @param type Atom type
 * @return Standard valence (number of bonds), or 0 for unknown types
 * @note Internal helper shared across module headers (e.g. smiles_properties.h);
 *       not part of the public API.
 */
int smiles__get_standard_valence(SmilesAtomType type);

#ifdef __cplusplus
}
#endif

/* ===== IMPLEMENTATION ===== */
#ifdef SMILES_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* Allocator hooks for ring perception (stb-style). Define all four before
 * including the implementation to override (tests inject failures this way). */
#ifndef SMILES_MALLOC
#define SMILES_MALLOC(sz)      malloc(sz)
#define SMILES_CALLOC(n, sz)   calloc((n), (sz))
#define SMILES_REALLOC(p, sz)  realloc((p), (sz))
#define SMILES_FREE(p)         free(p)
#endif

SmilesError smiles_get_last_error(const SmilesGraph* graph) {
    if (graph == NULL) {
        return SMILES_ERR_OUT_OF_MEMORY; /* Assume NULL means allocation failed */
    }
    return graph->last_error;
}

/* Edge list for dynamic construction */
typedef struct {
    int from;
    int to;
    SmilesBondType bond_type;
    SmilesBondStereo stereo;
} Edge;

/* Ring closure tracking */
typedef struct {
    int atom_idx;
    SmilesBondType bond_type;
} RingClosure;

/* Parser state (DDD: Aggregate) */
typedef struct {
    SmilesAtom* atoms;
    int* current_valence;
    int num_atoms;
    int atom_capacity;

    Edge* edges;
    int num_edges;
    int edge_capacity;

    int* branch_stack;      /* Stack of atom indices for branches */
    int branch_sp;          /* Stack pointer */
    int branch_capacity;

    RingClosure rings[100]; /* Ring closures by number */
    int last_atom;          /* Last atom added */
} ParserState;



/* Lookup table for maximum valence (simplified) */
static const int MAX_VALENCE[] = {
    [SMILES_ATOM_C] = 4,
    [SMILES_ATOM_N] = 3,
    [SMILES_ATOM_O] = 2,
    [SMILES_ATOM_S] = 6,
    [SMILES_ATOM_P] = 5,
    [SMILES_ATOM_F] = 1,   /* Fluorine - monovalent */
    [SMILES_ATOM_Cl] = 1,  /* Chlorine - monovalent */
    [SMILES_ATOM_Br] = 1,  /* Bromine - monovalent */
    [SMILES_ATOM_I] = 1,   /* Iodine - monovalent */
    [SMILES_ATOM_Si] = 4,  /* Silicon - tetravalent like carbon */
    [SMILES_ATOM_As] = 5,  /* Arsenic - similar to phosphorus */
    [SMILES_ATOM_Se] = 6,  /* Selenium - similar to sulfur */
    [SMILES_ATOM_Te] = 6,  /* Tellurium - similar to sulfur */
    [SMILES_ATOM_B] = 3,   /* Boron - trivalent */
    [SMILES_ATOM_Zn] = 2,  /* Zinc - typically divalent */
    [SMILES_ATOM_Ag] = 1,  /* Silver */
    [SMILES_ATOM_K] = 1,   /* Potassium */
    [SMILES_ATOM_Li] = 1,  /* Lithium */
    [SMILES_ATOM_Mg] = 2,  /* Magnesium */
    [SMILES_ATOM_Al] = 3,  /* Aluminum - trivalent */
    [SMILES_ATOM_Hg] = 2,  /* Mercury - typically divalent */
    [SMILES_ATOM_Sn] = 4,  /* Tin - tetravalent */
    [SMILES_ATOM_Cr] = 6,  /* Chromium - hexavalent (max state) */
    [SMILES_ATOM_Au] = 3,  /* Gold - trivalent (max common state) */
    [SMILES_ATOM_Fe] = 3,  /* Iron - trivalent (max common state) */
    [SMILES_ATOM_Co] = 3,  /* Cobalt - trivalent (max common state) */
    [SMILES_ATOM_Ni] = 2,  /* Nickel - divalent (most common) */
    [SMILES_ATOM_Sb] = 5,  /* Antimony - pentavalent (max state) */
    [SMILES_ATOM_In] = 3,  /* Indium - trivalent */
    [SMILES_ATOM_Cd] = 2,  /* Cadmium - divalent */
    [SMILES_ATOM_Ti] = 4,  /* Titanium - tetravalent */
    [SMILES_ATOM_Pt] = 4,  /* Platinum - tetravalent (max common) */
    [SMILES_ATOM_Cu] = 2,  /* Copper - divalent (most common) */
    [SMILES_ATOM_Zr] = 4,  /* Zirconium - tetravalent */
    [SMILES_ATOM_Ba] = 2,  /* Barium - divalent (alkaline earth) */
    [SMILES_ATOM_Ca] = 2,  /* Calcium - divalent (alkaline earth) */
    [SMILES_ATOM_Na] = 1,  /* Sodium - monovalent (alkali metal) */
    [SMILES_ATOM_Bi] = 3,  /* Bismuth - trivalent */
    [SMILES_ATOM_V] = 5,   /* Vanadium - pentavalent (max state) */
    [SMILES_ATOM_Nd] = 3,  /* Neodymium - trivalent (lanthanide) */
    [SMILES_ATOM_Ga] = 3,  /* Gallium - trivalent (group 13) */
    [SMILES_ATOM_Gd] = 3,  /* Gadolinium - trivalent (lanthanide) */
    [SMILES_ATOM_Pd] = 4,  /* Palladium - tetravalent (max common) */
    [SMILES_ATOM_Yb] = 3,  /* Ytterbium - trivalent (lanthanide) */
    [SMILES_ATOM_Dy] = 3,  /* Dysprosium - trivalent (lanthanide) */
    [SMILES_ATOM_Pb] = 4,  /* Lead - tetravalent */
    [SMILES_ATOM_Mn] = 7,  /* Manganese - heptavalent (max state) */
    [SMILES_ATOM_Tl] = 3,  /* Thallium - trivalent */
    [SMILES_ATOM_Mo] = 6,  /* Molybdenum - hexavalent */
    [SMILES_ATOM_Be] = 2,  /* Beryllium - divalent */
    [SMILES_ATOM_Ge] = 4,  /* Germanium - tetravalent */
    [SMILES_ATOM_Ra] = 2,  /* Radium - divalent (alkaline earth) */
    [SMILES_ATOM_Cs] = 1,  /* Cesium - monovalent (alkali metal) */
    [SMILES_ATOM_He] = 0,  /* Helium - noble gas */
    [SMILES_ATOM_Xe] = 8,  /* Xenon - can form bonds (XeF6), permissive max */
    [SMILES_ATOM_Sr] = 2,  /* Strontium - divalent (alkaline earth) */
    [SMILES_ATOM_Rb] = 1,  /* Rubidium - monovalent (alkali metal) */
    [SMILES_ATOM_Kr] = 2,  /* Krypton - can form bonds (KrF2) */
    [SMILES_ATOM_UNKNOWN] = 255 /* No check for unknown */
};

/* Maximum valence for aromatic atoms (lowercase in SMILES: c, n, o, s, p) */
/* Aromatic heteroatoms can exceed normal valence due to π-system participation */
static const int MAX_VALENCE_AROMATIC[] = {
    [SMILES_ATOM_C] = 8,    /* Carbon: permissive limit for complex fused aromatic systems */
    [SMILES_ATOM_N] = 6,    /* Nitrogen: permissive for aromatic systems */
    [SMILES_ATOM_O] = 6,    /* Oxygen: permissive for aromatic systems */
    [SMILES_ATOM_S] = 8,    /* Sulfur: permissive for aromatic systems */
    [SMILES_ATOM_P] = 6,    /* Phosphorus: permissive for aromatic systems */
    [SMILES_ATOM_F] = 1,    /* Fluorine: monovalent (doesn't participate in aromaticity) */
    [SMILES_ATOM_Cl] = 1,   /* Chlorine: monovalent (doesn't participate in aromaticity) */
    [SMILES_ATOM_Br] = 1,   /* Bromine: monovalent (doesn't participate in aromaticity) */
    [SMILES_ATOM_I] = 1,    /* Iodine: monovalent (doesn't participate in aromaticity) */
    [SMILES_ATOM_Si] = 4,   /* Silicon: doesn't typically participate in aromaticity */
    [SMILES_ATOM_As] = 5,   /* Arsenic: similar to P */
    [SMILES_ATOM_Se] = 6,   /* Selenium: similar to S */
    [SMILES_ATOM_Te] = 6,   /* Tellurium: similar to S */
    [SMILES_ATOM_B] = 3,    /* Boron: can participate in aromatic systems */
    [SMILES_ATOM_Zn] = 2,   /* Zinc: typically doesn't participate in aromaticity */
    [SMILES_ATOM_Al] = 3,   /* Aluminum: doesn't participate in aromaticity */
    [SMILES_ATOM_Hg] = 2,   /* Mercury: doesn't participate in aromaticity */
    [SMILES_ATOM_Sn] = 4,   /* Tin: doesn't participate in aromaticity */
    [SMILES_ATOM_Cr] = 6,   /* Chromium: doesn't participate in aromaticity */
    [SMILES_ATOM_Au] = 3,   /* Gold: doesn't participate in aromaticity */
    [SMILES_ATOM_Fe] = 3,   /* Iron: doesn't participate in aromaticity */
    [SMILES_ATOM_Co] = 3,   /* Cobalt: doesn't participate in aromaticity */
    [SMILES_ATOM_Ni] = 2,   /* Nickel: doesn't participate in aromaticity */
    [SMILES_ATOM_Sb] = 5,   /* Antimony: doesn't participate in aromaticity */
    [SMILES_ATOM_In] = 3,   /* Indium: doesn't participate in aromaticity */
    [SMILES_ATOM_Cd] = 2,   /* Cadmium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ti] = 4,   /* Titanium: doesn't participate in aromaticity */
    [SMILES_ATOM_Pt] = 4,   /* Platinum: doesn't participate in aromaticity */
    [SMILES_ATOM_Cu] = 2,   /* Copper: doesn't participate in aromaticity */
    [SMILES_ATOM_Zr] = 4,   /* Zirconium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ba] = 2,   /* Barium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ca] = 2,   /* Calcium: doesn't participate in aromaticity */
    [SMILES_ATOM_Na] = 1,   /* Sodium: doesn't participate in aromaticity */
    [SMILES_ATOM_Bi] = 3,   /* Bismuth: doesn't participate in aromaticity */
    [SMILES_ATOM_V] = 5,    /* Vanadium: doesn't participate in aromaticity */
    [SMILES_ATOM_Nd] = 3,   /* Neodymium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ga] = 3,   /* Gallium: doesn't participate in aromaticity */
    [SMILES_ATOM_Gd] = 3,   /* Gadolinium: doesn't participate in aromaticity */
    [SMILES_ATOM_Pd] = 4,   /* Palladium: doesn't participate in aromaticity */
    [SMILES_ATOM_Yb] = 3,   /* Ytterbium: doesn't participate in aromaticity */
    [SMILES_ATOM_Dy] = 3,   /* Dysprosium: doesn't participate in aromaticity */
    [SMILES_ATOM_Pb] = 4,   /* Lead: doesn't participate in aromaticity */
    [SMILES_ATOM_Mn] = 7,   /* Manganese: doesn't participate in aromaticity */
    [SMILES_ATOM_Tl] = 3,   /* Thallium: doesn't participate in aromaticity */
    [SMILES_ATOM_Mo] = 6,   /* Molybdenum: doesn't participate in aromaticity */
    [SMILES_ATOM_Be] = 2,   /* Beryllium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ge] = 4,   /* Germanium: doesn't participate in aromaticity */
    [SMILES_ATOM_Ra] = 2,   /* Radium: doesn't participate in aromaticity */
    [SMILES_ATOM_Cs] = 1,   /* Cesium: doesn't participate in aromaticity */
    [SMILES_ATOM_He] = 0,   /* Helium: doesn't participate in aromaticity */
    [SMILES_ATOM_Xe] = 8,   /* Xenon: doesn't participate in aromaticity */
    [SMILES_ATOM_Sr] = 2,   /* Strontium: doesn't participate in aromaticity */
    [SMILES_ATOM_Rb] = 1,   /* Rubidium: doesn't participate in aromaticity */
    [SMILES_ATOM_Kr] = 2,   /* Krypton: doesn't participate in aromaticity */
    [SMILES_ATOM_UNKNOWN] = 255
};

/* Lookup table for organic atoms (optimization) */
static const unsigned char IS_ORGANIC[256] = {
    ['C'] = 1, ['c'] = 1,
    ['N'] = 1, ['n'] = 1,
    ['O'] = 1, ['o'] = 1,
    ['S'] = 1, ['s'] = 1,
    ['P'] = 1, ['p'] = 1,
    ['B'] = 1, ['b'] = 1,
    ['F'] = 1, ['I'] = 1
};

static inline SmilesAtomType char_to_atom(char c) {
    switch (c) {
        case 'B': case 'b': return SMILES_ATOM_B;
        case 'C': case 'c': return SMILES_ATOM_C;
        case 'N': case 'n': return SMILES_ATOM_N;
        case 'O': case 'o': return SMILES_ATOM_O;
        case 'P': case 'p': return SMILES_ATOM_P;
        case 'S': case 's': return SMILES_ATOM_S;
        case 'F': return SMILES_ATOM_F;
        case 'I': return SMILES_ATOM_I;
        /* Other one-letter organic atoms should be added here if they exist */
        /* Note: 'Cl' and 'Br' are handled as two-character atoms elsewhere */
        default: return SMILES_ATOM_UNKNOWN;
    }
}

static inline bool is_organic_atom(char c) {
    return IS_ORGANIC[(unsigned char)c];
}

static inline bool is_two_char_atom(char c1, char c2) {
    return (c1 == 'C' && c2 == 'l') || (c1 == 'B' && c2 == 'r');
}

/* Helper: Add edge to edge list */
static void add_edge(ParserState* state, int from, int to, SmilesBondType bond_type, SmilesBondStereo stereo) {
    if (state->num_edges >= state->edge_capacity) {
        state->edge_capacity *= 2;
        state->edges = (Edge*)realloc(state->edges, state->edge_capacity * sizeof(Edge));
    }
    state->edges[state->num_edges].from = from;
    state->edges[state->num_edges].to = to;
    state->edges[state->num_edges].bond_type = bond_type;
    state->edges[state->num_edges].stereo = stereo;
    state->num_edges++;
}

static int add_atom(ParserState* state, SmilesAtomType type, bool is_aromatic) {
    if (state->num_atoms >= state->atom_capacity) {
        state->atom_capacity *= 2;
        state->atoms = (SmilesAtom*)realloc(state->atoms, state->atom_capacity * sizeof(SmilesAtom));
        state->current_valence = (int*)realloc(state->current_valence, state->atom_capacity * sizeof(int));
    }
    state->atoms[state->num_atoms].type = type;
    state->atoms[state->num_atoms].charge = 0;
    state->atoms[state->num_atoms].hydrogen_count = 0;
    state->atoms[state->num_atoms].stereochemistry = SMILES_STEREO_NONE;
    state->atoms[state->num_atoms].isotope = 0;  /* No isotope by default */
    state->atoms[state->num_atoms].is_aromatic = is_aromatic ? SMILES_AROMATIC_TRUE : SMILES_AROMATIC_NONE;
    state->atoms[state->num_atoms].cip_chirality = SMILES_CIP_NONE;
    state->current_valence[state->num_atoms] = 0;
    return state->num_atoms++;
}

// Helper function to parse content within brackets like [NH4+]
static bool parse_bracket_atom_content(const char* content, size_t length, SmilesAtomType* out_type, int* out_charge, int* out_h_count, SmilesStereo* out_stereo, uint8_t* out_isotope, bool* out_is_aromatic) {
    *out_type = SMILES_ATOM_UNKNOWN;
    *out_charge = 0;
    *out_h_count = 0;
    *out_stereo = SMILES_STEREO_NONE;
    *out_isotope = 0;  /* 0 = no isotope (natural abundance) */
    *out_is_aromatic = false;  /* Default: not aromatic */

    const char* ptr = content;
    const char* end = content + length;

    // 1. Parse isotope (e.g., 13 in [13C], 2 in [2H])
    if (ptr < end && isdigit(*ptr)) {
        int isotope_num = 0;
        while (ptr < end && isdigit(*ptr)) {
            isotope_num = isotope_num * 10 + (*ptr - '0');
            ptr++;
        }
        *out_isotope = (uint8_t)isotope_num;
    }

    // 2. Parse atomic symbol (e.g., N in NH4+, C in [13C], n in [nH])
    if (ptr < end && (isupper(*ptr) || islower(*ptr))) {
        char atom_chars[3] = {0};
        bool first_is_lower = islower(*ptr);
        if (first_is_lower) {
            *out_is_aromatic = true;  /* Lowercase = aromatic */
            atom_chars[0] = toupper(*ptr);  /* Convert to uppercase for matching */
        } else {
            atom_chars[0] = *ptr;
        }
        ptr++;

        if (ptr < end && islower(*ptr)) {
            /* Second char is always lowercase (e.g., 'e' in 'Te' or 'te') */
            /* Read it regardless of whether first char was upper or lower */
            atom_chars[1] = *ptr;
            ptr++;
        }

        if (strcmp(atom_chars, "N") == 0) *out_type = SMILES_ATOM_N;
        else if (strcmp(atom_chars, "C") == 0) *out_type = SMILES_ATOM_C;
        else if (strcmp(atom_chars, "O") == 0) *out_type = SMILES_ATOM_O;
        else if (strcmp(atom_chars, "S") == 0) *out_type = SMILES_ATOM_S;
        else if (strcmp(atom_chars, "P") == 0) *out_type = SMILES_ATOM_P;
        else if (strcmp(atom_chars, "F") == 0) *out_type = SMILES_ATOM_F;
        else if (strcmp(atom_chars, "Cl") == 0) *out_type = SMILES_ATOM_Cl;
        else if (strcmp(atom_chars, "Br") == 0) *out_type = SMILES_ATOM_Br;
        else if (strcmp(atom_chars, "I") == 0) *out_type = SMILES_ATOM_I;
        else if (strcmp(atom_chars, "Si") == 0) *out_type = SMILES_ATOM_Si;
        else if (strcmp(atom_chars, "As") == 0) *out_type = SMILES_ATOM_As;
        else if (strcmp(atom_chars, "Se") == 0) *out_type = SMILES_ATOM_Se;
        else if (strcmp(atom_chars, "Te") == 0) *out_type = SMILES_ATOM_Te;
        else if (strcmp(atom_chars, "Ag") == 0) *out_type = SMILES_ATOM_Ag;
        else if (strcmp(atom_chars, "K") == 0) *out_type = SMILES_ATOM_K;
        else if (strcmp(atom_chars, "Li") == 0) *out_type = SMILES_ATOM_Li;
        else if (strcmp(atom_chars, "Mg") == 0) *out_type = SMILES_ATOM_Mg;
        else if (strcmp(atom_chars, "At") == 0) *out_type = SMILES_ATOM_At;
        else if (strcmp(atom_chars, "Ar") == 0) *out_type = SMILES_ATOM_Ar;
        else if (strcmp(atom_chars, "B") == 0) *out_type = SMILES_ATOM_B;
        else if (strcmp(atom_chars, "Zn") == 0) *out_type = SMILES_ATOM_Zn;
        else if (strcmp(atom_chars, "Al") == 0) *out_type = SMILES_ATOM_Al;
        else if (strcmp(atom_chars, "Hg") == 0) *out_type = SMILES_ATOM_Hg;
        else if (strcmp(atom_chars, "Sn") == 0) *out_type = SMILES_ATOM_Sn;
        else if (strcmp(atom_chars, "Cr") == 0) *out_type = SMILES_ATOM_Cr;
        else if (strcmp(atom_chars, "Au") == 0) *out_type = SMILES_ATOM_Au;
        else if (strcmp(atom_chars, "Fe") == 0) *out_type = SMILES_ATOM_Fe;
        else if (strcmp(atom_chars, "Co") == 0) *out_type = SMILES_ATOM_Co;
        else if (strcmp(atom_chars, "Ni") == 0) *out_type = SMILES_ATOM_Ni;
        else if (strcmp(atom_chars, "Sb") == 0) *out_type = SMILES_ATOM_Sb;
        else if (strcmp(atom_chars, "In") == 0) *out_type = SMILES_ATOM_In;
        else if (strcmp(atom_chars, "Cd") == 0) *out_type = SMILES_ATOM_Cd;
        else if (strcmp(atom_chars, "Ti") == 0) *out_type = SMILES_ATOM_Ti;
        else if (strcmp(atom_chars, "Pt") == 0) *out_type = SMILES_ATOM_Pt;
        else if (strcmp(atom_chars, "Cu") == 0) *out_type = SMILES_ATOM_Cu;
        else if (strcmp(atom_chars, "Zr") == 0) *out_type = SMILES_ATOM_Zr;
        else if (strcmp(atom_chars, "Ba") == 0) *out_type = SMILES_ATOM_Ba;
        else if (strcmp(atom_chars, "Ca") == 0) *out_type = SMILES_ATOM_Ca;
        else if (strcmp(atom_chars, "Na") == 0) *out_type = SMILES_ATOM_Na;
        else if (strcmp(atom_chars, "Bi") == 0) *out_type = SMILES_ATOM_Bi;
        else if (strcmp(atom_chars, "V") == 0) *out_type = SMILES_ATOM_V;
        else if (strcmp(atom_chars, "Nd") == 0) *out_type = SMILES_ATOM_Nd;
        else if (strcmp(atom_chars, "Ga") == 0) *out_type = SMILES_ATOM_Ga;
        else if (strcmp(atom_chars, "Gd") == 0) *out_type = SMILES_ATOM_Gd;
        else if (strcmp(atom_chars, "Pd") == 0) *out_type = SMILES_ATOM_Pd;
        else if (strcmp(atom_chars, "Yb") == 0) *out_type = SMILES_ATOM_Yb;
        else if (strcmp(atom_chars, "Dy") == 0) *out_type = SMILES_ATOM_Dy;
        else if (strcmp(atom_chars, "Pb") == 0) *out_type = SMILES_ATOM_Pb;
        else if (strcmp(atom_chars, "Mn") == 0) *out_type = SMILES_ATOM_Mn;
        else if (strcmp(atom_chars, "Tl") == 0) *out_type = SMILES_ATOM_Tl;
        else if (strcmp(atom_chars, "Mo") == 0) *out_type = SMILES_ATOM_Mo;
        else if (strcmp(atom_chars, "Be") == 0) *out_type = SMILES_ATOM_Be;
        else if (strcmp(atom_chars, "Ge") == 0) *out_type = SMILES_ATOM_Ge;
        else if (strcmp(atom_chars, "Ra") == 0) *out_type = SMILES_ATOM_Ra;
        else if (strcmp(atom_chars, "Cs") == 0) *out_type = SMILES_ATOM_Cs;
        else if (strcmp(atom_chars, "He") == 0) *out_type = SMILES_ATOM_He;
        else if (strcmp(atom_chars, "Xe") == 0) *out_type = SMILES_ATOM_Xe;
        else if (strcmp(atom_chars, "Sr") == 0) *out_type = SMILES_ATOM_Sr;
        else if (strcmp(atom_chars, "Rb") == 0) *out_type = SMILES_ATOM_Rb;
        else if (strcmp(atom_chars, "Kr") == 0) *out_type = SMILES_ATOM_Kr;
        else if (strcmp(atom_chars, "H") == 0) *out_type = SMILES_ATOM_UNKNOWN;
        else return false;
    } else {
        return false;
    }

    // 3. Parse stereochemistry
    if (ptr < end && *ptr == '@') {
        ptr++;
        if (ptr < end && *ptr == '@') {
            *out_stereo = SMILES_STEREO_TETRA_CCW;
            ptr++;
        } else {
            *out_stereo = SMILES_STEREO_TETRA_CW;
        }
    }

    // 4. Parse hydrogen count
    if (ptr < end && *ptr == 'H') {
        ptr++;
        if (ptr < end && isdigit(*ptr)) {
            int h_val = 0;
            while (ptr < end && isdigit(*ptr)) {
                h_val = h_val * 10 + (*ptr - '0');
                ptr++;
            }
            *out_h_count = h_val;
        } else {
            *out_h_count = 1;
        }
    }

    // 5. Parse charge
    if (ptr < end && (*ptr == '+' || *ptr == '-')) {
        char initial_charge_char = *ptr;
        int sign = (initial_charge_char == '+') ? 1 : -1;
        ptr++;
        int charge_val = 0;
        if (ptr < end && isdigit(*ptr)) {
            while (ptr < end && isdigit(*ptr)) {
                charge_val = charge_val * 10 + (*ptr - '0');
                ptr++;
            }
        } else {
             charge_val = 1;
             while (ptr < end && *ptr == initial_charge_char) {
                charge_val++;
                ptr++;
             }
        }
        *out_charge = sign * charge_val;
    }

    return true; 
}


/* Helper: Allocate graph with arena allocation (single malloc for all data) */
static SmilesGraph* smiles_graph_alloc_arena(int num_atoms, int num_edges, SmilesArena* arena) {
    /* Calculate total size needed:
     *   - SmilesGraph struct
     *   - atoms array
     *   - row_ptr array
     *   - col_indices array
     *   - bond_types array
     */
    size_t graph_size = sizeof(SmilesGraph);
    size_t atoms_size = num_atoms * sizeof(SmilesAtom);
    size_t row_ptr_size = (num_atoms + 1) * sizeof(int);
    size_t col_indices_size = num_edges * sizeof(int);
    size_t bond_types_size = num_edges * sizeof(SmilesBondType);
    size_t bond_stereos_size = num_edges * sizeof(SmilesBondStereo); // Novo

    size_t total_size = graph_size + atoms_size + row_ptr_size +
                        col_indices_size + bond_types_size + bond_stereos_size; // Novo: adiciona bond_stereos_size

    /* Allocate single contiguous block */
    char* memory_block = NULL;
    
    if (arena) {
        memory_block = (char*)smiles_arena_alloc(arena, total_size);
    } else {
        memory_block = (char*)calloc(1, total_size);
    }
    
    if (!memory_block) return NULL;

    /* Partition arena into sections */
    SmilesGraph* graph = (SmilesGraph*)memory_block;
    char* ptr = memory_block + graph_size;

    graph->is_arena_alloc = (arena != NULL);
    graph->atoms = (SmilesAtom*)ptr;
    ptr += atoms_size;

    graph->row_ptr = (int*)ptr;
    ptr += row_ptr_size;

    graph->col_indices = (int*)ptr;
    ptr += col_indices_size;

    graph->bond_types = (SmilesBondType*)ptr;
    ptr += bond_types_size; // Novo: avança ponteiro após bond_types

    graph->bond_stereos = (SmilesBondStereo*)ptr; // Novo: atribui ponteiro para bond_stereos
    
    // Initialize ring detection fields
    graph->ring_count = 0;
    graph->ring_sizes = NULL;
    graph->ring_atoms = NULL;
    graph->ring_pool = NULL;
    graph->ring_info = NULL;

    return graph;
}

/* Helper: Convert edge list to CSR */
static void build_csr(SmilesGraph* graph, Edge* edges, int num_edges, int num_atoms) {
    /* CSR arrays already allocated by arena, just need to populate */
    graph->num_atoms = num_atoms;
    graph->num_edges = num_edges;

    /* Count degree of each atom */
    for (int i = 0; i < num_edges; i++) {
        graph->row_ptr[edges[i].from + 1]++;
    }

    /* Cumulative sum for row_ptr */
    for (int i = 0; i < num_atoms; i++) {
        graph->row_ptr[i + 1] += graph->row_ptr[i];
    }

    /* Fill col_indices and bond_types */
    int* current = (int*)calloc((size_t)(num_atoms > 0 ? num_atoms : 1), sizeof(int));
    for (int i = 0; i < num_edges; i++) {
        int from = edges[i].from;
        int pos = graph->row_ptr[from] + current[from];
        graph->col_indices[pos] = edges[i].to;
        graph->bond_types[pos] = edges[i].bond_type;
        graph->bond_stereos[pos] = edges[i].stereo; // Novo: preenche bond_stereos
        current[from]++;
    }
    free(current);
}

SmilesGraph* smiles_parse(const char* smiles_string) {
    /* Default behavior: fast parse with valence validation, but WITHOUT ring
     * perception or aromaticity detection.
     *
     * Rationale: smiles_parse() is the high-throughput entry point. The dominant
     * cost is SSSR ring perception + Hückel aromaticity; forcing them here roughly
     * halves single-thread throughput (measured on ChEMBL: valence-only 0.60M vs
     * full-validation 0.41M mol/s). Valence validation is kept because it is cheap
     * and rejects chemically impossible inputs (e.g. hypervalent carbon). Property
     * calculations (logp, tpsa, molecular weight) depend only on atom types and
     * implicit hydrogen counts -- both resolved during the base parse -- so they
     * remain correct without ring/aromaticity detection.
     *
     * Callers that need ring/aromaticity data must opt in via
     * smiles_parse_ex(str, SMILES_PARSE_FULL_VALIDATION) or call
     * smiles_detect_rings()/smiles_detect_aromaticity() explicitly.
     *
     * NOTE for maintainers: do NOT default this to FULL_VALIDATION -- ring
     * perception alone roughly halves throughput.
     */
    return smiles_parse_ex(smiles_string, SMILES_PARSE_VALIDATE_VALENCE);
}

SmilesGraph* smiles_parse_internal(const char* smiles_string, SmilesArena* arena, SmilesParseFlags flags) {
    if (!smiles_string || *smiles_string == '\0') {
        return NULL;
    }

    /* Initialize parser state */
    ParserState state = {0};
    SmilesGraph* graph = NULL;
    bool error = false;

    state.atom_capacity = 16;
    state.atoms = (SmilesAtom*)calloc(state.atom_capacity, sizeof(SmilesAtom));
    state.current_valence = (int*)calloc(state.atom_capacity, sizeof(int));
    state.edge_capacity = 32;
    state.edges = (Edge*)malloc(state.edge_capacity * sizeof(Edge));
    state.branch_capacity = 16;
    state.branch_stack = (int*)malloc(state.branch_capacity * sizeof(int));
    state.branch_sp = 0;
    state.last_atom = -1;

    for (int i = 0; i < 100; i++) {
        state.rings[i].atom_idx = -1;
    }

    /* Tokenize and parse */
    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, smiles_string);

    SmilesBondType pending_bond = SMILES_BOND_SINGLE;
    SmilesBondStereo pending_bond_stereo = SMILES_BOND_STEREO_NONE; // Novo: estereoquímica da ligação pendente
    SmilesStereo pending_stereo = SMILES_STEREO_NONE;

    while (1) {
        SmilesToken token = smiles_tokenizer_next(&tokenizer);

        if (token.type == SMILES_TOKEN_EOF || token.type == SMILES_TOKEN_ERROR) {
            if (token.type == SMILES_TOKEN_ERROR) error = true;
            break;
        }

        if (token.type == SMILES_TOKEN_DOT) {
            /* '.' separates disconnected components (salts, counter-ions,
             * mixtures). Break the bond chain -- the next atom starts a NEW
             * fragment with no edge to the previous one -- but keep parsing
             * so all fragments accumulate into the same graph. Ring-closure
             * digits are NOT reset here (valid SMILES may open a ring in one
             * fragment... though not typically close across '.'; existing
             * ring-bond bookkeeping is left untouched). */
            state.last_atom = -1;
            pending_bond = SMILES_BOND_SINGLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE;
            continue;
        }

        SmilesAtomType atom_type = SMILES_ATOM_UNKNOWN;
        int charge = 0;
        int h_count = 0;
        int atom_idx = -1;

        /* Track if current atom is aromatic (lowercase) for implicit bond detection */
        bool is_aromatic_atom = false;

        if (token.type == SMILES_TOKEN_ATOM_ORGANIC) {
            if (token.length == 2) {
                if (token.start[0] == 'C' && token.start[1] == 'l') atom_type = SMILES_ATOM_Cl;
                else if (token.start[0] == 'B' && token.start[1] == 'r') atom_type = SMILES_ATOM_Br;
                else atom_type = SMILES_ATOM_UNKNOWN;
            } else {
                atom_type = char_to_atom(token.start[0]);
            }
            is_aromatic_atom = (token.start[0] >= 'a' && token.start[0] <= 'z');
            atom_idx = add_atom(&state, atom_type, is_aromatic_atom);
        } else if (token.type == SMILES_TOKEN_ATOM_BRACKET) {
            const char* bracket_content = token.start + 1;
            size_t bracket_length = token.length - 2;
            SmilesStereo stereo = SMILES_STEREO_NONE;
            uint8_t isotope = 0;
            bool is_aromatic = false;
            if (!parse_bracket_atom_content(bracket_content, bracket_length, &atom_type, &charge, &h_count, &stereo, &isotope, &is_aromatic)) {
                error = true;
                break;
            }
            atom_idx = add_atom(&state, atom_type, is_aromatic);  /* Use detected aromaticity */
            state.atoms[atom_idx].charge = charge;
            state.atoms[atom_idx].hydrogen_count = h_count;
            state.atoms[atom_idx].isotope = isotope;
            if (stereo != SMILES_STEREO_NONE) {
                state.atoms[atom_idx].stereochemistry = stereo;
                pending_stereo = SMILES_STEREO_NONE;
            }
        }

        if (atom_idx != -1) {
            if (state.atoms[atom_idx].stereochemistry == SMILES_STEREO_NONE) {
                state.atoms[atom_idx].stereochemistry = pending_stereo;
            }
            pending_stereo = SMILES_STEREO_NONE;

            if (state.last_atom != -1) {
                /* Fix aromatic bond inference: only aromatic if BOTH atoms can be aromatic.
                 * Non-aromatic atoms (like Cl, F, Br, I) cannot participate in aromatic systems */
                SmilesBondType actual_bond = pending_bond;
                if (pending_bond == SMILES_BOND_AROMATIC) {
                    SmilesAtomType prev_type = state.atoms[state.last_atom].type;
                    SmilesAtomType curr_type = state.atoms[atom_idx].type;
                    /* Halogens and other non-ring atoms cannot be aromatic */
                    if (curr_type == SMILES_ATOM_F || curr_type == SMILES_ATOM_Cl ||
                        curr_type == SMILES_ATOM_Br || curr_type == SMILES_ATOM_I ||
                        prev_type == SMILES_ATOM_F || prev_type == SMILES_ATOM_Cl ||
                        prev_type == SMILES_ATOM_Br || prev_type == SMILES_ATOM_I) {
                        actual_bond = SMILES_BOND_SINGLE;
                    }
                }
                add_edge(&state, state.last_atom, atom_idx, actual_bond, pending_bond_stereo);
                SmilesBondStereo reverse_stereo = (pending_bond_stereo == SMILES_BOND_STEREO_NONE) ? 
                    SMILES_BOND_STEREO_NONE : (SmilesBondStereo)(3 - (int)pending_bond_stereo);
                add_edge(&state, atom_idx, state.last_atom, actual_bond, reverse_stereo);

                if (flags & SMILES_PARSE_VALIDATE_VALENCE) {
                    int bond_valence;
                    switch (pending_bond) {
                        case SMILES_BOND_SINGLE:   bond_valence = 1; break;
                        case SMILES_BOND_DOUBLE:   bond_valence = 2; break;
                        case SMILES_BOND_TRIPLE:   bond_valence = 3; break;
                        case SMILES_BOND_AROMATIC: bond_valence = 1; break;
                        case SMILES_BOND_UP:       bond_valence = 1; break; // Assumimos simples para valência
                        case SMILES_BOND_DOWN:     bond_valence = 1; break; // Assumimos simples para valência
                        default:                   bond_valence = 1; break;
                    }
                    state.current_valence[state.last_atom] += bond_valence;
                    state.current_valence[atom_idx] += bond_valence;

                    /* Valence is validated after parsing (smiles_validate_valence):
                     * implicit hydrogens are not known yet at this point, so an
                     * inline limit check would reject valid molecules. */
                }
            }
            state.last_atom = atom_idx;
            pending_bond = is_aromatic_atom ? SMILES_BOND_AROMATIC : SMILES_BOND_SINGLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE; // Reset
        }
        else if (token.type == SMILES_TOKEN_BOND_SINGLE) {
            pending_bond = SMILES_BOND_SINGLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE;
        }
        else if (token.type == SMILES_TOKEN_BOND_DOUBLE) {
            pending_bond = SMILES_BOND_DOUBLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE;
        }
        else if (token.type == SMILES_TOKEN_BOND_TRIPLE) {
            pending_bond = SMILES_BOND_TRIPLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE;
        }
        else if (token.type == SMILES_TOKEN_BOND_AROMATIC) {
            pending_bond = SMILES_BOND_AROMATIC;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE;
        }
        else if (token.type == SMILES_TOKEN_BOND_UP) { // Novo: ligação direcional
            pending_bond = SMILES_BOND_SINGLE; // Por padrão, direcional é simples
            pending_bond_stereo = token.bond_stereochemistry;
        }
        else if (token.type == SMILES_TOKEN_BOND_DOWN) { // Novo: ligação direcional
            pending_bond = SMILES_BOND_SINGLE; // Por padrão, direcional é simples
            pending_bond_stereo = token.bond_stereochemistry;
        }
        else if (token.type == SMILES_TOKEN_BRANCH_OPEN) {
            if (state.branch_sp >= state.branch_capacity) {
                state.branch_capacity *= 2;
                state.branch_stack = (int*)realloc(state.branch_stack, state.branch_capacity * sizeof(int));
            }
            state.branch_stack[state.branch_sp++] = state.last_atom;
        }
        else if (token.type == SMILES_TOKEN_BRANCH_CLOSE) {
            if (state.branch_sp > 0) {
                state.last_atom = state.branch_stack[--state.branch_sp];
            }
        }
        else if (token.type == SMILES_TOKEN_RING_CLOSURE) {
            int ring_num = token.ring_number;
            if (state.rings[ring_num].atom_idx == -1) {
                state.rings[ring_num].atom_idx = state.last_atom;
                state.rings[ring_num].bond_type = pending_bond; // NOTA: Estereoquímica de anel não é suportada
            } else {
                int other_atom_idx = state.rings[ring_num].atom_idx;
                SmilesBondType bond = state.rings[ring_num].bond_type;
                /* OpenSMILES forbids a ring bond from an atom to itself and a
                 * second bond between an already bonded pair (multigraph). */
                if (other_atom_idx == state.last_atom) {
                    error = true;
                    break;
                }
                bool duplicate_bond = false;
                for (int k = 0; k < state.num_edges; k++) {
                    if (state.edges[k].from == state.last_atom &&
                        state.edges[k].to == other_atom_idx) {
                        duplicate_bond = true;
                        break;
                    }
                }
                if (duplicate_bond) {
                    error = true;
                    break;
                }
                // NOTA: Estereoquímica de anel não é suportada aqui também
                add_edge(&state, state.last_atom, other_atom_idx, bond, pending_bond_stereo); 
                add_edge(&state, other_atom_idx, state.last_atom, bond, pending_bond_stereo);

                if (flags & SMILES_PARSE_VALIDATE_VALENCE) {
                    int ring_bond_valence;
                    switch (bond) {
                        case SMILES_BOND_SINGLE:   ring_bond_valence = 1; break;
                        case SMILES_BOND_DOUBLE:   ring_bond_valence = 2; break;
                        case SMILES_BOND_TRIPLE:   ring_bond_valence = 3; break;
                        case SMILES_BOND_AROMATIC: ring_bond_valence = 1; break;
                        case SMILES_BOND_UP:       ring_bond_valence = 1; break; // Assumimos simples para valência
                        case SMILES_BOND_DOWN:     ring_bond_valence = 1; break; // Assumimos simples para valência
                        default:                   ring_bond_valence = 1; break;
                    }
                    state.current_valence[state.last_atom] += ring_bond_valence;
                    state.current_valence[other_atom_idx] += ring_bond_valence;
                }
                state.rings[ring_num].atom_idx = -1;
            }
            pending_bond = SMILES_BOND_SINGLE;
            pending_bond_stereo = SMILES_BOND_STEREO_NONE; // Reset
        }
    }

    /* A ring-closure digit that was opened but never closed is invalid. */
    if (!error) {
        for (int i = 0; i < 100; i++) {
            if (state.rings[i].atom_idx != -1) {
                error = true;
                break;
            }
        }
    }

    if (!error) {
        graph = smiles_graph_alloc_arena(state.num_atoms, state.num_edges, arena);
        if (graph) {
            memcpy(graph->atoms, state.atoms, state.num_atoms * sizeof(SmilesAtom));
            build_csr(graph, state.edges, state.num_edges, state.num_atoms);

            if ((flags & SMILES_PARSE_VALIDATE_VALENCE) && !smiles_validate_valence(graph)) {
                smiles_graph_free(graph);
                graph = NULL;
                error = true;
            }

            if (!error && (flags & SMILES_PARSE_DETECT_RINGS)) {
                if (!smiles_detect_rings(graph)) {
                    smiles_graph_free(graph);
                    graph = NULL;
                    error = true;
                }
            }
            
            if (!error && (flags & SMILES_PARSE_DETECT_AROMATICITY)) {
                if ((flags & SMILES_PARSE_DETECT_RINGS) == 0) { // Aromaticity requires rings
                    smiles_detect_rings(graph);
                }
                if (!smiles_detect_aromaticity(graph)) {
                    smiles_graph_free(graph);
                    graph = NULL;
                    error = true;
                }
            }
        }
    }

    free(state.atoms);
    free(state.current_valence);
    free(state.edges);
    free(state.branch_stack);

    return graph;
}

SmilesGraph* smiles_parse_ex(const char* smiles_string, SmilesParseFlags flags) {
    return smiles_parse_internal(smiles_string, NULL, flags);
}

SmilesGraph* smiles_parse_into(const char* smiles_string, SmilesArena* arena, SmilesParseFlags flags) {
    return smiles_parse_internal(smiles_string, arena, flags);
}



/* Release every ring-perception allocation and reset the ring fields. */
static void smiles__ring_clear(SmilesGraph* graph) {
    SMILES_FREE(graph->ring_sizes);
    SMILES_FREE(graph->ring_atoms);
    SMILES_FREE(graph->ring_pool);
    SMILES_FREE(graph->ring_info);
    graph->ring_sizes = NULL;
    graph->ring_atoms = NULL;
    graph->ring_pool = NULL;
    graph->ring_info = NULL;
    graph->ring_count = 0;
}

void smiles_graph_free(SmilesGraph* graph) {
    if (!graph) return;

    /* Ring data is always heap-allocated, even for arena graphs. */
    smiles__ring_clear(graph);

    /* Arena allocation: everything in one block, single free */
    if (!graph->is_arena_alloc) {
        free(graph);
    }
}

bool smiles_validate(const char* smiles_string) {
    SmilesGraph* g = smiles_parse(smiles_string);
    bool valid = (g != NULL && g->num_atoms > 0);
    smiles_graph_free(g);
    return valid;
}

int smiles_atom_count(const SmilesGraph* graph) {
    return graph ? graph->num_atoms : 0;
}

int smiles_bond_count(const SmilesGraph* graph) {
    return graph ? graph->num_edges : 0;
}

static const SmilesRingInfo* smiles__ring_info_for_urf(const SmilesGraph* g, int urf) {
    if (!g || !g->ring_info || urf < 0 || urf >= g->ring_info->num_urfs) return NULL;
    return g->ring_info;
}

int smiles_urf_count(const SmilesGraph* graph) {
    return (graph && graph->ring_info) ? graph->ring_info->num_urfs : 0;
}

int smiles_urf_size(const SmilesGraph* graph, int urf) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    return ri ? ri->urf_size[urf] : -1;
}

int smiles_urf_atoms(const SmilesGraph* graph, int urf, const int** atoms) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri) {
        if (atoms) *atoms = NULL;
        return -1;
    }
    if (atoms) *atoms = ri->urf_atoms + ri->urf_atom_ptr[urf];
    return ri->urf_atom_ptr[urf + 1] - ri->urf_atom_ptr[urf];
}

int smiles_urf_bonds(const SmilesGraph* graph, int urf, const int** edges) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri) {
        if (edges) *edges = NULL;
        return -1;
    }
    if (edges) *edges = ri->urf_bonds + ri->urf_bond_ptr[urf];
    return ri->urf_bond_ptr[urf + 1] - ri->urf_bond_ptr[urf];
}

double smiles_urf_cycle_count(const SmilesGraph* graph, int urf) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    return ri ? ri->urf_rc_count[urf] : -1.0;
}

int smiles_atom_urfs(const SmilesGraph* graph, int atom, const int** urfs) {
    if (urfs) *urfs = NULL;
    if (!graph || atom < 0 || atom >= graph->num_atoms) return -1;
    const SmilesRingInfo* ri = graph->ring_info;
    if (!ri) return 0;
    if (urfs) *urfs = ri->atom_urfs + ri->atom_urf_ptr[atom];
    return ri->atom_urf_ptr[atom + 1] - ri->atom_urf_ptr[atom];
}

int smiles_atom_smallest_ring(const SmilesGraph* graph, int atom) {
    if (!graph || atom < 0 || atom >= graph->num_atoms) return -1;
    return graph->ring_info ? graph->ring_info->atom_min_ring[atom] : 0;
}

int smiles_bond_smallest_ring(const SmilesGraph* graph, int u, int v) {
    if (!graph || u < 0 || u >= graph->num_atoms || v < 0 || v >= graph->num_atoms) return -1;
    for (int e = graph->row_ptr[u]; e < graph->row_ptr[u + 1]; e++) {
        if (graph->col_indices[e] == v) {
            return graph->ring_info ? graph->ring_info->edge_min_ring[e] : 0;
        }
    }
    return -1;
}

bool smiles_aromaticity_is_approximate(const SmilesGraph* graph) {
    return graph && graph->ring_info && graph->ring_info->aromaticity_approximate;
}

void smiles_print_graph(const SmilesGraph* graph) {
    if (!graph) {
        printf("NULL graph\n");
        return;
    }

    printf("SMILES Graph:\n");
    printf("  Atoms: %d\n", graph->num_atoms);
    printf("  Bonds: %d\n", graph->num_edges);

    for (int i = 0; i < graph->num_atoms; i++) {
        const char* symbol = "?";
        switch (graph->atoms[i].type) {
            case SMILES_ATOM_C: symbol = "C"; break;
            case SMILES_ATOM_N: symbol = "N"; break;
            case SMILES_ATOM_O: symbol = "O"; break;
            case SMILES_ATOM_S: symbol = "S"; break;
            case SMILES_ATOM_P: symbol = "P"; break;
            default: break;
        }
        printf("  [%d] %s\n", i, symbol);
    }
}

/* ===== CHEMICAL VALIDATION (DDD: Domain Rules) ===== */

/**
 * @brief Get standard valence for an atom type
 * 
 * @details Implements VSEPR (Valence Shell Electron Pair Repulsion) theory
 *          and standard organic chemistry valence rules. Returns the typical
 *          number of bonds an uncharged atom forms.
 * 
 * @param type Atom type (C, N, O, S, P)
 * @param is_aromatic Whether atom is in aromatic system (affects N valence)
 * 
 * @return Standard valence (number of bonds), or 0 for unknown types
 * 
 * @note Valence rules:
 *       - Carbon (C): Always 4 bonds (tetrahedral sp³, trigonal sp², linear sp)
 *       - Nitrogen (N): 3 bonds normally (ammonia), 2 in aromatic rings (pyrrole)
 *       - Oxygen (O): 2 bonds (water, alcohols, ethers)
 *       - Sulfur (S): 2 bonds normally, but can expand to 4-6 (hypervalent)
 *       - Phosphorus (P): 3 bonds normally, can expand to 5 (hypervalent)
 * 
 * @see VSEPR Theory: https://en.wikipedia.org/wiki/VSEPR_theory
 * @see Hypervalency: https://en.wikipedia.org/wiki/Hypervalent_molecule
 */
int smiles__get_standard_valence(SmilesAtomType type) {
    switch (type) {
        case SMILES_ATOM_C:
            return 4;  /* Carbon: 4 bonds (CH₄, C₂H₄, C₂H₂) */
            
        case SMILES_ATOM_N:
            /* Nitrogen: 3 bonds max (NH₃, amines, pyrrole, imidazole)
             * Note: Aromatic N can have exocyclic substituents (Cn1cncn1)
             * Aromaticity affects H-inference, not max valence */
            return 3;
            
        case SMILES_ATOM_O:
            return 2;  /* Oxygen: 2 bonds (H₂O, ROH, ROR) */
            
        case SMILES_ATOM_S:
            return 2;  /* Sulfur: typically 2 bonds (H₂S, RSH, RSR) */
                       /* Note: Can expand to 4 (SO₂) or 6 (SF₆) */
            
        case SMILES_ATOM_P:
            return 3;  /* Phosphorus: typically 3 bonds (PH₃, PR₃) */
                       /* Note: Can expand to 5 (PCl₅, PF₅) */

        case SMILES_ATOM_B:
            return 3;  /* Boron: typically 3 bonds (BH₃, B(CH3)₃) */

        case SMILES_ATOM_F:
            return 1;  /* Fluorine: always 1 bond (HF, RF) - most electronegative */

        case SMILES_ATOM_Cl:
            return 1;  /* Chlorine: typically 1 bond (HCl, RCl) */

        case SMILES_ATOM_Br:
            return 1;  /* Bromine: typically 1 bond (HBr, RBr) */

        case SMILES_ATOM_I:
            return 1;  /* Iodine: typically 1 bond (HI, RI) */

        case SMILES_ATOM_Te:
            return 2;  /* Tellurium: typically 2 bonds (H2Te) - group 16 like S, Se */

        case SMILES_ATOM_Ag:
        case SMILES_ATOM_K:
        case SMILES_ATOM_Li:
        case SMILES_ATOM_Na:
            return 1;  /* Monovalent metals */

        case SMILES_ATOM_Mg:
        case SMILES_ATOM_Ca:
        case SMILES_ATOM_Be:
        case SMILES_ATOM_Zn:
            return 2;  /* Divalent metals */

        case SMILES_ATOM_At:
            return 1;  /* Astatine: Halogen */

        case SMILES_ATOM_Ar:
            return 0;  /* Argon: Noble gas (should be 0, but if bonded, parser handles it) */

        default:
            return 0;  /* Unknown atom type - skip validation */
    }
}

/**
 * @brief Calculate actual valence of an atom in molecular graph
 * 
 * @details Sums bond orders of all bonds connected to the atom, plus any
 *          explicitly specified hydrogens. Uses CSR (Compressed Sparse Row)
 *          graph format for efficient traversal.
 * 
 * @param graph Molecular graph in CSR format
 * @param atom_idx Index of atom in graph (0-based)
 * 
 * @return Total valence (sum of bond orders + explicit hydrogens)
 * 
 * @note Bond order counting:
 *       - Single bond: 1 electron pair = 1 valence unit
 *       - Double bond: 2 electron pairs = 2 valence units
 *       - Triple bond: 3 electron pairs = 3 valence units
 *       - Aromatic bond: ~1.5 electron pairs = 2 valence units (rounded up)
 * 
 * @note Implicit hydrogens are added during parsing and stored in
 *       atom->hydrogen_count (e.g., "C" has 4 implicit H, "[CH4]" has 4 explicit H)
 * 
 * @complexity O(degree(v)) where degree(v) is number of bonds to atom
 */
static int calculate_atom_valence(const SmilesGraph* graph, int atom_idx) {
    int valence = 0;
    
    /* Iterate through bonds connected to this atom using CSR format
     * CSR stores edges in contiguous memory for cache efficiency:
     * - row_ptr[i] = start index in col_indices for atom i
     * - row_ptr[i+1] = end index (exclusive)
     * - bond_types[j] = type of bond at edge j
     */
    int row_start = graph->row_ptr[atom_idx];
    int row_end = graph->row_ptr[atom_idx + 1];
    
    for (int i = row_start; i < row_end; i++) {
        SmilesBondType bond = graph->bond_types[i];
        
        switch (bond) {
            case SMILES_BOND_SINGLE:
            case SMILES_BOND_UP:
            case SMILES_BOND_DOWN:
                valence += 1;  /* σ-bond: C-C, C-N, C-O */
                break;
                
            case SMILES_BOND_DOUBLE:
                valence += 2;  /* σ + π bond: C=C, C=O, C=N */
                break;
                
            case SMILES_BOND_TRIPLE:
                valence += 3;  /* σ + 2π bonds: C≡C, C≡N */
                break;
                
            case SMILES_BOND_AROMATIC:
                /* Aromatic bonds have ~1.5 bond order (resonance).
                 * For valence validation, we count as 1 since the atom
                 * still only forms one σ bond (the π electrons are delocalized).
                 * This allows aromatic carbons with 3 bonds (2 aromatic + 1 H)
                 * to pass validation (benzene: c1ccccc1) */
                valence += 1;  /* Count as simple bond for validation */
                break;
            
            case SMILES_BOND_UNDEFINED:
                /* Undefined bond has no valence contribution */
                break;
        }
    }
    
    /* Add explicit hydrogen count (e.g., [CH4], [NH3], [OH2]) */
    valence += graph->atoms[atom_idx].hydrogen_count;
    
    return valence;
}

/**
 * @brief Validate valence for a single atom with charge consideration
 * 
 * @details Checks if atom's actual valence (sum of bond orders) does not
 *          exceed its maximum allowed valence. Accounts for formal charge,
 *          which can increase (positive) or decrease (negative) valence capacity.
 * 
 * @param graph Molecular graph containing atom
 * @param atom_idx Index of atom to validate
 * @param is_aromatic Whether atom is in aromatic system
 * 
 * @return true if valence is valid, false if exceeded
 * 
 * @note Charge effects on valence:
 *       - Positive charge (+1): Increases max valence by 1
 *         Example: [NH4]+ has 4 bonds (standard N is 3)
 *       - Negative charge (-1): Decreases max valence by 1
 *         Example: [OH]- has 1 bond (standard O is 2)
 * 
 * @note Hypervalent atoms (period 3+):
 *       - Sulfur: Can expand to 6 bonds using d-orbitals (SF₆, SO₄²⁻)
 *       - Phosphorus: Can expand to 5 bonds (PCl₅, PO₄³⁻)
 * 
 * @example Valid molecules:
 *          - NH3: N with 3 single bonds ✓
 *          - [NH4]+: N with 4 single bonds (charge +1) ✓
 *          - H2O: O with 2 single bonds ✓
 *          - [OH]-: O with 1 single bond (charge -1) ✓
 * 
 * @example Invalid molecules:
 *          - N(C)(C)(C)(C): N with 4 bonds but no charge ✗
 *          - O(C)(C)(C): O with 3 bonds ✗
 */
static bool validate_atom_valence(const SmilesGraph* graph, int atom_idx) {
    const SmilesAtom* atom = &graph->atoms[atom_idx];
    
    /* Get standard (uncharged) valence for this atom type */
    int standard_valence = smiles__get_standard_valence(atom->type);
    if (standard_valence == 0) {
        /* Unknown atom type - skip validation (permissive approach) */
        return true;
    }
    
    /* Adjust standard valence based on formal charge
     * Octet rule: Atoms want 8 electrons (noble gas configuration)
     */
    int max_valence = standard_valence;
    
    if (atom->type == SMILES_ATOM_B) {
        /* Group 13: Negative charge increases valence capacity (e.g., [BH4]- is 4) */
        max_valence = standard_valence - atom->charge;
    } else if (atom->type == SMILES_ATOM_C || atom->type == SMILES_ATOM_Si) {
        /* Group 14: Both positive and negative charges typically reduce valence to 3 */
        max_valence = standard_valence - abs(atom->charge);
    } else {
        /* Group 15, 16, 17: Positive charge increases capacity (e.g., [NH4]+ is 4) */
        max_valence = standard_valence + atom->charge;
    }
    
    /* Special handling for hypervalent atoms (period 3+) */
    if (atom->type == SMILES_ATOM_S || atom->type == SMILES_ATOM_Se || atom->type == SMILES_ATOM_Te) {
        /* Sulfur/Selenium/Tellurium:
         * - Neutral: 2, 4, 6
         * - Cation (+): Sulfonium/Telluronium -> 3 (e.g. [S+](C)(C)C)
         * - Anion (-): e.g. [Te-]
         * Max theoretical is 6. */
        max_valence = 6;
        if (atom->charge == 1) max_valence = 5; /* Conservative estimate */
    } else if (atom->type == SMILES_ATOM_P || atom->type == SMILES_ATOM_As) {
        /* Phosphorus/Arsenic: 3 -> 5
         * [P-] in PF6- has valence 6! 
         * [PH] with 6 F has valence 7! Extreme hypervalency. */
        if (atom->charge <= 0) {
            max_valence = 7; /* Allow extreme coordination */
        } else {
            max_valence = 5;
        }
    } else if (atom->type == SMILES_ATOM_I || atom->type == SMILES_ATOM_At) {
        /* Iodine/Astatine: IF7 exists -> valence 7 */
        max_valence = 7;
    } else if (atom->type == SMILES_ATOM_O && atom->charge == 1) {
        /* Oxonium/Pyrylium [O+]: 3 bonds (aromatic or aliphatic) */
        max_valence = 3;
    }
    
    /* Metals in complexes can have high coordination numbers */
    if (atom->type == SMILES_ATOM_Mg || atom->type == SMILES_ATOM_Ca || 
        atom->type == SMILES_ATOM_Zn || atom->type == SMILES_ATOM_Fe || 
        atom->type == SMILES_ATOM_Co || atom->type == SMILES_ATOM_Ni ||
        atom->type == SMILES_ATOM_Ag || atom->type == SMILES_ATOM_Au ||
        atom->type == SMILES_ATOM_Pt || atom->type == SMILES_ATOM_Pd) {
        max_valence = 8; /* Coordination chemistry (up to 8 for heavy metals) */
    }
    
    /* Calculate actual valence from graph structure */
    int actual_valence = calculate_atom_valence(graph, atom_idx);
    
    /* Validation: actual must not exceed maximum allowed */
    return actual_valence <= max_valence;
}

/**
 * @brief Validate chemical valence rules for all atoms in molecular graph
 * 
 * @details Iterates through all atoms and checks if each satisfies valence
 *          constraints based on:
 *          1. Atom type (C, N, O, S, P)
 *          2. Formal charge ([NH4]+, [O]-)
 *          3. Aromaticity (currently not detected, assumed false)
 *          4. Actual bonds in graph structure
 * 
 * @param graph Parsed molecular graph (must be non-NULL)
 * 
 * @return true if all atoms have valid valence, false otherwise
 * 
 * @note Current limitations:
 *       - Aromaticity detection not implemented (assumes aliphatic)
 *       - Only validates common atoms (C, N, O, S, P)
 *       - Unknown atoms pass validation (permissive)
 * 
 * @todo Add aromaticity perception (Hückel's rule: 4n+2 π-electrons)
 * @todo Extend validation to halogens (F, Cl, Br, I)
 * @todo Add formal charge calculation from structure
 * 
 * @complexity O(V + E) where V = atoms, E = bonds (CSR traversal)
 * 
 * @example Usage:
 * @code
 *   SmilesGraph* g = smiles_parse("CCO");  // Ethanol
 *   if (smiles_validate_valence(g)) {
 *       printf("Valid molecule!\n");
 *   }
 *   smiles_graph_free(g);
 * @endcode
 */
bool smiles_validate_valence(const SmilesGraph* graph) {
    if (!graph) {
        return false;  /* NULL graph is invalid */
    }
    
    /* Validate each atom independently */
    for (int i = 0; i < graph->num_atoms; i++) {
        if (!validate_atom_valence(graph, i)) {
            /* Atom i has invalid valence - molecule is chemically impossible */
            return false;
        }
    }
    
    return true;  /* All atoms passed validation */
}

/* ===== RING PERCEPTION (SSSR Algorithm) ===== */

/**
 * @brief Detect all rings using BFS-based cycle detection
 * @note Algorithm:
 *       1. Calculate cyclomatic number: R = E - V + 1
 *       2. For each edge, perform BFS to find shortest cycle
 *       3. Store unique smallest cycles
 *       
 *       Complexity: O(V·E) for sparse molecular graphs
 *       Space: O(V) for BFS queue and visited array
 */
/* ===== RING PERCEPTION (SSSR) ===== */







/* ===== RING PERCEPTION: SSSR, Relevant Cycles, Unique Ring Families =====
 *
 * design/specs/2026-10-11-ring-perception-urf-design.md
 *   1. simple-graph check, acyclic fast path;
 *   2. ring systems = biconnected components with a cycle (iterative
 *      Hopcroft-Tarjan, no recursion);
 *   3. per system: single cycle (nu = 1), or Vismara cycle families with a
 *      two-pass BFS, GF(2) relevance with B< / B=, and the URF relation of
 *      Kolodzik et al. (2012), mirroring RingDecomposerLib (Flachsenberg,
 *      Andresen & Rarey 2017);
 *   4. SSSR = greedy minimum basis over relevant prototypes in canonical order
 *      (integer Weisfeiler-Lehman ranks, atom index as last tie-break).
 * Internal helpers use the smiles__ring_ prefix and external linkage so the
 * test suites can call them; they are not part of the public API.
 */

typedef int (*SmilesRingCmp)(int a, int b, const void* ctx);

/* Grow a typed dynamic array to hold `need` elements; ok becomes false on OOM. */
#define SMILES_RING_RESERVE(ptr, cap, need, ok)                              \
    do {                                                                     \
        if ((need) > (cap)) {                                                \
            int nc_ = (cap) > 0 ? (cap) : 16;                                \
            while (nc_ < (need)) nc_ *= 2;                                   \
            void* q_ = SMILES_REALLOC((ptr), (size_t)nc_ * sizeof(*(ptr)));  \
            if (q_) { (ptr) = q_; (cap) = nc_; } else { (ok) = false; }      \
        }                                                                    \
    } while (0)

/**
 * Stable merge sort of an index array with a context comparator (qsort has no
 * context and a global would not be thread-safe). tmp must hold n ints.
 * @complexity O(n log n)
 */
void smiles__ring_sort(int* idx, int* tmp, int n, SmilesRingCmp cmp, const void* ctx) {
    if (n < 2) return;
    int h = n / 2;
    smiles__ring_sort(idx, tmp, h, cmp, ctx);
    smiles__ring_sort(idx + h, tmp, n - h, cmp, ctx);
    int i = 0, j = h, k = 0;
    while (i < h && j < n) tmp[k++] = (cmp(idx[j], idx[i], ctx) < 0) ? idx[j++] : idx[i++];
    while (i < h) tmp[k++] = idx[i++];
    while (j < n) tmp[k++] = idx[j++];
    memcpy(idx, tmp, (size_t)n * sizeof(int));
}

/* Comparator on the values themselves (sorting plain int arrays). */
int smiles__ring_cmp_int(int a, int b, const void* ctx) {
    (void)ctx;
    return (a > b) - (a < b);
}

typedef struct {
    const int* rows;
    int width;
} SmilesRingRowCtx;

static int smiles__ring_cmp_rows(int a, int b, const void* ctx) {
    const SmilesRingRowCtx* c = (const SmilesRingRowCtx*)ctx;
    const int* ra = c->rows + (size_t)a * (size_t)c->width;
    const int* rb = c->rows + (size_t)b * (size_t)c->width;
    for (int k = 0; k < c->width; k++) {
        if (ra[k] != rb[k]) return ra[k] < rb[k] ? -1 : 1;
    }
    return 0;
}

/* Dense ranks from a sorted index order; returns the number of classes. */
static int smiles__ring_dense_ranks(const int* idx, int n, int* rank,
                                    SmilesRingCmp cmp, const void* ctx) {
    int cls = 0;
    for (int i = 0; i < n; i++) {
        if (i > 0 && cmp(idx[i - 1], idx[i], ctx) != 0) cls++;
        rank[idx[i]] = cls;
    }
    return n > 0 ? cls + 1 : 0;
}

/**
 * Integer Weisfeiler-Lehman colour refinement. rank[v] depends only on the
 * labelled graph (element, charge, isotope, input aromaticity, degree, explicit
 * H, bond orders), never on atom order, except among atoms the refinement
 * cannot separate. Integer-only: identical on every platform.
 * Stops when the partition is stable or after max_rounds refinement rounds
 * (max_rounds <= 0: unlimited); the partition after any fixed number of
 * rounds is itself permutation invariant.
 * @return false on allocation failure
 * @complexity O(k (V + E) log V), k = min(max_rounds, rounds until stable) (k <= V)
 */
bool smiles__ring_wl_ranks(const SmilesGraph* g, int max_rounds, int* rank) {
    int n = g->num_atoms;
    if (n <= 0) return true;
    int maxdeg = 0;
    for (int v = 0; v < n; v++) {
        int d = g->row_ptr[v + 1] - g->row_ptr[v];
        if (d > maxdeg) maxdeg = d;
    }
    int width = 1 + 2 * maxdeg;
    if (width < 6) width = 6;
    int* rows = (int*)SMILES_MALLOC((size_t)n * (size_t)width * sizeof(int));
    int* idx = (int*)SMILES_MALLOC((size_t)n * sizeof(int));
    int* tmp = (int*)SMILES_MALLOC((size_t)n * sizeof(int));
    int* pairs = (int*)SMILES_MALLOC((size_t)(2 * maxdeg + 2) * sizeof(int));
    if (!rows || !idx || !tmp || !pairs) {
        SMILES_FREE(rows); SMILES_FREE(idx); SMILES_FREE(tmp); SMILES_FREE(pairs);
        return false;
    }
    SmilesRingRowCtx ctx = { rows, width };
    for (int v = 0; v < n; v++) {
        int* r = rows + (size_t)v * (size_t)width;
        const SmilesAtom* a = &g->atoms[v];
        for (int k = 0; k < width; k++) r[k] = INT_MIN;
        r[0] = (int)a->type;
        r[1] = a->charge;
        r[2] = (int)a->isotope;
        r[3] = (int)a->is_aromatic;
        r[4] = g->row_ptr[v + 1] - g->row_ptr[v];
        r[5] = a->hydrogen_count;
        idx[v] = v;
    }
    smiles__ring_sort(idx, tmp, n, smiles__ring_cmp_rows, &ctx);
    int classes = smiles__ring_dense_ranks(idx, n, rank, smiles__ring_cmp_rows, &ctx);
    for (int round = 0; max_rounds <= 0 || round < max_rounds; round++) {
        for (int v = 0; v < n; v++) {
            int* r = rows + (size_t)v * (size_t)width;
            int d = 0;
            for (int e = g->row_ptr[v]; e < g->row_ptr[v + 1]; e++) {
                int u = g->col_indices[e];
                int b = (int)g->bond_types[e], c = rank[u];
                /* The parser labels some bonds between two aromatic atoms as
                 * single (a ring digit resets the pending bond), so the same
                 * ring can carry mixed labels. Normalise them to aromatic. */
                if (b == (int)SMILES_BOND_SINGLE && g->atoms[v].is_aromatic && g->atoms[u].is_aromatic)
                    b = (int)SMILES_BOND_AROMATIC;
                int p = d;
                while (p > 0 && (pairs[2 * (p - 1)] > b ||
                                 (pairs[2 * (p - 1)] == b && pairs[2 * (p - 1) + 1] > c))) {
                    pairs[2 * p] = pairs[2 * (p - 1)];
                    pairs[2 * p + 1] = pairs[2 * (p - 1) + 1];
                    p--;
                }
                pairs[2 * p] = b;
                pairs[2 * p + 1] = c;
                d++;
            }
            r[0] = rank[v];
            for (int k = 0; k < 2 * d; k++) r[1 + k] = pairs[k];
            for (int k = 1 + 2 * d; k < width; k++) r[k] = INT_MIN;
            idx[v] = v;
        }
        smiles__ring_sort(idx, tmp, n, smiles__ring_cmp_rows, &ctx);
        int next = smiles__ring_dense_ranks(idx, n, rank, smiles__ring_cmp_rows, &ctx);
        if (next == classes) break;
        classes = next;
    }
    SMILES_FREE(rows); SMILES_FREE(idx); SMILES_FREE(tmp); SMILES_FREE(pairs);
    return true;
}

/* True if the graph has no self-loop and no repeated neighbour (simple graph).
 * Cycle bases, Vismara families and URFs are defined for simple graphs only.
 * @complexity O(sum of deg^2) without allocation */
bool smiles__ring_is_simple(const SmilesGraph* g) {
    for (int u = 0; u < g->num_atoms; u++) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_indices[e];
            if (v == u) return false;
            for (int f = e + 1; f < g->row_ptr[u + 1]; f++) {
                if (g->col_indices[f] == v) return false;
            }
        }
    }
    return true;
}

/* twin[e] = CSR slot of the opposite direction of slot e (simple graph). */
void smiles__ring_twins(const SmilesGraph* g, int* twin) {
    for (int u = 0; u < g->num_atoms; u++) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_indices[e];
            if (u >= v) continue;
            for (int f = g->row_ptr[v]; f < g->row_ptr[v + 1]; f++) {
                if (g->col_indices[f] == u) {
                    twin[e] = f;
                    twin[f] = e;
                    break;
                }
            }
        }
    }
}

/* Source atom of CSR slot e: the last u with row_ptr[u] <= e. O(log V). */
int smiles__ring_slot_src(const SmilesGraph* g, int e) {
    int lo = 0, hi = g->num_atoms - 1;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if (g->row_ptr[mid] <= e) lo = mid; else hi = mid - 1;
    }
    return lo;
}

/* Number of connected components (iterative), or -1 on allocation failure. */
int smiles__ring_components(const SmilesGraph* g) {
    int n = g->num_atoms, comps = 0;
    char* seen = (char*)SMILES_CALLOC((size_t)n + 1, 1);
    int* stack = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!seen || !stack) {
        SMILES_FREE(seen); SMILES_FREE(stack);
        return -1;
    }
    for (int s = 0; s < n; s++) {
        if (seen[s]) continue;
        comps++;
        int sp = 0;
        stack[sp++] = s;
        seen[s] = 1;
        while (sp > 0) {
            int u = stack[--sp];
            for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
                int v = g->col_indices[e];
                if (!seen[v]) { seen[v] = 1; stack[sp++] = v; }
            }
        }
    }
    SMILES_FREE(seen); SMILES_FREE(stack);
    return comps;
}

/* Biconnected components that contain a cycle ("ring systems"). */
typedef struct {
    int num_systems;
    int* edge_ptr;   /* [num_systems + 1] offsets into edges */
    int* edges;      /* canonical CSR slots (direction u < v) */
} SmilesRingSystems;

void smiles__ring_systems_free(SmilesRingSystems* s) {
    SMILES_FREE(s->edge_ptr);
    SMILES_FREE(s->edges);
    s->edge_ptr = NULL;
    s->edges = NULL;
    s->num_systems = 0;
}

static int smiles__ring_canon(const SmilesGraph* g, const int* twin, int u, int e) {
    return (u < g->col_indices[e]) ? e : twin[e];
}

/**
 * Ring systems via an iterative Hopcroft-Tarjan DFS with an explicit vertex
 * stack and edge stack (no recursion, safe for 10^5+ atom chains and rings).
 * Components with a single edge (bridges) are discarded.
 * @return false on allocation failure (out is left empty)
 * @complexity O(V + E)
 */
bool smiles__ring_decompose(const SmilesGraph* g, const int* twin, SmilesRingSystems* out) {
    int n = g->num_atoms, m = g->num_edges / 2;
    out->num_systems = 0;
    out->edge_ptr = NULL;
    out->edges = NULL;
    int* disc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* low = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* it = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* pedge = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* vstack = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* estack = (int*)SMILES_MALLOC(((size_t)m + 1) * sizeof(int));
    int* ptr = (int*)SMILES_MALLOC(((size_t)m + 2) * sizeof(int));
    int* edges = (int*)SMILES_MALLOC(((size_t)m + 1) * sizeof(int));
    bool ok = disc && low && it && pedge && vstack && estack && ptr && edges;
    if (ok) {
        int time = 0, nsys = 0, nedges = 0;
        ptr[0] = 0;
        for (int v = 0; v < n; v++) disc[v] = -1;
        for (int s = 0; s < n; s++) {
            if (disc[s] != -1) continue;
            int sp = 0, ep = 0;
            vstack[sp++] = s;
            disc[s] = low[s] = time++;
            it[s] = g->row_ptr[s];
            pedge[s] = -1;
            while (sp > 0) {
                int u = vstack[sp - 1];
                if (it[u] < g->row_ptr[u + 1]) {
                    int e = it[u]++;
                    int v = g->col_indices[e];
                    int ce = smiles__ring_canon(g, twin, u, e);
                    if (ce == pedge[u]) continue;
                    if (disc[v] == -1) {
                        estack[ep++] = ce;
                        pedge[v] = ce;
                        disc[v] = low[v] = time++;
                        it[v] = g->row_ptr[v];
                        vstack[sp++] = v;
                    } else if (disc[v] < disc[u]) {
                        estack[ep++] = ce;
                        if (disc[v] < low[u]) low[u] = disc[v];
                    }
                } else {
                    sp--;
                    if (sp > 0) {
                        int p = vstack[sp - 1];
                        if (low[u] < low[p]) low[p] = low[u];
                        if (low[u] >= disc[p]) {
                            int start = nedges, ce;
                            do {
                                ce = estack[--ep];
                                edges[nedges++] = ce;
                            } while (ce != pedge[u]);
                            if (nedges - start >= 2) ptr[++nsys] = nedges;
                            else nedges = start;   /* a bridge, not a ring system */
                        }
                    }
                }
            }
        }
        out->num_systems = nsys;
        out->edge_ptr = ptr;
        out->edges = edges;
        ptr = NULL;
        edges = NULL;
    }
    SMILES_FREE(disc); SMILES_FREE(low); SMILES_FREE(it); SMILES_FREE(pedge);
    SMILES_FREE(vstack); SMILES_FREE(estack); SMILES_FREE(ptr); SMILES_FREE(edges);
    return ok;
}

/* One ring system with local vertex ids in canonical (rank, global index)
 * order, local CSR with neighbours ascending, and all-pairs shortest-path
 * data (filled by smiles__ring_local_apsp). */
typedef struct {
    int n, m, words;          /* vertices, edges, 64-bit words per edge bitset */
    int* gv;                  /* [n] global atom */
    int* ge;                  /* [m] global canonical slot */
    int* eu; int* ev;         /* [m] local endpoints */
    int* row; int* col; int* eid;  /* local CSR: [n+1], [2m], [2m] */
    int* pos;                 /* [n] Vismara order position (degree, local id) */
    int* dist; int* pred;     /* [n*n] row r = BFS from root r */
    unsigned char* reach;     /* [n*n] v in V_r (shortest path through vertices before r) */
    double* npath;            /* [n*n] shortest paths r -> v inside the restricted DAG */
    int* queue; unsigned char* color; int* mark; int* stack; int* cand;  /* [n] scratch */
    int stamp;
} SmilesRingLocal;

void smiles__ring_local_free(SmilesRingLocal* L) {
    SMILES_FREE(L->gv); SMILES_FREE(L->ge); SMILES_FREE(L->eu); SMILES_FREE(L->ev);
    SMILES_FREE(L->row); SMILES_FREE(L->col); SMILES_FREE(L->eid); SMILES_FREE(L->pos);
    SMILES_FREE(L->dist); SMILES_FREE(L->pred); SMILES_FREE(L->reach); SMILES_FREE(L->npath);
    SMILES_FREE(L->queue); SMILES_FREE(L->color); SMILES_FREE(L->mark);
    SMILES_FREE(L->stack); SMILES_FREE(L->cand);
    memset(L, 0, sizeof(*L));
}

typedef struct {
    const int* rank;
} SmilesRingRankCtx;

static int smiles__ring_cmp_global(int a, int b, const void* ctx) {
    const int* rank = ((const SmilesRingRankCtx*)ctx)->rank;
    int ra = rank ? rank[a] : 0, rb = rank ? rank[b] : 0;
    if (ra != rb) return ra < rb ? -1 : 1;
    return (a > b) - (a < b);
}

static int smiles__ring_cmp_pos(int a, int b, const void* ctx) {
    const int* row = (const int*)ctx;
    int da = row[a + 1] - row[a], db = row[b + 1] - row[b];
    if (da != db) return da < db ? -1 : 1;
    return (a > b) - (a < b);
}

/**
 * Local view of one ring system. Local ids follow (WL rank, global index), so
 * every later tie-break by local id is a canonical tie-break.
 * @return false on allocation failure (L freed)
 * @complexity O(m log m)
 */
bool smiles__ring_local_build(const SmilesGraph* g, const int* sys_edges, int m,
                              const int* rank, int* loc, SmilesRingLocal* L) {
    memset(L, 0, sizeof(*L));
    L->m = m;
    L->words = (m + 63) / 64;
    int nv = 0;   /* declared before the first goto: the fail path reads it */
    int* verts = (int*)SMILES_MALLOC((size_t)(2 * m + 1) * sizeof(int));
    int* tmp = (int*)SMILES_MALLOC((size_t)(2 * m + 1) * sizeof(int));
    L->ge = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    L->eu = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    L->ev = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    if (!verts || !tmp || !L->ge || !L->eu || !L->ev) goto fail;
    for (int k = 0; k < m; k++) {
        int e = sys_edges[k];
        int ends[2] = { smiles__ring_slot_src(g, e), g->col_indices[e] };
        for (int t = 0; t < 2; t++) {
            if (loc[ends[t]] == -1) { loc[ends[t]] = 0; verts[nv++] = ends[t]; }
        }
    }
    SmilesRingRankCtx rctx = { rank };
    smiles__ring_sort(verts, tmp, nv, smiles__ring_cmp_global, &rctx);
    for (int i = 0; i < nv; i++) loc[verts[i]] = i;
    L->n = nv;
    L->gv = verts;
    verts = NULL;
    L->row = (int*)SMILES_CALLOC((size_t)nv + 1, sizeof(int));
    L->col = (int*)SMILES_MALLOC((size_t)(2 * m) * sizeof(int));
    L->eid = (int*)SMILES_MALLOC((size_t)(2 * m) * sizeof(int));
    L->pos = (int*)SMILES_MALLOC((size_t)nv * sizeof(int));
    int* fill = (int*)SMILES_MALLOC(((size_t)nv + 1) * sizeof(int));
    if (!L->row || !L->col || !L->eid || !L->pos || !fill) { SMILES_FREE(fill); goto fail; }
    for (int k = 0; k < m; k++) {
        int e = sys_edges[k];
        int u = loc[smiles__ring_slot_src(g, e)], v = loc[g->col_indices[e]];
        L->ge[k] = e; L->eu[k] = u; L->ev[k] = v;
        L->row[u + 1]++; L->row[v + 1]++;
    }
    for (int i = 0; i < nv; i++) L->row[i + 1] += L->row[i];
    for (int i = 0; i < nv; i++) fill[i] = L->row[i];
    for (int k = 0; k < m; k++) {
        int u = L->eu[k], v = L->ev[k];
        L->col[fill[u]] = v; L->eid[fill[u]++] = k;
        L->col[fill[v]] = u; L->eid[fill[v]++] = k;
    }
    SMILES_FREE(fill);
    /* neighbours ascending by local id (= canonical order); degrees are small */
    for (int i = 0; i < nv; i++) {
        for (int a = L->row[i] + 1; a < L->row[i + 1]; a++) {
            int c = L->col[a], d = L->eid[a], b = a;
            while (b > L->row[i] && L->col[b - 1] > c) {
                L->col[b] = L->col[b - 1]; L->eid[b] = L->eid[b - 1]; b--;
            }
            L->col[b] = c; L->eid[b] = d;
        }
    }
    for (int i = 0; i < nv; i++) tmp[i] = i;
    smiles__ring_sort(tmp, tmp + nv, nv, smiles__ring_cmp_pos, L->row);
    for (int i = 0; i < nv; i++) L->pos[tmp[i]] = i;
    for (int i = 0; i < nv; i++) loc[L->gv[i]] = -1;
    SMILES_FREE(tmp);
    return true;
fail:
    if (verts) {
        for (int i = 0; i < nv; i++) loc[verts[i]] = -1;
    } else if (L->gv) {
        for (int i = 0; i < L->n; i++) loc[L->gv[i]] = -1;
    }
    SMILES_FREE(verts);
    SMILES_FREE(tmp);
    smiles__ring_local_free(L);
    return false;
}

/* Local edge id of the bond a-b, or -1. */
static int smiles__ring_edge_between(const SmilesRingLocal* L, int a, int b) {
    for (int k = L->row[a]; k < L->row[a + 1]; k++) {
        if (L->col[k] == b) return L->eid[k];
    }
    return -1;
}

/**
 * Two-pass BFS from root r, exactly as RingDecomposerLib's RDL_findpaths:
 * pass 1 visits only vertices before r in the Vismara order and marks them
 * reachable; pass 2 visits everything and un-marks a vertex whose distance
 * shrinks (it is not in V_r), keeping the pass-1 predecessor otherwise.
 * Then counts shortest paths in the DAG {z -> y : (z == r or reach[z]),
 * reach[y], dist[z] + 1 == dist[y]}.
 * @complexity O(n + m)
 */
void smiles__ring_bfs_root(const SmilesRingLocal* L, int r, int* dist, int* pred,
                           unsigned char* reach, double* npath, int* queue,
                           unsigned char* color) {
    int n = L->n, t = 0;
    for (int j = 0; j < n; j++) { dist[j] = INT_MAX; pred[j] = -1; reach[j] = 0; }
    for (int run = 1; run <= 2; run++) {
        int h = 0;
        t = 0;
        for (int j = 0; j < n; j++) color[j] = 0;
        dist[r] = 0; pred[r] = r; color[r] = 1; queue[t++] = r;
        while (h < t) {
            int w = queue[h++];
            for (int k = L->row[w]; k < L->row[w + 1]; k++) {
                int j = L->col[k];
                if (run == 1 && L->pos[j] >= L->pos[r]) continue;
                if (color[j]) continue;
                if (run == 2 && dist[w] + 1 < dist[j]) { reach[j] = 0; pred[j] = w; }
                if (run == 1) pred[j] = w;
                if (dist[j] > dist[w] + 1) dist[j] = dist[w] + 1;
                color[j] = 1;
                queue[t++] = j;
                if (run == 1) reach[j] = 1;
            }
        }
    }
    for (int j = 0; j < n; j++) npath[j] = 0.0;
    npath[r] = 1.0;
    for (int h = 1; h < t; h++) {   /* pass-2 queue: nondecreasing distance */
        int y = queue[h];
        if (!reach[y]) continue;
        double s = 0.0;
        for (int k = L->row[y]; k < L->row[y + 1]; k++) {
            int z = L->col[k];
            if ((z == r || reach[z]) && dist[z] + 1 == dist[y]) s += npath[z];
        }
        npath[y] = s;
    }
}

/* Allocate the APSP matrices and scratch, then run every root. */
static bool smiles__ring_local_apsp(SmilesRingLocal* L) {
    size_t n = (size_t)L->n;
    L->dist = (int*)SMILES_MALLOC(n * n * sizeof(int));
    L->pred = (int*)SMILES_MALLOC(n * n * sizeof(int));
    L->reach = (unsigned char*)SMILES_MALLOC(n * n);
    L->npath = (double*)SMILES_MALLOC(n * n * sizeof(double));
    L->queue = (int*)SMILES_MALLOC(n * sizeof(int));
    L->color = (unsigned char*)SMILES_MALLOC(n);
    L->mark = (int*)SMILES_CALLOC(n, sizeof(int));
    L->stack = (int*)SMILES_MALLOC(n * sizeof(int));
    L->cand = (int*)SMILES_MALLOC(n * sizeof(int));
    if (!L->dist || !L->pred || !L->reach || !L->npath || !L->queue || !L->color ||
        !L->mark || !L->stack || !L->cand) return false;
    L->stamp = 0;
    for (int r = 0; r < L->n; r++) {
        smiles__ring_bfs_root(L, r, L->dist + (size_t)r * n, L->pred + (size_t)r * n,
                              L->reach + (size_t)r * n, L->npath + (size_t)r * n,
                              L->queue, L->color);
    }
    return true;
}

/* P(r, y) and P(r, z) (predecessor paths) meet only at r. */
static bool smiles__ring_share_only_root(SmilesRingLocal* L, const int* pred, int r, int y, int z) {
    int s = ++L->stamp;
    for (int a = y;; a = pred[a]) { L->mark[a] = s; if (a == r) break; }
    for (int b = z; b != r; b = pred[b]) {
        if (L->mark[b] == s) return false;
    }
    return true;
}

static void smiles__ring_set_bit(uint64_t* bits, int e) {
    bits[e >> 6] |= (uint64_t)1 << (e & 63);
}

/* Edges of the predecessor path r -> v. */
static void smiles__ring_set_path(const SmilesRingLocal* L, const int* pred, int r, int v, uint64_t* bits) {
    while (v != r) {
        int p = pred[v];
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, v));
        v = p;
    }
}

/* Every edge of every DAG path r -> v (the family's U_r part). */
static void smiles__ring_dag_edges(SmilesRingLocal* L, const int* dist, const unsigned char* reach,
                                   int r, int v, uint64_t* bits) {
    int s = ++L->stamp, sp = 0;
    L->stack[sp++] = v;
    L->mark[v] = s;
    while (sp > 0) {
        int y = L->stack[--sp];
        if (y == r) continue;
        for (int k = L->row[y]; k < L->row[y + 1]; k++) {
            int z = L->col[k];
            if ((z == r || reach[z]) && dist[z] + 1 == dist[y]) {
                smiles__ring_set_bit(bits, L->eid[k]);
                if (L->mark[z] != s) { L->mark[z] = s; L->stack[sp++] = z; }
            }
        }
    }
}

/* A Vismara cycle family (local ids). x = -1 for odd families. */
typedef struct {
    int r, p, q, x, weight;
    int urf;      /* URF id inside the system; -1 if not relevant */
    double rc;    /* relevant cycles in the family (relevant families only) */
} SmilesRingFamily;

typedef struct {
    SmilesRingFamily* fam; int nfam, capfam;
    uint64_t* proto; int capproto;   /* nfam * words: prototype edge bitsets */
    uint64_t* uni;                   /* nfam * words: union of all family edges */
    int num_urfs;
    int* sssr; int nsssr;            /* chosen family indices (minimum basis) */
} SmilesRingSolution;

void smiles__ring_solution_free(SmilesRingSolution* S) {
    SMILES_FREE(S->fam); SMILES_FREE(S->proto); SMILES_FREE(S->uni); SMILES_FREE(S->sssr);
    memset(S, 0, sizeof(*S));
}

static bool smiles__ring_add_family(SmilesRingLocal* L, SmilesRingSolution* S,
                                    int r, int p, int q, int x) {
    bool ok = true;
    int W = L->words;
    SMILES_RING_RESERVE(S->fam, S->capfam, S->nfam + 1, ok);
    SMILES_RING_RESERVE(S->proto, S->capproto, (S->nfam + 1) * W, ok);
    if (!ok) return false;
    const int* pred = L->pred + (size_t)r * (size_t)L->n;
    const int* dist = L->dist + (size_t)r * (size_t)L->n;
    uint64_t* bits = S->proto + (size_t)S->nfam * (size_t)W;
    memset(bits, 0, (size_t)W * sizeof(uint64_t));
    smiles__ring_set_path(L, pred, r, p, bits);
    smiles__ring_set_path(L, pred, r, q, bits);
    SmilesRingFamily* f = &S->fam[S->nfam++];
    f->r = r; f->p = p; f->q = q; f->x = x; f->urf = -1; f->rc = 0.0;
    if (x < 0) {
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, q));
        f->weight = dist[p] + dist[q] + 1;
    } else {
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, x));
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, q, x));
        f->weight = dist[p] + dist[q] + 2;
    }
    return true;
}

/* Vismara (1997) families, following RingDecomposerLib's RDL_vismara. */
static bool smiles__ring_vismara(SmilesRingLocal* L, SmilesRingSolution* S) {
    size_t n = (size_t)L->n;
    for (int r = 0; r < L->n; r++) {
        const int* dist = L->dist + (size_t)r * n;
        const int* pred = L->pred + (size_t)r * n;
        const unsigned char* reach = L->reach + (size_t)r * n;
        for (int y = 0; y < L->n; y++) {
            if (!reach[y]) continue;
            int nc = 0;
            for (int k = L->row[y]; k < L->row[y + 1]; k++) {
                int z = L->col[k];
                if (!reach[z]) continue;
                if (dist[z] + 1 == dist[y]) {
                    L->cand[nc++] = z;
                } else if (dist[z] != dist[y] + 1 && L->pos[z] < L->pos[y] &&
                           smiles__ring_share_only_root(L, pred, r, y, z)) {
                    if (!smiles__ring_add_family(L, S, r, y, z, -1)) return false;
                }
            }
            for (int i = 0; i < nc; i++) {
                for (int j = i + 1; j < nc; j++) {
                    if (smiles__ring_share_only_root(L, pred, r, L->cand[i], L->cand[j]) &&
                        !smiles__ring_add_family(L, S, r, L->cand[i], L->cand[j], y)) return false;
                }
            }
        }
    }
    return true;
}

static int smiles__ring_cmp_weight(int a, int b, const void* ctx) {
    const SmilesRingFamily* f = (const SmilesRingFamily*)ctx;
    return (f[a].weight > f[b].weight) - (f[a].weight < f[b].weight);
}

static bool smiles__ring_is_zero(const uint64_t* v, int W) {
    for (int w = 0; w < W; w++) if (v[w]) return false;
    return true;
}

static int smiles__ring_low_bit(const uint64_t* v, int W) {
    for (int w = 0; w < W; w++) {
        if (v[w]) {
            int b = 0;
            uint64_t x = v[w];
            while (!(x & 1)) { x >>= 1; b++; }
            return w * 64 + b;
        }
    }
    return -1;
}

/* Reduce v by basis rows [a, b): rows have distinct pivots and row k is zero
 * at the pivots of all earlier rows, so the result is the canonical
 * representative of v modulo span(rows[a, b)) when a == 0. */
static void smiles__ring_reduce(uint64_t* v, const uint64_t* rows, const int* piv, int a, int b, int W) {
    for (int k = a; k < b; k++) {
        if ((v[piv[k] >> 6] >> (piv[k] & 63)) & 1) {
            const uint64_t* row = rows + (size_t)k * (size_t)W;
            for (int w = 0; w < W; w++) v[w] ^= row[w];
        }
    }
}

static int smiles__ring_uf_find(int* uf, int a) {
    while (uf[a] != a) { uf[a] = uf[uf[a]]; a = uf[a]; }
    return a;
}

/* SSSR candidate keys: sorted atom ranks, sorted edge rank pairs, sorted
 * global slots, compared in that order (all families have equal weight when
 * compared, so keys have equal length). */
typedef struct {
    const SmilesRingFamily* fam;
    const int* key;
    const int* key_off;
} SmilesRingKeyCtx;

static int smiles__ring_cmp_cand(int a, int b, const void* ctx) {
    const SmilesRingKeyCtx* c = (const SmilesRingKeyCtx*)ctx;
    if (c->fam[a].weight != c->fam[b].weight) return c->fam[a].weight < c->fam[b].weight ? -1 : 1;
    const int* ka = c->key + c->key_off[a];
    const int* kb = c->key + c->key_off[b];
    int len = 4 * c->fam[a].weight;
    for (int i = 0; i < len; i++) {
        if (ka[i] != kb[i]) return ka[i] < kb[i] ? -1 : 1;
    }
    return (a > b) - (a < b);
}

/**
 * Relevant cycle families, URFs and an SSSR for one ring system with nu >= 2.
 * Relevance and the URF relation follow RingDecomposerLib's
 * RDL_checkDependencies / RDL_checkEdges / RDL_findTransitiveClosure.
 * @return false on allocation failure or internal inconsistency
 * @complexity O(n (n + m)) BFS + O(F * nu * m / 64) elimination, F = families
 */
bool smiles__ring_solve(SmilesRingLocal* L, int nu, const int* rank, SmilesRingSolution* S) {
    memset(S, 0, sizeof(*S));
    int W = L->words, F = 0;
    uint64_t* basis = NULL; int* piv = NULL; uint64_t* red = NULL; int* relfam = NULL;
    uint64_t* tmpv = NULL; int* uf = NULL; int* pairs = NULL; int npairs = 0, cappairs = 0;
    int* idx = NULL; int* tmpi = NULL; int* key = NULL; int* key_off = NULL; int* urf_of = NULL;
    int* ktmp = NULL;   /* sort area for per-cycle keys (ring size <= m) */
    SmilesRingFamily* fam2 = NULL; uint64_t* proto2 = NULL;
    bool ok = smiles__ring_local_apsp(L) && smiles__ring_vismara(L, S);
    if (!ok) goto done;
    F = S->nfam;

    /* stable sort of families by weight */
    idx = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    tmpi = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    fam2 = (SmilesRingFamily*)SMILES_MALLOC(((size_t)F + 1) * sizeof(SmilesRingFamily));
    proto2 = (uint64_t*)SMILES_MALLOC(((size_t)F * (size_t)W + 1) * sizeof(uint64_t));
    if (!idx || !tmpi || !fam2 || !proto2) { ok = false; goto done; }
    for (int i = 0; i < F; i++) idx[i] = i;
    smiles__ring_sort(idx, tmpi, F, smiles__ring_cmp_weight, S->fam);
    for (int i = 0; i < F; i++) {
        fam2[i] = S->fam[idx[i]];
        memcpy(proto2 + (size_t)i * (size_t)W, S->proto + (size_t)idx[i] * (size_t)W,
               (size_t)W * sizeof(uint64_t));
    }
    SMILES_FREE(S->fam); S->fam = fam2; S->capfam = F; fam2 = NULL;
    SMILES_FREE(S->proto); S->proto = proto2; S->capproto = F * W; proto2 = NULL;

    /* relevance (B<) and URF condition (iii) candidates (B=) */
    basis = (uint64_t*)SMILES_MALLOC(((size_t)nu * (size_t)W + 1) * sizeof(uint64_t));
    piv = (int*)SMILES_MALLOC(((size_t)nu + 1) * sizeof(int));
    red = (uint64_t*)SMILES_MALLOC(((size_t)F * (size_t)W + 1) * sizeof(uint64_t));
    relfam = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    tmpv = (uint64_t*)SMILES_MALLOC(((size_t)W + 1) * sizeof(uint64_t));
    uf = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    S->uni = (uint64_t*)SMILES_CALLOC((size_t)F * (size_t)W + 1, sizeof(uint64_t));
    if (!basis || !piv || !red || !relfam || !tmpv || !uf || !S->uni) { ok = false; goto done; }
    int nrows = 0, nrel = 0;
    for (int g0 = 0, g1; g0 < F; g0 = g1) {
        g1 = g0;
        while (g1 < F && S->fam[g1].weight == S->fam[g0].weight) g1++;
        int smaller = nrows, rel0 = nrel;
        for (int i = g0; i < g1; i++) {
            uint64_t* v = red + (size_t)nrel * (size_t)W;
            memcpy(v, S->proto + (size_t)i * (size_t)W, (size_t)W * sizeof(uint64_t));
            smiles__ring_reduce(v, basis, piv, 0, smaller, W);
            if (smiles__ring_is_zero(v, W)) continue;          /* not relevant */
            S->fam[i].urf = 0;                                  /* relevant (id set below) */
            uf[i] = i;
            relfam[nrel++] = i;
            memcpy(tmpv, v, (size_t)W * sizeof(uint64_t));
            smiles__ring_reduce(tmpv, basis, piv, smaller, nrows, W);
            if (smiles__ring_is_zero(tmpv, W)) {
                for (int k = rel0; k < nrel - 1; k++) {
                    if (memcmp(v, red + (size_t)k * (size_t)W, (size_t)W * sizeof(uint64_t)) == 0) {
                        SMILES_RING_RESERVE(pairs, cappairs, npairs * 2 + 2, ok);
                        if (!ok) goto done;
                        pairs[2 * npairs] = i;
                        pairs[2 * npairs + 1] = relfam[k];
                        npairs++;
                    }
                }
            } else {
                if (nrows >= nu) { ok = false; goto done; }   /* impossible for a valid system */
                memcpy(basis + (size_t)nrows * (size_t)W, tmpv, (size_t)W * sizeof(uint64_t));
                piv[nrows] = smiles__ring_low_bit(tmpv, W);
                nrows++;
            }
        }
    }
    if (nrows != nu) { ok = false; goto done; }

    /* family edge unions, cycle counts */
    for (int i = 0; i < F; i++) {
        SmilesRingFamily* f = &S->fam[i];
        if (f->urf < 0) continue;
        const int* dist = L->dist + (size_t)f->r * (size_t)L->n;
        const unsigned char* reach = L->reach + (size_t)f->r * (size_t)L->n;
        const double* np = L->npath + (size_t)f->r * (size_t)L->n;
        uint64_t* u = S->uni + (size_t)i * (size_t)W;
        smiles__ring_dag_edges(L, dist, reach, f->r, f->p, u);
        smiles__ring_dag_edges(L, dist, reach, f->r, f->q, u);
        if (f->x < 0) {
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->p, f->q));
        } else {
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->p, f->x));
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->q, f->x));
        }
        f->rc = np[f->p] * np[f->q];
    }

    /* URF condition (ii): shared edge on the family edge unions */
    for (int k = 0; k < npairs; k++) {
        int a = pairs[2 * k], b = pairs[2 * k + 1];
        const uint64_t* ua = S->uni + (size_t)a * (size_t)W;
        const uint64_t* ub = S->uni + (size_t)b * (size_t)W;
        bool shared = false;
        for (int w = 0; w < W && !shared; w++) shared = (ua[w] & ub[w]) != 0;
        if (shared) {
            int ra = smiles__ring_uf_find(uf, a), rb = smiles__ring_uf_find(uf, b);
            if (ra != rb) { if (ra < rb) uf[rb] = ra; else uf[ra] = rb; }
        }
    }
    urf_of = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    if (!urf_of) { ok = false; goto done; }
    for (int i = 0; i < F; i++) urf_of[i] = -1;
    S->num_urfs = 0;
    for (int i = 0; i < F; i++) {
        if (S->fam[i].urf < 0) continue;
        int root = smiles__ring_uf_find(uf, i);
        if (urf_of[root] < 0) urf_of[root] = S->num_urfs++;
        S->fam[i].urf = urf_of[root];
    }

    /* SSSR: greedy over relevant prototypes in canonical order */
    {
        int nc = 0, total = 0;
        for (int i = 0; i < F; i++) if (S->fam[i].urf >= 0) { idx[nc++] = i; total += 4 * S->fam[i].weight; }
        key = (int*)SMILES_MALLOC(((size_t)total + 1) * sizeof(int));
        key_off = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
        ktmp = (int*)SMILES_MALLOC((2 * (size_t)L->m + 2) * sizeof(int));
        S->sssr = (int*)SMILES_MALLOC(((size_t)nu + 1) * sizeof(int));
        if (!key || !key_off || !ktmp || !S->sssr) { ok = false; goto done; }
        int off = 0;
        for (int c = 0; c < nc; c++) {
            int i = idx[c], w = S->fam[i].weight, na = 0, ne = 0;
            int* kk = key + off;
            int* atoms = kk;                 /* w ranks */
            int* epairs = kk + w;            /* 2w ints */
            int* slots = kk + 3 * w;         /* w slots */
            const uint64_t* bits = S->proto + (size_t)i * (size_t)W;
            int s = ++L->stamp;
            for (int e = 0; e < L->m; e++) {
                if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
                int a = L->eu[e], b = L->ev[e];
                int ra = rank ? rank[L->gv[a]] : 0, rb = rank ? rank[L->gv[b]] : 0;
                if (L->mark[a] != s) { L->mark[a] = s; atoms[na++] = ra; }
                if (L->mark[b] != s) { L->mark[b] = s; atoms[na++] = rb; }
                epairs[2 * ne] = ra < rb ? ra : rb;
                epairs[2 * ne + 1] = ra < rb ? rb : ra;
                slots[ne] = L->ge[e];
                ne++;
            }
            smiles__ring_sort(atoms, ktmp, na, smiles__ring_cmp_int, NULL);
            /* sort edge pairs lexicographically: insertion sort on pairs */
            for (int a = 1; a < ne; a++) {
                int x0 = epairs[2 * a], x1 = epairs[2 * a + 1], b = a;
                while (b > 0 && (epairs[2 * (b - 1)] > x0 ||
                                 (epairs[2 * (b - 1)] == x0 && epairs[2 * (b - 1) + 1] > x1))) {
                    epairs[2 * b] = epairs[2 * (b - 1)];
                    epairs[2 * b + 1] = epairs[2 * (b - 1) + 1];
                    b--;
                }
                epairs[2 * b] = x0; epairs[2 * b + 1] = x1;
            }
            smiles__ring_sort(slots, ktmp, ne, smiles__ring_cmp_int, NULL);
            key_off[i] = off;
            off += 4 * w;
        }
        SmilesRingKeyCtx kc = { S->fam, key, key_off };
        smiles__ring_sort(idx, tmpi, nc, smiles__ring_cmp_cand, &kc);
        int rows2 = 0;
        for (int c = 0; c < nc && rows2 < nu; c++) {
            int i = idx[c];
            memcpy(tmpv, S->proto + (size_t)i * (size_t)W, (size_t)W * sizeof(uint64_t));
            /* `basis`/`piv` are reused as the fresh SSSR basis (rows2 starts at 0) */
            smiles__ring_reduce(tmpv, basis, piv, 0, rows2, W);
            if (smiles__ring_is_zero(tmpv, W)) continue;
            memcpy(basis + (size_t)rows2 * (size_t)W, tmpv, (size_t)W * sizeof(uint64_t));
            piv[rows2] = smiles__ring_low_bit(tmpv, W);
            rows2++;
            S->sssr[S->nsssr++] = i;
        }
        if (S->nsssr != nu) ok = false;
    }

done:
    SMILES_FREE(basis); SMILES_FREE(piv); SMILES_FREE(red); SMILES_FREE(relfam);
    SMILES_FREE(tmpv); SMILES_FREE(uf); SMILES_FREE(pairs); SMILES_FREE(idx);
    SMILES_FREE(tmpi); SMILES_FREE(key); SMILES_FREE(key_off); SMILES_FREE(urf_of);
    SMILES_FREE(ktmp);
    SMILES_FREE(fam2); SMILES_FREE(proto2);
    if (!ok) smiles__ring_solution_free(S);
    return ok;
}

/* Ordered cycle from an edge bitset: start at the smallest local id (local ids
 * are canonical), continue to its smaller cycle neighbour. nb1/nb2: [n] scratch. */
void smiles__ring_cycle_order(const SmilesRingLocal* L, const uint64_t* bits,
                              int* out_local, int* nb1, int* nb2) {
    int start = -1, len = 0;
    for (int v = 0; v < L->n; v++) { nb1[v] = -1; nb2[v] = -1; }
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        int a = L->eu[e], b = L->ev[e];
        if (nb1[a] < 0) nb1[a] = b; else nb2[a] = b;
        if (nb1[b] < 0) nb1[b] = a; else nb2[b] = a;
        if (start < 0 || a < start) start = a;
        if (b < start) start = b;
    }
    int prev = -1, cur = start;
    do {
        out_local[len++] = cur;
        int next;
        if (prev < 0) next = nb1[cur] < nb2[cur] ? nb1[cur] : nb2[cur];
        else next = (nb1[cur] == prev) ? nb2[cur] : nb1[cur];
        prev = cur;
        cur = next;
    } while (cur != start);
}

/* ===== RING PERCEPTION: assembly ===== */

/* Dynamic arrays used while assembling the result. */
typedef struct { int* a; int n, cap; } SmilesRingIVec;
typedef struct { double* a; int n, cap; } SmilesRingDVec;

static bool smiles__ring_ipush(SmilesRingIVec* v, int x) {
    bool ok = true;
    SMILES_RING_RESERVE(v->a, v->cap, v->n + 1, ok);
    if (ok) v->a[v->n++] = x;
    return ok;
}

static bool smiles__ring_dpush(SmilesRingDVec* v, double x) {
    bool ok = true;
    SMILES_RING_RESERVE(v->a, v->cap, v->n + 1, ok);
    if (ok) v->a[v->n++] = x;
    return ok;
}

typedef struct {
    SmilesRingIVec sssr_size, sssr_atoms;
    SmilesRingIVec urf_size, urf_atom_ptr, urf_atoms, urf_bond_ptr, urf_bonds;
    SmilesRingDVec urf_rc;
    SmilesRingIVec rcf_urf, rcf_desc;
    SmilesRingIVec sys_ptr, sys_edges;
    int* atom_min;   /* [n] */
    int* edge_min;   /* [num_edges] */
    int* twin;
    int* scratch;    /* [3n + 4m + 4]: cycle walk (3n) or URF atoms + sort area (4m) */
} SmilesRingBuild;

static void smiles__ring_build_free(SmilesRingBuild* B) {
    SmilesRingIVec* iv[] = { &B->sssr_size, &B->sssr_atoms, &B->urf_size, &B->urf_atom_ptr,
                             &B->urf_atoms, &B->urf_bond_ptr, &B->urf_bonds, &B->rcf_urf,
                             &B->rcf_desc, &B->sys_ptr, &B->sys_edges };
    for (size_t i = 0; i < sizeof(iv) / sizeof(iv[0]); i++) SMILES_FREE(iv[i]->a);
    SMILES_FREE(B->urf_rc.a);
    SMILES_FREE(B->atom_min); SMILES_FREE(B->edge_min); SMILES_FREE(B->twin); SMILES_FREE(B->scratch);
    memset(B, 0, sizeof(*B));
}

static void smiles__ring_min(int* slot, int w) {
    if (*slot == 0 || w < *slot) *slot = w;
}

/* Append one URF given its edge bitset (local), size and cycle count. */
static bool smiles__ring_emit_urf(SmilesRingBuild* B, const SmilesGraph* g, const SmilesRingLocal* L,
                                  const uint64_t* bits, int size, double rc) {
    int* tmp = B->scratch;            /* 2 * edges endpoints + equal sort area */
    int na = 0, start_b = B->urf_bonds.n;
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        if (!smiles__ring_ipush(&B->urf_bonds, L->ge[e])) return false;
        tmp[na++] = L->gv[L->eu[e]];
        tmp[na++] = L->gv[L->ev[e]];
    }
    int nb = B->urf_bonds.n - start_b;
    smiles__ring_sort(B->urf_bonds.a + start_b, tmp + na, nb, smiles__ring_cmp_int, NULL);
    smiles__ring_sort(tmp, tmp + na, na, smiles__ring_cmp_int, NULL);
    for (int i = 0; i < na; i++) {
        if (i == 0 || tmp[i] != tmp[i - 1]) {
            if (!smiles__ring_ipush(&B->urf_atoms, tmp[i])) return false;
        }
    }
    (void)g;
    return smiles__ring_ipush(&B->urf_size, size) &&
           smiles__ring_ipush(&B->urf_atom_ptr, B->urf_atoms.n) &&
           smiles__ring_ipush(&B->urf_bond_ptr, B->urf_bonds.n) &&
           smiles__ring_dpush(&B->urf_rc, rc);
}

static bool smiles__ring_emit_sssr(SmilesRingBuild* B, const SmilesRingLocal* L, const uint64_t* bits, int size) {
    int* order = B->scratch;          /* n */
    int* nb1 = B->scratch + L->n;     /* n */
    int* nb2 = B->scratch + 2 * L->n; /* n */
    smiles__ring_cycle_order(L, bits, order, nb1, nb2);
    if (!smiles__ring_ipush(&B->sssr_size, size)) return false;
    for (int i = 0; i < size; i++) {
        if (!smiles__ring_ipush(&B->sssr_atoms, L->gv[order[i]])) return false;
    }
    return true;
}

static bool smiles__ring_emit_family(SmilesRingBuild* B, int sys, int urf, int r, int p, int q, int x, int w) {
    return smiles__ring_ipush(&B->rcf_urf, urf) && smiles__ring_ipush(&B->rcf_desc, sys) &&
           smiles__ring_ipush(&B->rcf_desc, r) && smiles__ring_ipush(&B->rcf_desc, p) &&
           smiles__ring_ipush(&B->rcf_desc, q) && smiles__ring_ipush(&B->rcf_desc, x) &&
           smiles__ring_ipush(&B->rcf_desc, w);
}

/* Update smallest-ring tables from a local edge bitset of cycles of size w. */
static void smiles__ring_mark_min(SmilesRingBuild* B, const SmilesRingLocal* L, const uint64_t* bits, int w) {
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        int slot = L->ge[e];
        smiles__ring_min(&B->edge_min[slot], w);
        smiles__ring_min(&B->edge_min[B->twin[slot]], w);
        smiles__ring_min(&B->atom_min[L->gv[L->eu[e]]], w);
        smiles__ring_min(&B->atom_min[L->gv[L->ev[e]]], w);
    }
}

/* Pack the builders into one SmilesRingInfo block plus the SSSR arrays. */
static bool smiles__ring_pack(SmilesGraph* graph, SmilesRingBuild* B, int num_systems, const int* rank) {
    int n = graph->num_atoms, E2 = graph->num_edges;
    int U = B->urf_size.n, A = B->urf_atoms.n, Bn = B->urf_bonds.n, F = B->rcf_urf.n;
    int S = num_systems, SE = B->sys_edges.n, R = B->sssr_size.n;
    size_t off = sizeof(SmilesRingInfo);
    off = (off + sizeof(double) - 1) / sizeof(double) * sizeof(double);
    size_t dbl_off = off;
    off += (size_t)U * sizeof(double);
    size_t nints = (size_t)U + (size_t)(U + 1) + (size_t)A + (size_t)(U + 1) + (size_t)Bn +
                   (size_t)(n + 1) + (size_t)A + (size_t)n + (size_t)E2 + (size_t)F +
                   6 * (size_t)F + (size_t)(S + 1) + (size_t)SE + (rank ? (size_t)n : 0);
    char* block = (char*)SMILES_MALLOC(off + nints * sizeof(int));
    int* ring_sizes = (int*)SMILES_MALLOC(((size_t)R + 1) * sizeof(int));
    int** ring_atoms = (int**)SMILES_MALLOC(((size_t)R + 1) * sizeof(int*));
    int* pool = (int*)SMILES_MALLOC(((size_t)B->sssr_atoms.n + 1) * sizeof(int));
    if (!block || !ring_sizes || !ring_atoms || !pool) {
        SMILES_FREE(block); SMILES_FREE(ring_sizes); SMILES_FREE(ring_atoms); SMILES_FREE(pool);
        return false;
    }
    SmilesRingInfo* ri = (SmilesRingInfo*)block;
    memset(ri, 0, sizeof(*ri));
    ri->urf_rc_count = (double*)(block + dbl_off);
    int* p = (int*)(block + off);
#define SMILES_RING_TAKE(field, count) do { ri->field = p; p += (count); } while (0)
    SMILES_RING_TAKE(urf_size, U);
    SMILES_RING_TAKE(urf_atom_ptr, U + 1);
    SMILES_RING_TAKE(urf_atoms, A);
    SMILES_RING_TAKE(urf_bond_ptr, U + 1);
    SMILES_RING_TAKE(urf_bonds, Bn);
    SMILES_RING_TAKE(atom_urf_ptr, n + 1);
    SMILES_RING_TAKE(atom_urfs, A);
    SMILES_RING_TAKE(atom_min_ring, n);
    SMILES_RING_TAKE(edge_min_ring, E2);
    SMILES_RING_TAKE(rcf_urf, F);
    SMILES_RING_TAKE(rcf_desc, 6 * F);
    SMILES_RING_TAKE(sys_edge_ptr, S + 1);
    SMILES_RING_TAKE(sys_edges, SE);
    if (rank) SMILES_RING_TAKE(atom_rank, n);
#undef SMILES_RING_TAKE
    ri->num_urfs = U;
    ri->num_rcfs = F;
    ri->num_systems = S;
    if (U) {
        memcpy(ri->urf_size, B->urf_size.a, (size_t)U * sizeof(int));
        memcpy(ri->urf_rc_count, B->urf_rc.a, (size_t)U * sizeof(double));
    }
    memcpy(ri->urf_atom_ptr, B->urf_atom_ptr.a, (size_t)(U + 1) * sizeof(int));
    memcpy(ri->urf_bond_ptr, B->urf_bond_ptr.a, (size_t)(U + 1) * sizeof(int));
    if (A) memcpy(ri->urf_atoms, B->urf_atoms.a, (size_t)A * sizeof(int));
    if (Bn) memcpy(ri->urf_bonds, B->urf_bonds.a, (size_t)Bn * sizeof(int));
    memcpy(ri->atom_min_ring, B->atom_min, (size_t)n * sizeof(int));
    memcpy(ri->edge_min_ring, B->edge_min, (size_t)E2 * sizeof(int));
    if (F) {
        memcpy(ri->rcf_urf, B->rcf_urf.a, (size_t)F * sizeof(int));
        memcpy(ri->rcf_desc, B->rcf_desc.a, (size_t)(6 * F) * sizeof(int));
    }
    memcpy(ri->sys_edge_ptr, B->sys_ptr.a, (size_t)(S + 1) * sizeof(int));
    if (SE) memcpy(ri->sys_edges, B->sys_edges.a, (size_t)SE * sizeof(int));
    if (rank) memcpy(ri->atom_rank, rank, (size_t)n * sizeof(int));
    /* inverse CSR atom -> URFs (URF ids ascending by construction) */
    for (int i = 0; i <= n; i++) ri->atom_urf_ptr[i] = 0;
    for (int k = 0; k < A; k++) ri->atom_urf_ptr[ri->urf_atoms[k] + 1]++;
    for (int i = 0; i < n; i++) ri->atom_urf_ptr[i + 1] += ri->atom_urf_ptr[i];
    {
        int* fillp = B->scratch;   /* n ints */
        for (int i = 0; i < n; i++) fillp[i] = ri->atom_urf_ptr[i];
        for (int u = 0; u < U; u++) {
            for (int k = ri->urf_atom_ptr[u]; k < ri->urf_atom_ptr[u + 1]; k++) {
                ri->atom_urfs[fillp[ri->urf_atoms[k]]++] = u;
            }
        }
    }
    int at = 0;
    for (int r = 0; r < R; r++) {
        ring_sizes[r] = B->sssr_size.a[r];
        ring_atoms[r] = pool + at;
        memcpy(pool + at, B->sssr_atoms.a + at, (size_t)ring_sizes[r] * sizeof(int));
        at += ring_sizes[r];
    }
    graph->ring_info = ri;
    graph->ring_count = R;
    graph->ring_sizes = ring_sizes;
    graph->ring_atoms = ring_atoms;
    graph->ring_pool = pool;
    return true;
}

/**
 * @brief Ring perception: SSSR, relevant cycles and Unique Ring Families
 * @complexity O(V + E) for acyclic graphs; per ring system with nu >= 2,
 *             O(n (n + m)) shortest paths + O(F nu m / 64) elimination
 */
bool smiles_detect_rings(SmilesGraph* graph) {
    if (!graph) return false;
    smiles__ring_clear(graph);
    int n = graph->num_atoms;
    if (n == 0) return false;
    if (!smiles__ring_is_simple(graph)) return false;
    int m = graph->num_edges / 2;
    if (m < n) {   /* only then can the graph be a forest */
        int c = smiles__ring_components(graph);
        if (c < 0) return false;
        if (m - n + c <= 0) return true;
    }
    SmilesRingBuild B;
    memset(&B, 0, sizeof(B));
    SmilesRingSystems sys = { 0, NULL, NULL };
    int* rank = NULL;
    int* loc = NULL;
    int* sys_nu = NULL;
    bool ok = true;
    B.twin = (int*)SMILES_MALLOC(((size_t)graph->num_edges + 1) * sizeof(int));
    B.atom_min = (int*)SMILES_CALLOC((size_t)n + 1, sizeof(int));
    B.edge_min = (int*)SMILES_CALLOC((size_t)graph->num_edges + 1, sizeof(int));
    B.scratch = (int*)SMILES_MALLOC((3 * (size_t)n + 4 * (size_t)m + 4) * sizeof(int));
    loc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!B.twin || !B.atom_min || !B.edge_min || !B.scratch || !loc) { ok = false; goto out; }
    for (int i = 0; i < n; i++) loc[i] = -1;
    smiles__ring_twins(graph, B.twin);
    if (!smiles__ring_decompose(graph, B.twin, &sys)) { ok = false; goto out; }

    /* nu per system; WL ranks only if some system has nu >= 2 */
    sys_nu = (int*)SMILES_MALLOC(((size_t)sys.num_systems + 1) * sizeof(int));
    if (!sys_nu) { ok = false; goto out; }
    int wl_rounds = 0;   /* largest vertex count among systems with nu >= 2 */
    for (int s = 0; s < sys.num_systems; s++) {
        int nv = 0;
        for (int k = sys.edge_ptr[s]; k < sys.edge_ptr[s + 1]; k++) {
            int e = sys.edges[k];
            int ends[2] = { smiles__ring_slot_src(graph, e), graph->col_indices[e] };
            for (int t = 0; t < 2; t++) {
                if (loc[ends[t]] == -1) { loc[ends[t]] = s; B.scratch[nv++] = ends[t]; }
            }
        }
        for (int i = 0; i < nv; i++) loc[B.scratch[i]] = -1;
        sys_nu[s] = (sys.edge_ptr[s + 1] - sys.edge_ptr[s]) - nv + 1;
        if (sys_nu[s] >= 2 && nv > wl_rounds) wl_rounds = nv;
    }
    if (wl_rounds > 0) {
        rank = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
        if (!rank || !smiles__ring_wl_ranks(graph, wl_rounds, rank)) { ok = false; goto out; }
    }
    ok = smiles__ring_ipush(&B.sys_ptr, 0) && smiles__ring_ipush(&B.urf_atom_ptr, 0) &&
         smiles__ring_ipush(&B.urf_bond_ptr, 0);
    for (int s = 0; ok && s < sys.num_systems; s++) {
        int ms = sys.edge_ptr[s + 1] - sys.edge_ptr[s];
        for (int k = sys.edge_ptr[s]; ok && k < sys.edge_ptr[s + 1]; k++) ok = smiles__ring_ipush(&B.sys_edges, sys.edges[k]);
        ok = ok && smiles__ring_ipush(&B.sys_ptr, B.sys_edges.n);
        if (!ok) break;
        SmilesRingLocal L;
        if (!smiles__ring_local_build(graph, sys.edges + sys.edge_ptr[s], ms, rank, loc, &L)) { ok = false; break; }
        if (sys_nu[s] == 1) {
            uint64_t* all = (uint64_t*)SMILES_CALLOC((size_t)L.words + 1, sizeof(uint64_t));
            if (!all) { smiles__ring_local_free(&L); ok = false; break; }
            for (int e = 0; e < L.m; e++) smiles__ring_set_bit(all, e);
            int urf_id = B.urf_size.n;
            ok = smiles__ring_emit_urf(&B, graph, &L, all, ms, 1.0) &&
                 smiles__ring_emit_family(&B, s, urf_id, -1, -1, -1, -2, ms) &&
                 smiles__ring_emit_sssr(&B, &L, all, ms);
            if (ok) smiles__ring_mark_min(&B, &L, all, ms);
            SMILES_FREE(all);
        } else {
            SmilesRingSolution S;
            if (!smiles__ring_solve(&L, sys_nu[s], rank, &S)) { smiles__ring_local_free(&L); ok = false; break; }
            int base = B.urf_size.n, W = L.words;
            uint64_t* acc = (uint64_t*)SMILES_MALLOC(((size_t)W + 1) * sizeof(uint64_t));
            ok = (acc != NULL);
            for (int u = 0; ok && u < S.num_urfs; u++) {
                memset(acc, 0, (size_t)W * sizeof(uint64_t));
                int size = 0;
                double rc = 0.0;
                for (int f = 0; f < S.nfam; f++) {
                    if (S.fam[f].urf != u) continue;
                    const uint64_t* uni = S.uni + (size_t)f * (size_t)W;
                    for (int w = 0; w < W; w++) acc[w] |= uni[w];
                    size = S.fam[f].weight;
                    rc += S.fam[f].rc;
                    smiles__ring_mark_min(&B, &L, uni, size);
                    ok = smiles__ring_emit_family(&B, s, base + u, L.gv[S.fam[f].r], L.gv[S.fam[f].p],
                                                  L.gv[S.fam[f].q], S.fam[f].x >= 0 ? L.gv[S.fam[f].x] : -1, size);
                    if (!ok) break;
                }
                ok = ok && smiles__ring_emit_urf(&B, graph, &L, acc, size, rc);
            }
            for (int j = 0; ok && j < S.nsssr; j++) {
                int f = S.sssr[j];
                ok = smiles__ring_emit_sssr(&B, &L, S.proto + (size_t)f * (size_t)W, S.fam[f].weight);
            }
            SMILES_FREE(acc);
            smiles__ring_solution_free(&S);
        }
        smiles__ring_local_free(&L);
    }
    if (ok) ok = smiles__ring_pack(graph, &B, sys.num_systems, rank);
out:
    smiles__ring_build_free(&B);
    smiles__ring_systems_free(&sys);
    SMILES_FREE(rank);
    SMILES_FREE(loc);
    SMILES_FREE(sys_nu);
    if (!ok) smiles__ring_clear(graph);
    return ok;
}

/* Lazy iterator over the shortest paths r -> v of the restricted DAG
 * {z -> y : (z == r or reach[z]), dist[z] + 1 == dist[y]}, walked backwards
 * from v by an explicit-stack DFS. Each completed path is left in cur[0..len)
 * (cur[0] = r, cur[len - 1] = v). Depth <= len, so sv/sk/cur need n ints. */
typedef struct {
    const SmilesRingLocal* L;
    const int* dist;
    const unsigned char* reach;
    int r, len, sp;
    int* sv; int* sk; int* cur;
} SmilesRingPathIter;

static void smiles__ring_path_begin(SmilesRingPathIter* it, int v) {
    it->len = it->dist[v] + 1;
    it->sp = 1;
    it->sv[0] = v; it->sk[0] = it->L->row[v]; it->cur[it->len - 1] = v;
}

/* Advance to the next path; false when exhausted. O(len * degree) amortised. */
static bool smiles__ring_path_next(SmilesRingPathIter* it) {
    const SmilesRingLocal* L = it->L;
    while (it->sp > 0) {
        int y = it->sv[it->sp - 1];
        if (y == it->r) { it->sp--; return true; }   /* cur stays valid until the next call */
        int k = it->sk[it->sp - 1], found = -1;
        while (k < L->row[y + 1]) {
            int z = L->col[k++];
            if ((z == it->r || it->reach[z]) && it->dist[z] + 1 == it->dist[y]) { found = z; break; }
        }
        it->sk[it->sp - 1] = k;
        if (found < 0) { it->sp--; continue; }
        it->sv[it->sp] = found; it->sk[it->sp] = L->row[found];
        it->cur[it->len - 1 - it->sp] = found;
        it->sp++;
    }
    return false;
}

int smiles_urf_enumerate_cycles(const SmilesGraph* graph, int urf, int max_cycles,
                                SmilesCycleCallback callback, void* ctx) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri || max_cycles < 0 || !callback) return -2;
    int n = graph->num_atoms, delivered = 0, result = 0;
    int* loc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* atoms = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!loc || !atoms) { SMILES_FREE(loc); SMILES_FREE(atoms); return -2; }
    for (int i = 0; i < n; i++) loc[i] = -1;
    for (int f = 0; f < ri->num_rcfs && result == 0; f++) {
        if (ri->rcf_urf[f] != urf) continue;
        const int* d = ri->rcf_desc + 6 * f;   /* sys, r, p, q, x, length */
        int sys = d[0], w = d[5];
        SmilesRingLocal L;
        if (!smiles__ring_local_build(graph, ri->sys_edges + ri->sys_edge_ptr[sys],
                                      ri->sys_edge_ptr[sys + 1] - ri->sys_edge_ptr[sys],
                                      ri->atom_rank, loc, &L)) { result = -2; break; }
        if (d[4] == -2) {   /* single-cycle system */
            uint64_t* all = (uint64_t*)SMILES_CALLOC((size_t)L.words + 1, sizeof(uint64_t));
            int* order = (int*)SMILES_MALLOC(3 * ((size_t)L.n + 1) * sizeof(int));
            if (!all || !order) { result = -2; }
            else if (delivered == max_cycles) { result = -1; }
            else {
                for (int e = 0; e < L.m; e++) smiles__ring_set_bit(all, e);
                smiles__ring_cycle_order(&L, all, order, order + L.n, order + 2 * L.n);
                for (int i = 0; i < w; i++) atoms[i] = L.gv[order[i]];
                delivered++;
                if (!callback(atoms, w, ctx)) result = -1;
            }
            SMILES_FREE(all); SMILES_FREE(order);
            smiles__ring_local_free(&L);
            continue;
        }
        int r = -1, p = -1, q = -1, x = -1;
        for (int i = 0; i < L.n; i++) {
            if (L.gv[i] == d[1]) r = i;
            if (L.gv[i] == d[2]) p = i;
            if (L.gv[i] == d[3]) q = i;
            if (d[4] >= 0 && L.gv[i] == d[4]) x = i;
        }
        size_t ln = (size_t)L.n;
        int* dist = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        int* pred = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        unsigned char* reach = (unsigned char*)SMILES_MALLOC(ln + 1);
        double* np = (double*)SMILES_MALLOC((ln + 1) * sizeof(double));
        int* queue = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        unsigned char* color = (unsigned char*)SMILES_MALLOC(ln + 1);
        int* scratch = (int*)SMILES_MALLOC(6 * (ln + 1) * sizeof(int));   /* two iterators */
        unsigned char* mark = (unsigned char*)SMILES_CALLOC(ln + 1, 1);
        if (!dist || !pred || !reach || !np || !queue || !color || !scratch || !mark) result = -2;
        if (result == 0) {
            smiles__ring_bfs_root(&L, r, dist, pred, reach, np, queue, color);
            SmilesRingPathIter P = { &L, dist, reach, r, 0, 0, scratch, scratch + (ln + 1),
                                     scratch + 2 * (ln + 1) };
            SmilesRingPathIter Q = { &L, dist, reach, r, 0, 0, scratch + 3 * (ln + 1),
                                     scratch + 4 * (ln + 1), scratch + 5 * (ln + 1) };
            smiles__ring_path_begin(&P, p);
            while (result == 0 && smiles__ring_path_next(&P)) {
                for (int i = 1; i < P.len; i++) mark[P.cur[i]] = 1;
                smiles__ring_path_begin(&Q, q);
                while (result == 0 && smiles__ring_path_next(&Q)) {
                    /* Defensive: for a relevant family (Vismara 1997) every pair of
                     * DAG paths r->p, r->q is internally disjoint and avoids x, so
                     * this skip is unreachable; kept so a malformed descriptor can
                     * never yield a non-simple cycle. */
                    bool simple = !(x >= 0 && mark[x]);
                    for (int i = 1; i < Q.len && simple; i++) if (mark[Q.cur[i]]) simple = false;
                    if (!simple) continue;
                    /* another cycle exists: only now is reaching the cap a truncation */
                    if (delivered == max_cycles) { result = -1; break; }
                    int k = 0;
                    for (int i = 0; i < P.len; i++) atoms[k++] = L.gv[P.cur[i]];
                    if (x >= 0) atoms[k++] = L.gv[x];
                    for (int i = Q.len - 1; i >= 1; i--) atoms[k++] = L.gv[Q.cur[i]];
                    delivered++;
                    if (!callback(atoms, k, ctx)) result = -1;
                }
                for (int i = 1; i < P.len; i++) mark[P.cur[i]] = 0;
            }
        }
        SMILES_FREE(dist); SMILES_FREE(pred); SMILES_FREE(reach); SMILES_FREE(np);
        SMILES_FREE(queue); SMILES_FREE(color); SMILES_FREE(scratch); SMILES_FREE(mark);
        smiles__ring_local_free(&L);
    }
    SMILES_FREE(loc);
    SMILES_FREE(atoms);
    return result == 0 ? delivered : result;
}

/* ===== AROMATICITY DETECTION (Hückel Rule) ===== */

/* Candidate rings for Hückel: relevant cycles up to this size (is_ring_aromatic
 * rejects larger rings, so enumerating them would be wasted work). */
#define SMILES_AROMATIC_MAX_RING 8
#ifndef SMILES_AROMATIC_CYCLE_CAP
#define SMILES_AROMATIC_CYCLE_CAP 1000
#endif

/**
 * @brief Count π electrons contributed by an atom in a ring (context-aware)
 * @note Improved Hückel rule implementation with ring size consideration
 *       - C (aromatic): 1 π electron
 *       - N in 6-membered ring (pyridine): 1 π electron (sp²)
 *       - N in 5-membered ring (pyrrole): 2 π electrons (lone pair in p orbital)
 *       - O, S: 2 π electrons (lone pair)
 *       - Charged atoms: special cases
 * @param atom The atom to analyze
 * @param ring_size Size of the ring containing this atom (for context)
 */
static int count_pi_electrons_in_ring(const SmilesAtom* atom, int ring_size) {
    switch (atom->type) {
        case SMILES_ATOM_C:
            /* Carbon in aromatic ring: 1 π electron */
            return 1;

        case SMILES_ATOM_N:
            if (atom->charge == 1) {
                /* Pyridinium: no lone pair, 1 π electron */
                return 1;
            }
            /* Context-dependent:
             * - 6-membered ring (pyridine): N lone pair NOT in π system → 1 π
             * - 5-membered ring (pyrrole): N lone pair IN π system → 2 π
             * Heuristic: rings of size 5 or 7 use lone pair, size 6 doesn't */
            if (ring_size == 5 || ring_size == 7) {
                return 2;  /* Pyrrole-like: lone pair participates */
            }
            return 1;  /* Pyridine-like: lone pair doesn't participate */

        case SMILES_ATOM_O:
        case SMILES_ATOM_S:
        case SMILES_ATOM_Se:
        case SMILES_ATOM_Te:
            /* If cationic (+), isoelectronic with Nitrogen (Group 15) */
            if (atom->charge == 1) {
                /* Behaves like Nitrogen:
                 * - 6-ring (pyrylium/thiopyrylium): 1 π electron (like pyridine)
                 * - 5-ring (isoxazolium): 2 π electrons (like pyrrole) - though less common
                 */
                if (ring_size == 5 || ring_size == 7) {
                    return 2;
                }
                return 1;
            }
            /* Neutral: contributes lone pair = 2 π electrons (furan/thiophene like) */
            return 2;

        case SMILES_ATOM_B:
            /* Boron: 
             * - Anionic [B-] is isoelectronic with Carbon (1e-) or Nitrogen (2e- in 5-ring)
             * - Neutral B has empty p-orbital but participates in delocalization.
             * To support 'c1bcccc1' as aromatic, we treat B like C/N in terms of pi contribution. */
            if (ring_size == 5 || ring_size == 7) {
                return (atom->charge == -1) ? 2 : 1; 
            }
            return 1;

        case SMILES_ATOM_P:
            /* Phosphorus: similar to nitrogen, context-dependent */
            if (ring_size == 5 || ring_size == 7) {
                return 2;
            }
            return 1;

        default:
            return 0;
    }
}



/* Type of the bond a-b, or SMILES_BOND_UNDEFINED if a and b are not adjacent. */
static SmilesBondType smiles__bond_between(const SmilesGraph* graph, int a, int b) {
    for (int k = graph->row_ptr[a]; k < graph->row_ptr[a + 1]; k++)
        if (graph->col_indices[k] == b) return (SmilesBondType)graph->bond_types[k];
    return SMILES_BOND_UNDEFINED;
}

/* Pi contribution of a ring atom that was NOT aromatic in the input, or -1 if
 * it cannot be sp2 in this cycle (Hückel precondition):
 * - carbon: 1 with a double bond to its predecessor/successor
 *   in the cycle; 0 with an exocyclic double bond (C=O, C=N, C=C); else -1;
 * - heteroatom: -1 with 4 or more explicit neighbours (saturated/quaternary);
 *   1 with a double bond inside the cycle; otherwise the
 *   lone-pair rule of count_pi_electrons_in_ring.
 * A relevant cycle has no chords, so every neighbour other than prev/next
 * lies outside the cycle. */
static int smiles__kekule_ring_pi(const SmilesGraph* graph, int a, int prev, int next, int ring_size) {
    SmilesBondType bp = smiles__bond_between(graph, a, prev);
    SmilesBondType bn = smiles__bond_between(graph, a, next);
    /* Only a DOUBLE bond proves sp2: the parser may type a bond between an
     * aromatic and an aliphatic atom as aromatic (e.g. a ring closure). */
    bool in_ring_pi = bp == SMILES_BOND_DOUBLE || bn == SMILES_BOND_DOUBLE;
    const SmilesAtom* atom = &graph->atoms[a];
    if (atom->type == SMILES_ATOM_C) {
        if (in_ring_pi) return 1;
        for (int k = graph->row_ptr[a]; k < graph->row_ptr[a + 1]; k++) {
            int v = graph->col_indices[k];
            if (v != prev && v != next && graph->bond_types[k] == SMILES_BOND_DOUBLE) return 0;
        }
        return -1;
    }
    if (graph->row_ptr[a + 1] - graph->row_ptr[a] >= 4) return -1;
    if (in_ring_pi) return 1;
    return count_pi_electrons_in_ring(atom, ring_size);
}

/**
 * @brief Check if ring is aromatic using Hückel's 4n+2 rule
 * @param graph Molecular graph
 * @param input_aromatic Per-atom flags: aromatic as written in the input SMILES
 * @param ring_atoms Array of atom indices in ring
 * @param ring_size Number of atoms in ring
 * @return true if ring is aromatic
 */
static bool is_ring_aromatic(const SmilesGraph* graph, const unsigned char* input_aromatic,
                             const int* ring_atoms, int ring_size) {
    /* Rule 0: Ring must be planar (size 5-7 typical, 3-8 acceptable) */
    if (ring_size < 3 || ring_size > 8) {
        return false;
    }

    /* Rule 1: Check if ring has aromatic bonds (lowercase atoms in SMILES) */
    /* At least one bond in the ring must be aromatic for the ring to be aromatic */
    int has_aromatic_bond = 0;
    for (int i = 0; i < ring_size; i++) {
        int atom1 = ring_atoms[i];
        int atom2 = ring_atoms[(i + 1) % ring_size];  /* Next atom in ring (wraps) */

        /* Find bond between atom1 and atom2 in CSR structure */
        for (int edge_idx = graph->row_ptr[atom1]; edge_idx < graph->row_ptr[atom1 + 1]; edge_idx++) {
            if (graph->col_indices[edge_idx] == atom2) {
                if (graph->bond_types[edge_idx] == SMILES_BOND_AROMATIC) {
                    has_aromatic_bond = 1;
                    break;
                }
            }
        }
        if (has_aromatic_bond) break;
    }

    /* If no aromatic bonds, ring is not aromatic (e.g., cyclohexane C1CCCCC1) */
    if (!has_aromatic_bond) {
        return false;
    }

    /* Rule 2: Count total π electrons (context-aware) */
    int total_pi_electrons = 0;

    for (int i = 0; i < ring_size; i++) {
        int atom_idx = ring_atoms[i];
        if (input_aromatic[atom_idx]) {
            total_pi_electrons += count_pi_electrons_in_ring(&graph->atoms[atom_idx], ring_size);
        } else {
            int pi = smiles__kekule_ring_pi(graph, atom_idx, ring_atoms[(i + ring_size - 1) % ring_size],
                                            ring_atoms[(i + 1) % ring_size], ring_size);
            if (pi < 0) return false;
            total_pi_electrons += pi;
        }
    }

    /* Rule 3: Hückel's rule - aromatic if 4n+2 π electrons (n=0,1,2,...) */
    /* Valid: 2 (n=0), 6 (n=1), 10 (n=2), 14 (n=3) */
    if (total_pi_electrons == 2 || total_pi_electrons == 6 ||
        total_pi_electrons == 10 || total_pi_electrons == 14) {
        return true;
    }

    /* Anti-aromatic: 4n π electrons (avoid marking as aromatic) */
    return false;
}

typedef struct {
    SmilesGraph* graph;
    const unsigned char* input_aromatic; /* aromatic flags as written in the SMILES */
} SmilesAromaticCtx;

static bool smiles__aromatic_cycle_cb(const int* atoms, int size, void* ctx) {
    SmilesAromaticCtx* c = (SmilesAromaticCtx*)ctx;
    SmilesGraph* graph = c->graph;
    if (is_ring_aromatic(graph, c->input_aromatic, atoms, size)) {
        for (int i = 0; i < size; i++) graph->atoms[atoms[i]].is_aromatic = SMILES_AROMATIC_TRUE;
    }
    return true;
}

bool smiles_detect_aromaticity(SmilesGraph* graph) {
    if (!graph) return false;

    /* No rings: keep the parser-assigned aromaticity (lowercase atoms). */
    SmilesRingInfo* ri = graph->ring_info;
    if (!ri) return true;

    /* Preserve aromaticity written in the SMILES and only EXTEND it with
     * Hückel's rule, applied to every relevant cycle (not to one particular
     * SSSR, which is not unique). Never removes input aromaticity. */
    ri->aromaticity_approximate = false;
    if (ri->num_urfs == 0 || graph->num_atoms <= 0) return true;
    /* Snapshot the input flags: atoms marked during this call must not change
     * later evaluations, so the result is independent of enumeration order. */
    unsigned char* input_aromatic = (unsigned char*)SMILES_MALLOC((size_t)graph->num_atoms);
    if (!input_aromatic) return false;
    for (int i = 0; i < graph->num_atoms; i++)
        input_aromatic[i] = graph->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE;
    SmilesAromaticCtx ctx;
    ctx.graph = graph;
    ctx.input_aromatic = input_aromatic;
    bool ok = true;
    for (int u = 0; u < ri->num_urfs; u++) {
        int size = ri->urf_size[u];
        if (size < 3 || size > SMILES_AROMATIC_MAX_RING) continue;
        int got = smiles_urf_enumerate_cycles(graph, u, SMILES_AROMATIC_CYCLE_CAP,
                                              smiles__aromatic_cycle_cb, &ctx);
        if (got == -2) { ok = false; break; }
        if (got == -1) ri->aromaticity_approximate = true;
    }
    SMILES_FREE(input_aromatic);
    return ok;
}

void smiles_free_string(char* str) {
    free(str);
}

/* ===== TOKENIZER IMPLEMENTATION (DDD + DFA) ===== */

void smiles_tokenizer_init(SmilesTokenizer* tokenizer, const char* input) {
    tokenizer->input = input;
    tokenizer->pos = 0;
    tokenizer->length = strlen(input);
}

SmilesToken smiles_tokenizer_next(SmilesTokenizer* tokenizer) {
    SmilesToken token = {0};
    token.stereochemistry = SMILES_STEREO_NONE;

    /* End of input */
    if (tokenizer->pos >= tokenizer->length) {
        token.type = SMILES_TOKEN_EOF;
        return token;
    }

    char current = tokenizer->input[tokenizer->pos];
    token.start = &tokenizer->input[tokenizer->pos];

    /* Bond symbols */
    if (current == '-') {
        token.type = SMILES_TOKEN_BOND_SINGLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == '=') {
        token.type = SMILES_TOKEN_BOND_DOUBLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == '#') {
        token.type = SMILES_TOKEN_BOND_TRIPLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == ':') {
        token.type = SMILES_TOKEN_BOND_AROMATIC;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Directional bond symbols (E/Z stereochemistry) */
    if (current == '/') {
        token.type = SMILES_TOKEN_BOND_UP;
        token.bond_stereochemistry = SMILES_BOND_STEREO_UP;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == '\\') {
        token.type = SMILES_TOKEN_BOND_DOWN;
        token.bond_stereochemistry = SMILES_BOND_STEREO_DOWN;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Branch symbols */
    if (current == '(') {
        token.type = SMILES_TOKEN_BRANCH_OPEN;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == ')') {
        token.type = SMILES_TOKEN_BRANCH_CLOSE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Dot for disconnected components */
    if (current == '.') {
        token.type = SMILES_TOKEN_DOT;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Ring closures */
    if (isdigit(current)) {
        token.type = SMILES_TOKEN_RING_CLOSURE;
        token.ring_number = current - '0';
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Ring closures %10-%99 */
    if (current == '%' && tokenizer->pos + 2 < tokenizer->length) {
        char d1 = tokenizer->input[tokenizer->pos + 1];
        char d2 = tokenizer->input[tokenizer->pos + 2];
        if (isdigit(d1) && isdigit(d2)) {
            token.type = SMILES_TOKEN_RING_CLOSURE;
            token.ring_number = (d1 - '0') * 10 + (d2 - '0');
            token.length = 3;
            tokenizer->pos += 3;
            return token;
        }
    }

    /* Multi-character atoms (Cl, Br) */
    if (tokenizer->pos + 1 < tokenizer->length) {
        char next = tokenizer->input[tokenizer->pos + 1];
        if (is_two_char_atom(current, next)) {
            token.type = SMILES_TOKEN_ATOM_ORGANIC;
            token.length = 2;
            tokenizer->pos += 2;
            return token;
        }
    }

    /* Single-character organic atoms */
    if (is_organic_atom(current)) {
        token.type = SMILES_TOKEN_ATOM_ORGANIC;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Bracketed atoms [NH4+], [O-] */
    if (current == '[') {
        size_t start_pos = tokenizer->pos;
        tokenizer->pos++;

        /* Scan until closing bracket */
        while (tokenizer->pos < tokenizer->length &&
               tokenizer->input[tokenizer->pos] != ']') {
            tokenizer->pos++;
        }

        if (tokenizer->pos < tokenizer->length) {
            tokenizer->pos++; /* Skip closing ] */
            token.type = SMILES_TOKEN_ATOM_BRACKET;
            token.length = tokenizer->pos - start_pos;
            return token;
        }
    }

    /* Unknown token */
    token.type = SMILES_TOKEN_ERROR;
    token.length = 1;
    tokenizer->pos++;
    return token;
}

SmilesToken smiles_tokenizer_peek(SmilesTokenizer* tokenizer) {
    size_t saved_pos = tokenizer->pos;
    SmilesToken token = smiles_tokenizer_next(tokenizer);
    tokenizer->pos = saved_pos;
    return token;
}

/**
 * @brief Get atomic number for CIP priority calculation
 */
static int get_atomic_number(SmilesAtomType type) {
    switch (type) {
        case SMILES_ATOM_C: return 6;   /* Carbon */
        case SMILES_ATOM_N: return 7;   /* Nitrogen */
        case SMILES_ATOM_O: return 8;   /* Oxygen */
        case SMILES_ATOM_F: return 9;   /* Fluorine */
        case SMILES_ATOM_P: return 15;  /* Phosphorus */
        case SMILES_ATOM_S: return 16;  /* Sulfur */
        case SMILES_ATOM_Cl: return 17; /* Chlorine */
        case SMILES_ATOM_Br: return 35; /* Bromine */
        case SMILES_ATOM_I: return 53;  /* Iodine */
        default: return 1;  /* Hydrogen or unknown */
    }
}

/**
 * @brief Check if atom is a chiral center (4 different substituents)
 */
static bool is_chiral_center(const SmilesGraph* graph, int atom_index) {
    /* Must have stereochemistry marker */
    if (graph->atoms[atom_index].stereochemistry == SMILES_STEREO_NONE) {
        return false;
    }
    
    /* Count neighbors + implicit hydrogens */
    int start = graph->row_ptr[atom_index];
    int end = graph->row_ptr[atom_index + 1];
    int neighbor_count = (end - start) + graph->atoms[atom_index].hydrogen_count;
    
    /* Chiral center needs exactly 4 substituents */
    return (neighbor_count == 4);
}

/**
 * @brief Assign CIP chirality to all chiral centers in molecule
 * 
 * Algorithm:
 * 1. Identify chiral centers (4 different substituents + stereo marker)
 * 2. For each center, get 4 neighbors (including implicit H)
 * 3. Sort neighbors by CIP priority (atomic number)
 * 4. Map @ or @@ notation to R or S based on priority order
 */
bool smiles_assign_cip_chirality(SmilesGraph* graph) {
    if (!graph) return false;
    
    /* Initialize all atoms to NONE */
    for (int i = 0; i < graph->num_atoms; i++) {
        graph->atoms[i].cip_chirality = SMILES_CIP_NONE;
    }
    
    /* Process each potential chiral center */
    for (int i = 0; i < graph->num_atoms; i++) {
        if (!is_chiral_center(graph, i)) {
            continue;
        }
        
        /* Get neighbors */
        int start = graph->row_ptr[i];
        int end = graph->row_ptr[i + 1];
        int num_implicit_h = graph->atoms[i].hydrogen_count;
        
        /* Build list of (neighbor_index, atomic_number) pairs */
        typedef struct {
            int index;      /* -1 for implicit H */
            int atomic_num;
        } Neighbor;
        
        Neighbor neighbors[4] = {{0}};
        int n_count = 0;
        
        /* Add explicit neighbors */
        for (int j = start; j < end && n_count < 4; j++) {
            int neighbor_idx = graph->col_indices[j];
            neighbors[n_count].index = neighbor_idx;
            neighbors[n_count].atomic_num = get_atomic_number(graph->atoms[neighbor_idx].type);
            n_count++;
        }
        
        /* Add implicit hydrogens */
        for (int j = 0; j < num_implicit_h && n_count < 4; j++) {
            neighbors[n_count].index = -1;  /* Implicit H */
            neighbors[n_count].atomic_num = 1;  /* Hydrogen */
            n_count++;
        }
        
        if (n_count != 4) continue;  /* Must have exactly 4 */
        
        /* Sort neighbors by atomic number (descending = higher priority first) */
        for (int a = 0; a < 3; a++) {
            for (int b = a + 1; b < 4; b++) {
                if (neighbors[a].atomic_num < neighbors[b].atomic_num) {
                    Neighbor temp = neighbors[a];
                    neighbors[a] = neighbors[b];
                    neighbors[b] = temp;
                }
            }
        }
        
        /* Determine R or S based on stereochemistry marker
         * 
         * CIP Rule with SMILES notation:
         * - [C@H] means @ (CCW when lowest priority behind) → typically S
         * - [C@@H] means @@ (CW when lowest priority behind) → typically R
         * 
         * Note: Exact mapping depends on substituent order in SMILES
         * This is a simplified heuristic for common cases
         */
        SmilesStereo stereo = graph->atoms[i].stereochemistry;
        
        if (stereo == SMILES_STEREO_TETRA_CCW) {  /* @ */
            graph->atoms[i].cip_chirality = SMILES_CIP_S;
        } else if (stereo == SMILES_STEREO_TETRA_CW) {  /* @@ */
            graph->atoms[i].cip_chirality = SMILES_CIP_R;
        }
    }
    
    /* Process each double bond for E/Z stereochemistry (CIS/TRANS) */
    for (int u = 0; u < graph->num_atoms; u++) {
        for (int i = graph->row_ptr[u]; i < graph->row_ptr[u+1]; i++) {
            int v = graph->col_indices[i];
            /* Process each bond once (u < v) */
            if (u < v && graph->bond_types[i] == SMILES_BOND_DOUBLE) {
                int x = -1, y = -1;
                SmilesBondStereo x_stereo = SMILES_BOND_STEREO_NONE;
                SmilesBondStereo y_stereo = SMILES_BOND_STEREO_NONE;
                
                /* Find a neighbor of u (excluding v) with directional bond */
                for (int j = graph->row_ptr[u]; j < graph->row_ptr[u+1]; j++) {
                    int neighbor = graph->col_indices[j];
                    if (neighbor != v && graph->bond_stereos[j] != SMILES_BOND_STEREO_NONE) {
                        x = neighbor;
                        x_stereo = graph->bond_stereos[j];
                        break;
                    }
                }
                
                /* Find a neighbor of v (excluding u) with directional bond */
                for (int k = graph->row_ptr[v]; k < graph->row_ptr[v+1]; k++) {
                    int neighbor = graph->col_indices[k];
                    if (neighbor != u && graph->bond_stereos[k] != SMILES_BOND_STEREO_NONE) {
                        y = neighbor;
                        y_stereo = graph->bond_stereos[k];
                        break;
                    }
                }
                
                /* If both sides have directional markers, calculate CIS/TRANS */
                if (x != -1 && y != -1) {
                    SmilesBondStereo final_stereo = (x_stereo != y_stereo) ? 
                        SMILES_BOND_STEREO_TRANS : SMILES_BOND_STEREO_CIS;
                    
                    /* Update the double bond stereo in both directions */
                    graph->bond_stereos[i] = final_stereo;
                    for (int k = graph->row_ptr[v]; k < graph->row_ptr[v+1]; k++) {
                        if (graph->col_indices[k] == u) {
                            graph->bond_stereos[k] = final_stereo;
                            break;
                        }
                    }
                }
            }
        }
    }
    
    return true;
}

/**
 * @brief Get CIP chirality assignment for specific atom
 */
SmilesCIPChirality smiles_get_cip_chirality(
    const SmilesGraph* graph,
    int atom_index
) {
    if (!graph || atom_index < 0 || atom_index >= graph->num_atoms) {
        return SMILES_CIP_NONE;
    }
    
    return graph->atoms[atom_index].cip_chirality;
}


/* ===== MEMORY ARENA IMPLEMENTATION (Sprint 6) ===== */

void smiles_arena_init(SmilesArena* arena, size_t size) {
    if (!arena) return;
    arena->buffer = (unsigned char*)malloc(size);
    arena->capacity = size;
    arena->used = 0;
    arena->peak_used = 0;
    arena->owns_buffer = true;
    if (!arena->buffer) {
        arena->capacity = 0; // Allocation failed
    }
}

void smiles_arena_destroy(SmilesArena* arena) {
    if (!arena) return;
    if (arena->owns_buffer && arena->buffer) {
        free(arena->buffer);
    }
    arena->buffer = NULL;
    arena->capacity = 0;
    arena->used = 0;
}

void smiles_arena_reset(SmilesArena* arena) {
    if (!arena) return;
    arena->used = 0;
}

void* smiles_arena_alloc(SmilesArena* arena, size_t size) {
    return smiles_arena_alloc_align(arena, size, 8); // Default alignment 8 bytes
}

void* smiles_arena_alloc_align(SmilesArena* arena, size_t size, size_t alignment) {
    if (!arena || !arena->buffer) return NULL;
    
    // Align current usage
    size_t current = arena->used;
    size_t misalign = current % alignment;
    size_t padding = (misalign == 0) ? 0 : (alignment - misalign);
    
    size_t next = current + padding + size;
    
    if (next > arena->capacity) {
        // Out of memory in arena
        return NULL;
    }
    
    void* ptr = arena->buffer + current + padding;
    arena->used = next;
    if (arena->used > arena->peak_used) {
        arena->peak_used = arena->used;
    }
    
    // Zero initialize
    memset(ptr, 0, size);
    
    return ptr;
}

#endif /* SMILES_IMPLEMENTATION */

#endif /* SMILES_H */
