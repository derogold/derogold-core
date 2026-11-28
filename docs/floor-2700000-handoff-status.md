# Mainnet floor 2,700,000 — private research handoff, 28 November 2026

State is immediately after block 2,700,000; the first block to validate is 2,700,001. DeroGold’s archive is the source of truth. A later checkpoint of the same database is a useful cross-check, not an independent chain history. For the final extraction check, derive the same logical records by a separate path from archived blocks. No outside archive is required. No public floor release or activation is authorized.

## Measured progress
One of the two historical transaction sections is verified (50% by file count, not elapsed effort or consensus readiness).
- Spent keys: 620,750,520 records (27,313,022,880 canonical bytes). Excluded 2,693,311 later records in the advanced archive. Complete decoded streams matched. One malformed legacy entry had already been found during extraction, before the comparison; its height 225,948 was established by raw transaction evidence and the reverse index. Permit only that exact entry/value. Zero new mismatches. Receipt SHA-256: 10fc37ffaab92a43ceb73115e7fe90e42fd107193548ae80104aea79901f1bd4.
- Outputs: all 679,101,822 source key/value rows matched the corresponding archive rows, including records after the floor. This establishes source-row agreement, not cutoff selection, canonical ordering or completeness of an independent raw-block reconstruction. No new output mismatch. Across the two comparisons: 1,299,852,342 records; these are two different row types and scopes.
- Spec: DGSTATE1 identifies logical state independently of packaging. Anchor, record layout, ordering, limits and rejection rules are documented in consensus-snapshot-v1.md and consensus-floor-acceptance.md. Repackaging invariance vector and cryptotest passed.
- Boundary evidence: header continuity at H-1/H/H+1; timestamp rule passed for the 51 checked blocks through H+1. Reconstructed H+1 difficulty 7,339,552 matches the chain. The later H+2 work and emission checks are recorded on Kobe; the calculated H+2 emission equals the archived supply delta (487,012,025 atomic units). An emission match alone does not verify full miner payout.
- Historical fixture at 225,948: nine miner outputs total 1,160,415,823 atomic units; fees 3,300; payout less fees and supply delta both give 1,160,412,523. These are bounded checks, not proof of every record.

## Next work and stopping rule
1. Select all outputs created through H inclusive, including spent decoys. Order numerically by amount and global output index. Check targeted boundary and exceptional cases during extraction.
2. Once, compare the complete canonical output section against a separately derived archive-block stream. Record counts, bytes, hashes, source lineage, tool revisions and reproducible commands. Investigate historical examples if they explain a discrepancy.
3. Assemble both verified sections plus anchor/required consensus context, manifest, logical root and package checksum. Deliver privately. Until then there is no completed floor package or final root.

Leo narrowed the **data handoff**: no extended sync/mining/wallet test campaign as a prerequisite to delivering the files. Keep the acceptance criteria for implementation. Before activation, a fresh floor node must sync to the archive chain and mine blocks accepted by an unchanged full node; a home user must be able to receive, restore and spend post-floor funds. Legacy recovery is via a full archive scan and optional self-payment. Pre-floor coins do not expire. No user funds needed in tests.

## Evidence and separate operations
Kobe evidence directory: /data-nvme3/private-floor-research-2700000. See floor-evidence-receipt-v1.json, archive-v6.result, images-archive-v6.log, output-compare-v2.log/.exit/.sha256 and the boundary fixture scripts. From that directory run sha256sum -c output-compare-v2.sha256 to verify the saved output comparator receipt. See consensus-floor-history-2026-11-27.md for extraction lineage and repair details.

Public bootstrap (separate deliverable): the DB archive ending at block 2,973,819 restored and caught up to the matching reference hash at 2,999,033. Published and checked by external byte-range request; old public file removed and retained privately for rollback. Leo cancelled the redundant second offline restore. The live private archive status endpoint has timed out; last detected block is not a verified current tip. Saved checkpoint reads remain usable. Automated Telegram notifications were muted; status is on request.
