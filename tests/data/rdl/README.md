# RingDecomposerLib regression graphs

The `molecule_*.dimacs` files are copied unchanged from RingDecomposerLib
(https://github.com/rareylab/RingDecomposerLib, commit
3a7ff93de0d9c4f6a5661508549c6063573f39c7, `test/`), BSD-3-Clause, see
`LICENSE` in this directory. Each file lists a graph (`p edge V E R`, `e u v`)
and its relevant cycles as computed by NAOMI (`r ring_id ring_size u v`, one
line per ring edge). Used by `tests/unit/test_rings_rdl.c`.
