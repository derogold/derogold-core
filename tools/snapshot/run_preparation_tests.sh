#!/bin/bash
# Local deterministic tool tests only; not mining/wallet/importer acceptance.
set -euo pipefail
cd "$(dirname "$0")"
python3 output_key.py
python3 -m unittest test_output_value test_sort_output_records test_verify_output_stream test_raw_transaction_outputs test_raw_transaction_hash test_raw_archive_envelope test_reconstruct_raw_outputs test_merge_extra test_historical_inclusion test_consensus_record test_stream_logical_root test_chunk_fixed_records test_encode_manifest
