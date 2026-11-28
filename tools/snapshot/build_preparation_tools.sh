#!/bin/bash
# Reproduce tooling in a new directory; never overwrite active run binaries.
# args: matching RocksDB source root, built librocksdb.a, NEW output directory.
set -euo pipefail
rocks_source=$(realpath "$1")
rocks_library=$(realpath "$2")
output=$3
mkdir -m 700 "$output"
output=$(realpath "$output")
src=$(cd "$(dirname "$0")" && pwd)
for tool in export_floor_outputs stream_raw_blocks compare_rebuilt_outputs test_export_fixture; do
 g++ -O2 -std=c++20 "$src/$tool.cpp" -I"$rocks_source/include" "$rocks_library" -lzstd -lpthread -ldl -o "$output/$tool"
done
g++ -O2 -Wall -Wextra -Werror -std=c++17 "$src/build_cutoff_index.cpp" -o "$output/build_cutoff_index"
gcc -O3 -Wall -Wextra -Werror -shared -fPIC "$src/fast_raw_hash.c" -lnettle -o "$output/fast_raw_hash.so"
sha256sum "$src"/*.cpp "$src"/*.c "$src"/*.py > "$output/source.sha256"
sha256sum "$rocks_library" > "$output/rocksdb-library.sha256"
( cd "$output"; sha256sum export_floor_outputs stream_raw_blocks compare_rebuilt_outputs test_export_fixture build_cutoff_index fast_raw_hash.so > binaries.sha256 )
