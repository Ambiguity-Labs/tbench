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

## Layout convention

Agent writes a JSON deliverable under `/out/`. Verifier compares to a hidden reference within a small numeric tolerance. Internet is not required for these packets.
