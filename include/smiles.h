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
    double* urf_rc_count;   /* [num_urfs] relevant cycles; INFINITY if not representable */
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

/* Ring Perception (SSSR - Smallest Set of Smallest Rings) */
/**
 * @brief Detect all rings in molecular graph using SSSR algorithm
 * @note Uses BFS-based cycle detection optimized for sparse molecular graphs
 *       Complexity: O(V·E) where V=atoms, E=bonds
 *       Validates using Euler's formula: R = E - V + 1
 * 
 * @param graph Parsed molecular graph (will be modified to include ring info)
 * @return true if ring detection succeeded, false on error
 * 
 * @example
 *   SmilesGraph* g = smiles_parse("c1ccccc1");  // Benzene
 *   smiles_detect_rings(g);
 *   // g->ring_count == 1
 *   // g->ring_sizes[0] == 6
 */
bool smiles_detect_rings(SmilesGraph* graph);

/* Aromaticity Detection (Hückel Rule) */
/**
 * @brief Detect aromatic atoms in molecular graph using Hückel's rule
 * @note Basic implementation covering common cases (benzene, pyridine, furan)
 *       Uses 4n+2 π electron rule for planar cyclic systems
 *       Limitation: Does not handle complex fused aromatics or metals
 *
 * @param graph Parsed molecular graph (requires ring_count > 0)
 * @return true if aromaticity detection succeeded, false on error
 *
 * @example
 *   SmilesGraph* g = smiles_parse("c1ccccc1");  // Benzene
 *   smiles_detect_rings(g);        // Must call first
 *   smiles_detect_aromaticity(g);
 *   // g->atoms[0].is_aromatic == SMILES_AROMATIC_TRUE
 *
 * @complexity O(R·V) where R=rings, V=atoms per ring (typically R·V < 100)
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
 * @return Cycle count (INFINITY if not representable), or -1.0 for invalid input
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
 * @complexity O(cycles * ring size + V_s + E_s) per family, V_s/E_s = ring system size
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
    int* current = (int*)calloc(num_atoms, sizeof(int));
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
 * @return false on allocation failure
 * @complexity O(k (V + E) log V), k = rounds until the partition is stable (k <= V)
 */
bool smiles__ring_wl_ranks(const SmilesGraph* g, int* rank) {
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
    for (;;) {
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

/* ===== SSSR (Ring Perception) - DFS Helper ===== */

/*
 * Memory pool for ring allocation (eliminates malloc overhead)
 */
typedef struct {
    int* buffer;           /* Pre-allocated memory pool */
    int buffer_size;       /* Total size in integers */
    int used;              /* Currently used size */
} SmilesRingPool;

/*
 * Ring collector structure for DFS cycle detection
 */
typedef struct {
    int** rings;
    int* sizes;
    int count;
    int max_rings;
    SmilesRingPool* pool;  /* Memory pool for ring storage */
} SmilesRingCollector;

/*
 * Recursive DFS function to find fundamental cycles (hot path - inline candidate)
 * @param u Current vertex
 * @param parent_vertex Parent in DFS tree (-1 for root)
 * @param parent_arr Array of parents for all vertices
 * @param visited_arr Array of visited flags
 * @param g Molecular graph
 * @param rings Ring collector structure
 */
static inline void smiles_dfs_find_cycles(int u, int parent_vertex, int* parent_arr, bool* visited_arr,
                                    const SmilesGraph* g, SmilesRingCollector* rings) {
    const int MAX_RING_SIZE = 32;
    visited_arr[u] = true;
    
    /* Cache row bounds (reduce memory access) */
    const int edge_end = g->row_ptr[u + 1];
    
    for (int e = g->row_ptr[u]; e < edge_end; e++) {
        const int v = g->col_indices[e];
        
        if (__builtin_expect(!visited_arr[v], 1)) {  /* Likely: tree edge */
            /* Tree edge: continue DFS */
            parent_arr[v] = u;
            smiles_dfs_find_cycles(v, u, parent_arr, visited_arr, g, rings);
        }
        else if (__builtin_expect(v != parent_vertex, 0) && rings->count < rings->max_rings) {
            /*
             * BACK EDGE: (u,v) where v is visited but not parent
             * This creates a fundamental cycle (unlikely branch)
             */
            
            /* Reconstruct cycle */
            int cycle[MAX_RING_SIZE];
            int cycle_len = 0;
            
            /* Path from u to v */
            int current = u;
            while (current != v && cycle_len < MAX_RING_SIZE) {
                cycle[cycle_len++] = current;
                current = parent_arr[current];
                if (__builtin_expect(current == -1, 0)) break;
            }
            
            if (__builtin_expect(current == v, 1)) {
                cycle[cycle_len++] = v;
                
                /* Normalize cycle: rotate to start from minimum vertex */
                int min_idx = 0;
                int min_val = cycle[0];
                for (int i = 1; i < cycle_len; i++) {
                    if (cycle[i] < min_val) {
                        min_val = cycle[i];
                        min_idx = i;
                    }
                }
                
                /* Check for duplicate using normalized first vertex (fast filter) */
                bool is_dup = false;
                const int ring_count = rings->count;
                for (int i = 0; i < ring_count; i++) {
                    if (rings->sizes[i] == cycle_len && rings->rings[i][0] == min_val) {
                        /* Same size and starts with same min vertex - likely duplicate */
                        /* Full check: compare all vertices */
                        int match = 1;  /* First vertex already matches */
                        for (int j = 1; j < cycle_len; j++) {
                            const int normalized_pos = (min_idx + j) % cycle_len;
                            if (cycle[normalized_pos] != rings->rings[i][j]) {
                                match = 0;
                                break;
                            }
                        }
                        if (match) {
                            is_dup = true;
                            break;
                        }
                    }
                }
                
                if (__builtin_expect(!is_dup, 1)) {
                    /* Allocate from memory pool (fast, no malloc overhead) */
                    SmilesRingPool* pool = rings->pool;
                    if (__builtin_expect(pool && pool->used + cycle_len <= pool->buffer_size, 1)) {
                        /* Allocate from pool */
                        int* ring_ptr = pool->buffer + pool->used;
                        rings->rings[rings->count] = ring_ptr;
                        pool->used += cycle_len;
                        
                        /* Store normalized ring (unrolled for small rings) */
                        const int count = rings->count;
                        for (int i = 0; i < cycle_len; i++) {
                            ring_ptr[i] = cycle[(min_idx + i) % cycle_len];
                        }
                        rings->sizes[count] = cycle_len;
                        rings->count = count + 1;
                    }
                }
            }
        }
    }
}

bool smiles_detect_rings(SmilesGraph* graph) {
    if (!graph || graph->num_atoms == 0) return false;
    
    smiles__ring_clear(graph);
    
    int num_unique_edges = graph->num_edges / 2;

    /* Decide whether any cycle exists BEFORE allocating cycle-finding buffers.
     * A graph with E >= V always contains at least one cycle, because a forest
     * (acyclic graph) satisfies E = V - C <= V - 1 for any number of connected
     * components C. So the common, ring-bearing case skips the component pass
     * entirely and falls straight through to cycle finding.
     *
     * Only when E < V is the outcome ambiguous: the graph is either an acyclic
     * forest (no rings -- chains, small salts) or a rarer disconnected graph
     * that still carries a cycle. Only there do we pay for a connected-component
     * pass, to evaluate the exact cyclomatic number R = E - V + C and reject
     * true forests. Multi-fragment SMILES (the '.' separator) are what make
     * C > 1 possible; single-fragment graphs are connected (C = 1). */
    if (num_unique_edges < graph->num_atoms) {
        bool* comp_visited = (bool*)calloc(graph->num_atoms, sizeof(bool));
        int* comp_stack = (int*)malloc(graph->num_atoms * sizeof(int));
        if (!comp_visited || !comp_stack) {
            free(comp_visited);
            free(comp_stack);
            return false;
        }
        int num_components = 0;
        for (int start = 0; start < graph->num_atoms; start++) {
            if (!comp_visited[start]) {
                num_components++;
                int sp = 0;
                comp_stack[sp++] = start;
                comp_visited[start] = true;
                while (sp > 0) {
                    int u = comp_stack[--sp];
                    for (int e = graph->row_ptr[u]; e < graph->row_ptr[u + 1]; e++) {
                        int v = graph->col_indices[e];
                        if (!comp_visited[v]) {
                            comp_visited[v] = true;
                            comp_stack[sp++] = v;
                        }
                    }
                }
            }
        }
        free(comp_visited);
        free(comp_stack);
        if (num_unique_edges - graph->num_atoms + num_components <= 0) {
            return true;  /* acyclic forest: no rings */
        }
    }
    
    /*
     * OPTIMIZED SSSR ALGORITHM: DFS with Back Edge Detection
     * 
     * Complexity: O(V + E) - single DFS pass
     * Previous: O(E²) - BFS per edge
     * 
     * Algorithm:
     * 1. Build DFS spanning tree
     * 2. Identify back edges (create fundamental cycles)
     * 3. For each back edge (u,v), trace path u→v in tree
     * 4. This gives exactly (E-V+1) fundamental cycles = SSSR
     * 
     * Reference: Tarjan (1972) "Depth-first search and linear graph algorithms"
     */
    
    const int MAX_RINGS = 32;
    const int MAX_RING_SIZE = 32;
    
    /* DFS state for cycle finding. smiles_dfs_find_cycles is recursive, so it
     * needs only parent[] and visited[] (no explicit vertex stack). */
    int* parent = (int*)malloc(graph->num_atoms * sizeof(int));
    bool* visited = (bool*)calloc(graph->num_atoms, sizeof(bool));

    if (!parent || !visited) {
        free(parent);
        free(visited);
        return false;
    }
    
    /* Memory pool for ring storage (eliminates per-ring malloc) */
    int pool_size = MAX_RINGS * MAX_RING_SIZE;
    int* ring_pool_buffer = (int*)malloc(pool_size * sizeof(int));
    SmilesRingPool ring_pool = {ring_pool_buffer, pool_size, 0};
    
    /* Temporary ring storage */
    int** temp_rings = (int**)calloc(MAX_RINGS, sizeof(int*));
    int* temp_sizes = (int*)calloc(MAX_RINGS, sizeof(int));
    
    if (!ring_pool_buffer || !temp_rings || !temp_sizes) {
        free(parent);
        free(visited);
        free(ring_pool_buffer);
        free(temp_rings);
        free(temp_sizes);
        return false;
    }
    
    int num_rings = 0;
    
    /* Initialize DFS state */
    for (int i = 0; i < graph->num_atoms; i++) {
        parent[i] = -1;
        visited[i] = false;
    }
    
    /* DFS state helper structures */
    SmilesRingCollector collector = {temp_rings, temp_sizes, 0, MAX_RINGS, &ring_pool};
    
    /*
     * Start DFS from each unvisited vertex (handles disconnected graphs).
     * Runs to completion: the recursion finds every back edge, yielding
     * exactly E - V + C fundamental cycles without needing that count in
     * advance (the collector caps growth at MAX_RINGS).
     */
    for (int start = 0; start < graph->num_atoms; start++) {
        if (!visited[start]) {
            parent[start] = -1;
            smiles_dfs_find_cycles(start, -1, parent, visited, graph, &collector);
        }
    }

    num_rings = collector.count;

    /* Free DFS structures */
    free(parent);
    free(visited);
    
    /* Copy results to graph */
    graph->ring_count = num_rings;
    graph->ring_pool = ring_pool_buffer;  /* Save pool for later cleanup */
    
    if (num_rings > 0) {
        graph->ring_sizes = (int*)malloc(num_rings * sizeof(int));
        graph->ring_atoms = (int**)malloc(num_rings * sizeof(int*));
        
        if (graph->ring_sizes && graph->ring_atoms) {
            for (int i = 0; i < num_rings; i++) {
                graph->ring_sizes[i] = temp_sizes[i];
                graph->ring_atoms[i] = temp_rings[i];
                /* Rings point to pool memory - no individual frees needed */
            }
        }
    }
    
    /* Cleanup temporary storage (keep pool - transferred to graph) */
    free(temp_sizes);
    free(temp_rings);
    /* Note: ring_pool_buffer ownership transferred to graph->ring_pool */
    
    return true;
}

/* ===== AROMATICITY DETECTION (Hückel Rule) ===== */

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



/**
 * @brief Check if ring is aromatic using Hückel's 4n+2 rule
 * @param graph Molecular graph
 * @param ring_atoms Array of atom indices in ring
 * @param ring_size Number of atoms in ring
 * @return true if ring is aromatic
 */
static bool is_ring_aromatic(const SmilesGraph* graph, const int* ring_atoms, int ring_size) {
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
        const SmilesAtom* atom = &graph->atoms[atom_idx];
        total_pi_electrons += count_pi_electrons_in_ring(atom, ring_size);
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

bool smiles_detect_aromaticity(SmilesGraph* graph) {
    if (!graph) return false;

    /* If no rings detected, preserve parser-assigned aromaticity.
     * Ring detection may miss some rings in complex fused systems,
     * but the SMILES notation (lowercase) is still valid. */
    if (graph->ring_count == 0) {
        return true;
    }

    /* Preserve original aromaticity from SMILES parsing (lowercase c/n/o/s/p).
     * Only EXTEND aromaticity for atoms detected by Huckel's rule that the
     * parser didn't mark. Never remove parser-assigned aromaticity -- the
     * SMILES notation is the ground truth for atom aromaticity, and removing
     * it breaks implicit hydrogen inference for fused ring systems. */

    /* Check each ring for aromaticity and mark newly detected atoms */
    for (int ring_idx = 0; ring_idx < graph->ring_count; ring_idx++) {
        int ring_size = graph->ring_sizes[ring_idx];
        int* ring_atoms = graph->ring_atoms[ring_idx];

        if (!ring_atoms) continue;

        /* Apply Hückel's rule */
        bool aromatic = is_ring_aromatic(graph, ring_atoms, ring_size);

        if (aromatic) {
            /* Mark atoms not already flagged by the parser */
            for (int i = 0; i < ring_size; i++) {
                int atom_idx = ring_atoms[i];
                graph->atoms[atom_idx].is_aromatic = SMILES_AROMATIC_TRUE;
            }
        }
    }

    return true;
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
