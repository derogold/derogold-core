#!/bin/bash
# Run only after reconstruction and canonical verification complete.
# args: EVIDENCE_DIRECTORY NEW_SCRATCH_DIRECTORY NEW_RECEIPT
set -euo pipefail
umask 077
src=$(cd "$(dirname "$0")" && pwd)
cd "$1"
scratch=$2
receipt=$3
python3 - "$scratch" "$receipt" <<'PY'
import json,sys,shutil
from pathlib import Path
for name in ("raw-full-v3-reconstruction.exit","floor-output-sort.exit"):
 if Path(name).read_text().strip()!="0":raise ValueError("stage not successful: "+name)
proof=json.loads(Path("floor-output-sorted-structure.json").read_text())
if proof["structural_check"]!="PASS":raise ValueError("canonical verification incomplete")
source=Path("raw-full-v3-outputs.partial");canonical=Path("outputs-h2700000.sorted.partial")
if source.stat().st_size!=canonical.stat().st_size or canonical.stat().st_size!=proof["bytes"]:raise ValueError("complete section size mismatch")
if Path(sys.argv[1]).exists() or Path(sys.argv[2]).exists() or Path(sys.argv[2]+".comparison").exists():raise FileExistsError("comparison destinations must be new")
if shutil.disk_usage(Path(sys.argv[1]).parent).free<source.stat().st_size+32*1024**3:raise ValueError("insufficient comparison scratch reserve")
if not Path("raw-full-v3-outputs.sha256").read_text().strip():raise ValueError("missing reconstruction checksum")
PY
# Source proofs must remain consistent with the completed jobs.
sha256sum -c raw-full-v3-tools.sha256
sha256sum -c floor-output-sort-tools.sha256
python3 "$src/compare_reconstruction_parallel.py" raw-full-v3-outputs.partial outputs-h2700000.sorted.partial "$scratch" "$receipt.comparison"
python3 - "$receipt" <<'PY'
import json,sys
from pathlib import Path
result=json.loads(Path(sys.argv[1]+".comparison").read_text())
expected=json.loads(Path("floor-output-sorted-structure.json").read_text())
if result["status"]!="PASS" or any(result[k]!=expected[k] for k in ("bytes","records")):raise ValueError("comparison count mismatch")
if result["canonical_sha256"]!=expected["sha256"]:raise ValueError("canonical source changed since structural verification")
result["canonical_receipt_identity"]="PASS"
with Path(sys.argv[1]).open("x") as out:json.dump(result,out,indent=2)
print("PASS full output equality and canonical receipt identity; package approval still separate")
PY
