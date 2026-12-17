# fixed-q16-z3-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305937.svg)](https://doi.org/10.5281/zenodo.25305937)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![Proofs: Z3 SMT](https://img.shields.io/badge/Proofs-Z3%20SMT-2E7D32.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact for ZND-12:** *"Formally Verified Q16.16 Fixed-Point Saturating Arithmetic in ISO C17 with Z3 SMT Proofs"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A reproducible ISO C17 + Z3 SMT verification suite for bit-exact, zero-floating-point `Q16.16` saturating arithmetic:
1. **Formal Z3 5.5.0 Proofs (`verify_q16_z3.py`, `437.9 ms` total):**
   - `[0]` **`SAT` (`55.6 ms`)**: explicit sign-flip counterexample against naive 32-bit Q16 multiplication (`a = 1,610,612,735`, `b = 1,947,384,563`).
   - `[1a]`–`[4]` **`5/5 UNSAT`**: exhaustive `int64` overflow-freedom over $2^{64}$ pairs and $2^{96}$ triples, exact `>> 16` == `floor(x / 2^16)` over all $2^{64}$ `int64` states, `q16_lerp_exact` monotonicity/bounds/endpoints, and 3-tap normalized FIR overflow freedom.
2. **Zero-FP Disassembly & Accuracy (`q16_bench.c`):** `fir3_q16_sat` emits **`38` insns with `0` FP/DIV/CHK/VEX/EVEX** and max error `7.63e-6` (`<= 0.5 LSB`) on `N = 65,536` samples.
3. **Honest Desktop Class B/C Trade-Off (`ABBA r=15`):** scalar saturating `Q16.16` runs at `1.543 ns/sample` vs. `0.764 ns/sample` for hardware `FP64` (`0.50x`, `rIQR = 2.99%`).

## Quick Reproduction

### Linux / macOS (GCC/Clang + Python 3 + `z3-solver`)
```bash
make test
```

### Windows (MSVC x64 Developer Command Prompt + Python 3 + `z3-solver`)
```bat
build_msvc.bat
```

## Reference Results (`Z3 5.5.0` + `MSVC 19.50 x64 /O2`, `r = 15` ABBA)

| Check / Kernel | Domain / Metric | Result | Time / Latency |
| :--- | :--- | :---: | :---: |
| `Z3 [0]` Naive 32-bit Q16 mul | $2^{64}$ pairs | **`SAT` (Witness found)** | `55.6 ms` |
| `Z3 [1a..4]` All 5 saturating theorems | $2^{64}$–$2^{96}$ states | **`5/5 UNSAT` (Proved)** | `382.3 ms` |
| `fir3_fp64_ref` (Hardware FPU) | `23` insns (`7` FP) | Reference (`0` err) | `0.764 ns/sample` (`rIQR 4.58%`) |
| **`fir3_q16_sat` (Zero-FP C17)** | **`38` insns (`0` FP/DIV/CHK)** | **`<= 0.5 LSB` (`7.63e-6`)** | **`1.543 ns/sample` (`0.50x`, `rIQR 3.47%`)** |

## Companion Papers & Provenance

- **Bilingual Preprints (`CC BY 4.0`):** [`paper/ZND-12_Fixed_Point_Q16_Z3_Verification_C17_EN.pdf`](paper/ZND-12_Fixed_Point_Q16_Z3_Verification_C17_EN.pdf) (`EN`) · [`paper/ZND-12_Ponto_Fixo_Q16_Verificacao_Z3_C17_PT-BR.pdf`](paper/ZND-12_Ponto_Fixo_Q16_Verificacao_Z3_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and formal proofs were executed deterministically on real hardware and are independently reproducible with the build/test scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.

## v1.2.0 Dual-Silicon Update (ACM/USENIX AE Guidelines)
- **Bare-Metal Linux v1.2 Verification ([`results/linux_arrow_lake_v12.txt`](results/linux_arrow_lake_v12.txt)):** `fir3_q16_sat` certified `34 insns, 0 FP/DIV/CHK/EVEX (PASS)`, `CORNER_CASES_OK`, and `0.47×` (`rIQR 2.72% [PASS]`), confirming the Zen 2 / Arrow Lake `~0.5×` Class-B/C scalar ceiling.
