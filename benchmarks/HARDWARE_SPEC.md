## Hardware Specification

**Development & Testing Environment:**
- **CPU**: AMD Ryzen 5 5500U with Radeon Graphics
  - 6 physical cores / 12 threads
  - Base: 2.1 GHz, Boost: up to 4.0 GHz
  - Cache: 3 MB L2 + 8 MB L3
  - Architecture: Zen 2 (7nm)
- **RAM**: 20 GB DDR4 (17.43 GB usable by OS)
  - Dual-channel configuration
- **Storage**: 256 GB NVMe SSD
  - Model: CL1-3D256-Q11 M.2
  - Interface: PCIe 3.0 x4
- **GPU**: AMD Radeon Graphics (integrated)
  - Architecture: Vega 7 (iGPU)
  - VRAM: 2 GB shared (UMA)
  - Compute Units: 7
- **OS**: Ubuntu 24.04 LTS
  - Kernel: Linux 6.14.0-36-generic
  - Desktop: GNOME / X11
- **Compiler**: GCC 13.3.0
  - Optimization flags: `-O3 -march=native`
  - Standard: C99 (-std=c99)
- **Python**: 3.12.3
  - Virtual environment: venv
  - Key packages: RDKit 2025.9.3, NumPy 2.3.5, Pandas 2.3.3

**Benchmark Date**: December 10, 2025

---

### Performance Characteristics
- **Single-core**: ~4.0 GHz boost
- **Multi-core**: Efficient 6C/12T for parallel workloads
- **Memory bandwidth**: ~38 GB/s (DDR4-2400)
- **Storage I/O**: ~2000 MB/s read, ~1500 MB/s write (NVMe)
- **TDP**: 15W (laptop, thermally constrained)

### Notes
- Laptop configuration: May experience thermal throttling under sustained load
- Power profile: Balanced (not performance mode)
- Background processes: Minimal (development environment)
- Benchmarks run on AC power
