# Ambiguity Labs — Terminal-Bench task catalog

Harbor-style agent tasks for evaluation and licensing samples.

Each task under `tasks/<slug>/` follows the Terminal-Bench / Harbor layout:

- `instruction.md` — agent-facing brief
- `task.toml` — metadata and resources
- `environment/` — container + client packet
- `solution/` — reference (oracle) solution
- `tests/` — deterministic RewardKit grader (numeric compare)

## Tasks

| Slug | Domain | What the agent closes |
|---|---|---|
| `hospital-energy-savings` | Energy / M&V | Meridian General Option C monthly savings report |
| `wholesale-iso-settlement` | Power markets | LSE monthly ISO settlement for one account |
| `hplc-peak-purity` | Analytical chemistry | HPLC peak purity / impurity report |
| `seismic-catalog-qc` | Geophysics | Earthquake catalog QC and magnitude recompute |
| `rnaseq-contrast-filter` | Bioinformatics | DEG contrast filter from count + design tables |
| `saas-revenue-waterfall` | Finance (ASC 606) | Brightline PLATFORM-PRO revenue waterfall |
| `ndc-claim-reconciliation` | Healthcare ops | Pharmacy NDC claim vs invoice reconciliation |
| `tolerance-stackup` | Mechanical engineering | GD&T tolerance stack-up for a shaft assembly |
| `microwave-link-budget` | RF / electrical | Point-to-point microwave link budget |
| `trial-sae-coding` | Clinical research | SAE coding and expectedness from a case packet |
| `room-acoustics-iso3382` | Acoustics | ISO 3382-1 room parameters from a raw sweep recording |
| `spi-flash-forensics` | Embedded / hardware | Firmware image recovered from a logic-analyser SPI-NOR capture |
| `qnmr-bruker-purity` | Analytical chemistry (NMR) | qNMR purity assay from raw Bruker FIDs |
| `kinetics-global-analysis` | Physical chemistry | Global fit of A→B→C kinetics from UV-vis spectra |
| `asteroid-orbit-determination` | Astrodynamics | Orbit determination from astrometric observations |
| `sos-certificates` | Mathematics | Exact rational sum-of-squares certificates |
| `cdcl-drat-solver` | Coding / SAT | CDCL SAT solver with DRAT proof output |
| `lockfree-queue-debug` | Debugging / concurrency | Fix a multi-file lock-free MPMC ring (C11 atomics) |
| `crash-consistent-kvstore` | Software engineering / storage | Make a log-structured KV store crash-safe |
| `cad-flange-from-dxf` | CAD | Watertight STL of a flange from a 2-D DXF drawing |

## Layout convention

Agent writes a JSON deliverable under `/out/`. Verifier compares to a hidden reference within a small numeric tolerance. Internet is not required for these packets.

The ten tasks from `room-acoustics-iso3382` to `cad-flange-from-dxf` include code deliverables (a SAT solver, a fixed C library, a crash-safe store, an STL mesh) as well as reports. Each task's `README.md` documents its verification method and references. Grading is binary: every check must pass. Tests for coding, debugging and software-engineering tasks are deterministic (exact checks, seeded schedules, CPU-time limits). Only the measurement-based science tasks and the CAD task use numeric tolerances.
