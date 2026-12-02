# Private floor output exporter — work in progress

These tools prepare mainnet state immediately after height 2,700,000. They do
not implement a floor node, prove mining safety, or authorize publication.

## Inputs and trust

The preserved checkpoint is opened read-only. `build_cutoff_index.cpp` consumes
36-byte records (transaction hash, little-endian height), rejects heights above
2,700,000 and duplicate hashes, and writes sorted 32-byte hashes. Its input was
produced by the existing private transaction-height extraction. Missing hashes
cause output exclusion; therefore this stage is not a completeness proof.

`export_floor_outputs.cpp` strictly decodes output keys/values and retains rows
whose transaction hash belongs to that set. It writes 94-byte DGOUT001 records
using the layout in SnapshotCodec.cpp. DB iteration order is NOT canonical.
A nonzero row limit creates a bounded test only. Limit zero scans the section.

## Run order

1. Build and test the lookup and exporter. RocksDB from the current core build
   requires C++20 and matching library/header versions.
2. Verify input/tool receipts. Export to a new `.partial` file; never overwrite.
3. Require successful process exit, `PASS scope=full`, and saved SHA-256 before
   consuming the file. Presence or size alone is not completion.
4. Run `python3 sort_output_records.py INPUT NEW_OUTPUT NEW_SCRATCH_DIR`.
   Default runs contain one million records. Reserve space for the original,
   scratch runs and final output (roughly three times output size). Scratch is
   retained, never automatically deleted. There is no resume/overwrite mode.
5. Run `python3 verify_output_stream.py SORTED_OUTPUT > NEW_RECEIPT.json`.
   This independent parser checks framing, numeric order, per-amount contiguous
   indexes starting at zero, count and SHA-256. It does NOT prove raw-chain
   equivalence. Use only complete sorted sections, not arbitrary samples.
6. Compare with the separately reconstructed raw-block output stream before
   calling the output section verified. That reconstruction remains unfinished.

Errors leave partial files for inspection. Investigate the failure, then use a
new destination; do not relabel partial files as verified. Never silently skip
unknown encodings or malformed rows.

## Tests

`python3 output_key.py`

`python3 -m unittest test_output_value test_sort_output_records test_verify_output_stream`

`python3 test_cutoff_index.py /absolute/path/to/build-cutoff-index`

`test_export_fixture.cpp` creates a synthetic RocksDB fixture only in a new
specified directory. Its two-hash lookup retains two of three output rows. The
height-boundary tests belong to the cutoff builder, separately; the fixture
alone does not prove height extraction.

The full export runs manually in tmux; no scheduler, node watcher or Telegram
notification is required. Logs and exit/checksum receipts remain in the private
evidence directory. All full-data validation and final packaging remain open.
