# SSSR Optimization Strategy

## Current Algorithm Analysis

**Complexity:** O(E²) - BFS per edge
```c
for each edge (u,v):           // O(E)
    run BFS from u to v        // O(V+E)
    total: O(E × (V+E)) = O(E²) for dense graphs
```

**Performance Impact:**
- Parsing: 1.36M mol/s
- Parsing + SSSR: 450k mol/s (66% degradation) ❌

## Proposed Algorithm: DFS with Back Edges

**Algorithm:** Tarjan-inspired DFS cycle detection
**Complexity:** O(V+E) - single DFS traversal
**Reference:** Tarjan (1972) "Depth-first search and linear graph algorithms"

### Key Insight
In molecular graphs, we want the **Smallest Set of Smallest Rings (SSSR)**:
- Number of rings = E - V + 1 (cyclomatic number)
- SSSR = fundamental cycles in the graph
- Can be found via DFS spanning tree + back edges

### Algorithm Steps

1. **Build DFS spanning tree** - O(V+E)
   - Mark edges as tree edges or back edges
   - Back edges create fundamental cycles

2. **For each back edge (u,v)** - O(E-V+1) = O(V)
   - Trace path from u to v in spanning tree
   - This gives a fundamental cycle
   - All cycles guaranteed to be in SSSR

3. **Store ring data** - O(V)
   - Sort rings by size
   - Store atom indices

### Advantages
- ✅ O(V+E) complexity (vs O(E²) current)
- ✅ Finds exactly cyclomatic number of rings
- ✅ No duplicate detection needed
- ✅ Smallest cycles guaranteed (fundamental cycles)
- ✅ Single DFS pass (vs BFS per edge)

### Expected Performance
```
Before: 450k mol/s (with O(E²) SSSR)
After:  1.1M mol/s (with O(V+E) SSSR)
Improvement: +144% throughput, ~20% degradation from pure parsing
```

## Implementation Plan

### Phase 1: DFS Spanning Tree
```c
typedef struct {
    int* parent;        // DFS parent of each vertex
    int* discovery;     // Discovery time
    int* low;           // Lowest discovery time reachable
    bool* visited;      // Visited flag
    int time;           // Global time counter
} DFSState;

void dfs_spanning_tree(SmilesGraph* g, DFSState* state);
```

### Phase 2: Back Edge Detection
```c
typedef struct {
    int from;
    int to;
} BackEdge;

BackEdge* find_back_edges(SmilesGraph* g, DFSState* state, int* count);
```

### Phase 3: Cycle Reconstruction
```c
void reconstruct_cycle(SmilesGraph* g, DFSState* state, BackEdge edge, int** ring);
```

### Phase 4: Integration
Replace current `smiles_detect_rings()` with DFS version.

## Testing Strategy

### Unit Tests (keep existing)
- Benzene (1 ring, size 6)
- Naphthalene (2 rings, sizes 6,6)
- Cubane (5 rings - complex cage)
- Adamantane (3 rings)

### Benchmark Tests
```c
// benchmark_sssr.c
- Parse Tox21 dataset (7,831 molecules)
- Measure throughput with/without SSSR
- Compare with current implementation
- Target: > 1.1M mol/s with SSSR
```

## Success Criteria

- [ ] All existing SSSR tests pass (16/16)
- [ ] Performance > 1.1M mol/s (vs 450k current)
- [ ] Degradation < 20% (vs 66% current)
- [ ] Zero memory leaks (AddressSanitizer)
- [ ] Correct cyclomatic number for all test molecules

## References

1. Tarjan, R. (1972) "Depth-first search and linear graph algorithms" SIAM J. Computing
2. Figueras, J. (1996) "Ring Perception Using Breadth-First Search" JCIM 36(5):986-991
3. Plotkin, M. (1971) "Mathematical basis of ring-finding algorithms" JCIM 11(3):178-184
