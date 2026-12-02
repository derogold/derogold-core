# DeroGold v1.0.3.0

## Critical rewind repair

- Fixed `--rewind-to-height` retaining the removed chain tail as an invalid
  alternative child in the same daemon process.
- A rewound node can now accept replacement blocks and continue synchronizing
  immediately. This fixes the stall at the rewind boundary and the associated
  `unordered_map::at` failure.
- Added a RocksDB-backed regression that rewinds a short chain, verifies the
  discarded tail is detached, and appends a replacement block without
  restarting the process.

## Verified compact history floor

- Fresh nodes now default to the verified compact floor at height 2,700,000.
- Linux packages and the daemon container include the ready-database restore
  helper and snapshot importer.
- The restore downloads immutable chunks, verifies them, extracts into private
  staging, and activates the database only after the complete restore passes.
- Existing databases are opened as-is and are never replaced automatically.
- Use `--sync-from-height=0` with an empty data directory to perform a
  traditional full-history sync from genesis.

## Daemon and operations

- Includes the v1.0.2.1 pre-fork peer migration fix: legacy peers are accepted
  only while the local validated tip is below fork height 3,000,000.
- Added configuration control for periodic full-database compaction.
- Fixed detailed block queries in explorer daemon mode.
- Ships the verified floor-state importer used to validate compact history.

## Upgrade notes

- Node operators can replace the binary and keep the existing data directory.
- A fresh default installation needs roughly 100 GB free while restoring the
  ready database; the activated compact database is about 46 GB at publication
  time.
- Full-history archive nodes should explicitly set `--sync-from-height=0` when
  creating a new database.
