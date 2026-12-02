# Floor 2,700,000 development acceptance contract

Status: frozen for implementation on the development branch. This document does not authorize a release or public floor package.

## Immutable identity

- Network: DeroGold mainnet; exact genesis hash from the reference archive/export receipt.
- State point: immediately after block height `2700000`.
- Anchor block hash: `088438ac255023638252a926c0ff4177a90224a90453d5764902d1f844e3394c`.
- First normally validated block: `2700001`.
- Node metadata: `node_mode=snapshot`, `history_floor=2700000`, `consensus_valid_from=2700001`, format `derogold-consensus-snapshot-v1`, and the compiled approved logical root.
- The approved logical root is package-independent. URLs, mirror names, paths, compression, compressed hashes, signatures, source host and creation time cannot alter it.

## Required private fixtures

The exporter must produce deterministic fixtures and receipts for:

1. Anchor block `2700000`, its predecessor and blocks through `2700001`.
2. Complete output records through the anchor, including spent decoys, with low/median/high amounts and global indexes, coinbase and ordinary transaction outputs, zero/nonzero unlock times and output-index boundaries.
3. Complete spent key-image records through the anchor, including the recovered key image `d16debe42301e5a55a1367dd2c1e92589cd8f1dd56f45b3517f5a220ec207589` at height `225948`, plus first/last lexical records and spends immediately around the floor.
4. Exact timestamp, cumulative-difficulty and block-size lookback windows used to validate and mine block `2700001`; already-generated coins and transaction counters at the anchor.
5. Reference transactions exercising old ring members, already-spent images, unlock-time boundaries, invalid signatures, duplicate images and missing outputs.
6. Reference block templates and accepted blocks at `2700001`, `2999999`, `3000000`, `3000001`, and current post-fork tip, captured from an archive node and compared at identical parent/mempool state.
7. Reorg fixtures: accepted branch entirely above H; rejected branch whose fork point is H or lower; restart after an above-floor reorg.
8. Corrupt packages: wrong network/genesis/anchor/root, unsupported version, truncated and trailing bytes, missing/duplicate/reordered records and chunks, path traversal, oversized counts/sizes, compressed-hash mismatch, logical-hash mismatch and decompression bomb.

Every fixture has canonical input bytes, expected result/error code, exporter/verifier commit, SHA-256 receipt and provenance. Private transaction-bearing fixtures stay private until reviewed for disclosure.

## Acceptance tests

### Exporter and verifier
- Two independent archive sources or one archive plus a genesis replay yield identical section counts and logical root. Copies/checkpoints of one database do not satisfy independence.
- Every output tuple and every spent key image plus spend height compares exactly, not by totals or samples.
- Re-running an exporter at the same state with the same format yields identical logical bytes and root; chunking/compression changes leave the root unchanged.
- The verifier checks all bytes before database mutation and rejects every corrupt-package fixture fail-closed.

### Import and recovery
- Import is allowed only into a fresh database or isolated staging database. It never mutates an existing full or snapshot DB in place.
- Interrupted download/import at every durable phase leaves the previous DB usable; resume or clean restart is deterministic.
- Imported native indexes read back to the same canonical records/root before atomic promotion.
- Restart preserves explicit snapshot metadata and refuses a legacy synthetic-anchor DB.

### Consensus parity
- Archive and snapshot nodes fed identical post-H blocks agree on accept/reject, top hash, height, cumulative difficulty, next difficulty, reward, emission counters and transaction pool result.
- Mining templates at the specified heights match consensus fields at identical parent/mempool state; a block mined against either node is accepted by both.
- Old ring members resolve normally; already-spent and duplicate key images reject normally; no missing-history validation bypass exists.
- Reorgs above H behave identically. A reorg requiring block H or earlier fails explicitly without corrupting state.

### P2P, RPC and wallet boundary
- Sparse-chain synchronization starts from the real trusted anchor and requests `2700001` onward. The node never fabricates or advertises pre-floor raw blocks.
- Pre-floor raw block/transaction RPC calls return a stable historical-data-unavailable error. State-backed consensus lookups remain available internally.
- Wallet scanning explicitly requested below H is not silently clamped: it reports that an archive node is required. Scanning from H discovers matching post-floor outputs on archive and snapshot nodes.
- Status exposes snapshot mode, floor, approved root and unavailable raw-history range.

### Release gate
- Development tests and private artifacts may be completed before the fork. No floor release occurs before height 3,000,000 has passed, post-fork parity has been observed, and the release review explicitly approves the root and package.

## Handoff evidence

Implementation begins only when the private handoff contains: frozen schema and parser limits; exporter/verifier source; independently reproduced counts/root; immutable chunks plus manifest receipts; all fixtures above; executable acceptance tests or exact test skeletons; measured sizes; reproducible commands; source provenance; and a deviation log with no unresolved consensus-critical discrepancy.
