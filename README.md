# dse-lgpd-zeroize-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305930.svg)](https://doi.org/10.5281/zenodo.25305930)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact for ZND-16:** *"Dead-Store Elimination in Optimizing C17 Compilers and Deterministic RAM Erasure Under Data Protection Law (LGPD)"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 artifact providing empirical disassembly and timing evidence of compiler **Dead-Store Elimination (DSE)** under Brazil's LGPD (Law No. 13.709/2018, Arts. 16 and 46):
1. **Static Disassembly Proof (`dumpbin /disasm`):** `erase_naive_memset_64` emits **0** erasure stores before `ret` (`49/96` residual non-zero stack bytes), whereas `volatile_u8`, `volatile_u64`, and `SecureZeroMemory` emit explicit scrubbing stores (`22/96` stack canary baseline).
2. **64-Byte Secret Lifecycle (`ABBA r=15`):** `volatile_u64` adds only **`+4.49 ns` (`+3.1%`, `rIQR = 3.90%`)** over the elided baseline.
3. **Class C Crossover (`64 B` to `64 KiB`):** `volatile_u64` wins up to `256 B` (`3.91 ns` vs. `23.68 ns` for `rep stosb`), while ERMS `rep stosb` (`SecureZeroMemory`) dominates at `>= 1 KiB` (`540.38 ns` = `121.3 GB/s` at `64 KiB`).

## Quick Reproduction

### Linux / macOS (GCC or Clang)
```bash
make test
```

### Windows (MSVC x64 Developer Command Prompt)
```bat
build_msvc.bat
```

## Reference Results (`MSVC 19.50 x64 /O2`, `r = 15` ABBA, Parity `0x87df51bd`)

| Buffer Size | `volatile_u8` (ns) | `volatile_u64` (ns) | `OS rep stosb` (ns) | Winner |
| :--- | :---: | :---: | :---: | :--- |
| `64 B` | `19.45` | **`3.91`** (`16.4 GB/s`) | `23.68` | **`volatile_u64`** (`6.06x`) |
| `256 B` | `111.34` | **`13.33`** (`19.2 GB/s`) | `30.94` | **`volatile_u64`** (`2.32x`) |
| `1,024 B` | `416.32` | `73.72` | **`42.05`** (`24.4 GB/s`) | **`OS rep stosb`** (`1.75x`) |
| `4,096 B` | `1,060.48` | `140.11` | **`57.88`** (`70.8 GB/s`) | **`OS rep stosb`** (`2.42x`) |
| `16,384 B` | `4,076.04` | `513.00` (`31.9 GB/s`) | **`152.20`** (`107.6 GB/s`) | **`OS rep stosb`** (`3.37x`) |
| `65,536 B` | `17,057.09` | `2,109.88` (`31.1 GB/s`) | **`540.38`** (`121.3 GB/s`) | **`OS rep stosb`** (`3.90x`) |

## Companion Papers & Provenance

- **Bilingual Preprints (`CC BY 4.0`):** [`paper/ZND-16_Dead_Store_Elimination_LGPD_C17_EN.pdf`](paper/ZND-16_Dead_Store_Elimination_LGPD_C17_EN.pdf) (`EN`) · [`paper/ZND-16_Dead_Store_Elimination_LGPD_C17_PT-BR.pdf`](paper/ZND-16_Dead_Store_Elimination_LGPD_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and formal proofs were executed deterministically on real hardware and are independently reproducible with the build/test scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.

## v1.2.0 Dual-Silicon Update (ACM/USENIX AE Guidelines)
- **Bare-Metal Linux v1.2 (`Intel Arrow Lake / GCC 15.2.0`, [`results/linux_arrow_lake_v12.txt`](results/linux_arrow_lake_v12.txt)):** Uses real glibc `explicit_bzero`, non-zero secret bytes (`0x21..0xFC`, parity `0x7cbaecc5`), and explicit `512 B` and `768 B` crossover points. 64 B lifecycle overhead: `vol_u64 = 1.011x (+0.55 ns, rIQR 1.69%)`, `explicit_bzero = 1.016x (+0.71 ns, rIQR 2.02%)`. Across `64 B–64 KiB` (`rIQR <= 3.12%`), `volatile_u64` ties `explicit_bzero` at `64 B` (`0.97 ns` vs. `0.97 ns`), while `explicit_bzero` leads from `256 B` (`1.58 ns` vs. `6.97 ns`) and reaches **`295.2 GB/s`** at `16 KiB` (`55.51 ns`).
