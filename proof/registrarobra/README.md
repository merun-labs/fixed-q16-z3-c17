# Bitcoin Blockchain Provenance (RegistrarObra)

This directory contains independent prior-art proofs anchored in the **Bitcoin mainnet** via [RegistrarObra](https://registrarobra.com.br) (OpenTimestamps / Merkle root anchoring) for **`fixed-q16-z3-c17` (`ZND-12`)**.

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
| `ZND-12_Fixed_Point_Q16_Z3_Verification_C17_EN.pdf` *(v1.0 EN)* | `73fd8afcba34cb5ce3c35c918c4dcd637a24d4f8b70394a06e926f68bcd4be54` | [`paper-en/`](paper-en/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-D9B2671B.ots`](ots/prova-blockchain-arquivo-D9B2671B.ots) |
| `ZND-12_Ponto_Fixo_Q16_Verificacao_Z3_C17_PT-BR.pdf` *(v1.0 PT-BR)* | `ba439b630c9bcb545058f8c9954fb0e043a2280ad373ed41a54acebdc21fd203` | [`paper-pt-br/`](paper-pt-br/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-6704F506.ots`](ots/prova-blockchain-arquivo-6704F506.ots) |
| `ZND-12_fixed-q16-z3-c17_v1.0.0.zip` *(v1.0.0 source archive)* | `7193ea768e096c1294cb4b4ef843c8d7e589f7a03250d4bec475adc7f30d1cc2` | [`source-v1.0.0/`](source-v1.0.0/) (`en`) | [`ots/prova-blockchain-arquivo-AC99D783.ots`](ots/prova-blockchain-arquivo-AC99D783.ots) |

## Independent Verification (Zero Third-Party Trust Required)

### 1. Verify Online
- **Bitcoin Explorer (TX):** https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f
- **Bitcoin Explorer (Block):** https://mempool.space/block/0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615
- **RegistrarObra Public Portal:**
  - Paper EN: https://registrarobra.com.br/verificar?hash=73fd8afcba34cb5ce3c35c918c4dcd637a24d4f8b70394a06e926f68bcd4be54
  - Paper PT-BR: https://registrarobra.com.br/verificar?hash=ba439b630c9bcb545058f8c9954fb0e043a2280ad373ed41a54acebdc21fd203
  - Source `v1.0.0`: https://registrarobra.com.br/verificar?hash=7193ea768e096c1294cb4b4ef843c8d7e589f7a03250d4bec475adc7f30d1cc2

### 2. Verify Independently via OpenTimestamps (`ots`)
```bash
# Requires opentimestamps-client (`pip install opentimestamps-client`)
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-D9B2671B.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 6ce43dc:paper/ZND-12_Fixed_Point_Q16_Z3_Verification_C17_EN.pdf
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-6704F506.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 6ce43dc:paper/ZND-12_Ponto_Fixo_Q16_Verificacao_Z3_C17_PT-BR.pdf
```

> **Version Provenance Note (`v1.0` Anchor vs. `v1.2` PDFs):** The SHA-256 digests and OpenTimestamps (`.ots`) proofs in this directory anchor the **initial `v1.0` release** prior to subsequent `v1.1`/`v1.2` academic revisions. To verify the `.ots` proofs against the exact anchored `v1.0` bytes, extract the `v1.0` file via `git show 6ce43dc:paper/<file>.pdf > /tmp/v10.pdf` (when present in repository history) or use the original `v1.0` Zenodo archival zip rather than passing the revised `v1.2` PDF in `paper/`.
