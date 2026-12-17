# Bitcoin Blockchain Provenance (RegistrarObra)

This directory contains independent prior-art proofs anchored in the **Bitcoin mainnet** via [RegistrarObra](https://registrarobra.com.br) (OpenTimestamps / Merkle root anchoring) for **`dse-lgpd-zeroize-c17` (`ZND-16`)**.

## Bitcoin Mainnet Anchor Summary

| Field | Value |
| :--- | :--- |
| **Bitcoin Block** | `#980431` |
| **Block Timestamp** | `2026-12-16 16:11:14 UTC` (`16/12/2026 13:11:14 BRT`) |
| **Block Hash** | `0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615` |
| **Bitcoin Transaction (TXID)** | [`649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f`](https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f) |
| **Declared Author / Holder** | `R. Morbeck` (`Merun Labs Ltda · CNPJ 42.879.955/0001-00`) |

## Anchored Artifacts (`v1.0.0` Prior Art)

| Artifact | SHA-256 | Certificates | OpenTimestamps Proof |
| :--- | :--- | :--- | :--- |
| `ZND-16_Dead_Store_Elimination_LGPD_C17_EN.pdf` *(v1.0 EN)* | `229ce6d673ec11a0c21e9cf3b81c65a5b8bb49391f7d7e1f75ca588d09bbed32` | [`paper-en/`](paper-en/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-B89B12F9.ots`](ots/prova-blockchain-arquivo-B89B12F9.ots) |
| `ZND-16_Dead_Store_Elimination_LGPD_C17_PT-BR.pdf` *(v1.0 PT-BR)* | `2444f7dca88b2a6759dedb4b314fd1c3b7f3fc8205cd6a8d375b2c7c1fc8cd64` | [`paper-pt-br/`](paper-pt-br/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-4175C823.ots`](ots/prova-blockchain-arquivo-4175C823.ots) |
| `ZND-16_dse-lgpd-zeroize-c17_v1.0.0.zip` *(v1.0.0 source archive)* | `2a73112caa7d67e31749bc490b416ae5516c9a458d5e3ebad36c68398af8966a` | [`source-v1.0.0/`](source-v1.0.0/) (`en`) | [`ots/prova-blockchain-arquivo-E09A3C00.ots`](ots/prova-blockchain-arquivo-E09A3C00.ots) |

## Independent Verification (Zero Third-Party Trust Required)

### 1. Verify Online
- **Bitcoin Explorer (TX):** https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f
- **Bitcoin Explorer (Block):** https://mempool.space/block/0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615
- **RegistrarObra Public Portal:**
  - Paper EN: https://registrarobra.com.br/verificar?hash=229ce6d673ec11a0c21e9cf3b81c65a5b8bb49391f7d7e1f75ca588d09bbed32
  - Paper PT-BR: https://registrarobra.com.br/verificar?hash=2444f7dca88b2a6759dedb4b314fd1c3b7f3fc8205cd6a8d375b2c7c1fc8cd64
  - Source `v1.0.0`: https://registrarobra.com.br/verificar?hash=2a73112caa7d67e31749bc490b416ae5516c9a458d5e3ebad36c68398af8966a

### 2. Verify Independently via OpenTimestamps (`ots`)
```bash
# Requires opentimestamps-client (`pip install opentimestamps-client`)
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-B89B12F9.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 88d707d:paper/ZND-16_Dead_Store_Elimination_LGPD_C17_EN.pdf
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-4175C823.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 88d707d:paper/ZND-16_Dead_Store_Elimination_LGPD_C17_PT-BR.pdf
```

> **Version Provenance Note (`v1.0` Anchor vs. `v1.2` PDFs):** The SHA-256 digests and OpenTimestamps (`.ots`) proofs in this directory anchor the **initial `v1.0` release** prior to subsequent `v1.1`/`v1.2` academic revisions. To verify the `.ots` proofs against the exact anchored `v1.0` bytes, extract the `v1.0` file via `git show 88d707d:paper/<file>.pdf > /tmp/v10.pdf` (when present in repository history) or use the original `v1.0` Zenodo archival zip rather than passing the revised `v1.2` PDF in `paper/`.
