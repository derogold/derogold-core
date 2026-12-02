"""Inventory bounded proof artifacts, explicitly not a completed package manifest."""
import hashlib,json,subprocess,sys
from pathlib import Path
FILES=["candidate-anchor-metadata.json","candidate-anchor-cache-rows.hex","difficulty-window-verified.json","reward-size-window-verified.json","consensus-window-candidate.json","consensus-window-2700000.candidate.bin","anchor-2700000.raw-block.bin","rebuilt-first1001-compare.log","raw-first10001-compare.log","historical-formats-v3.json","historical-inclusion-tests.log","preparation-suite.log","preparation-suite.exit","stream-root-tests.log","consensus-record-tests.log","floor-output-export.sha256","floor-output-export.exit","output-negative-fixtures-v1/fixtures.json","inclusion-mismatch-lineage.json"]
root=Path(sys.argv[1]);output=Path(sys.argv[2]);rows=[]
for name in FILES:
 path=root/name
 if path.stat().st_size>4*1024*1024:raise ValueError("artifact exceeds bounded catalog limit")
 data=path.read_bytes();rows.append(dict(path=name,bytes=len(data),sha256=hashlib.sha256(data).hexdigest()))
commit=subprocess.check_output(["git","-C",str(Path(__file__).resolve().parents[2]),"rev-parse","HEAD"],text=True).strip()
receipt=dict(schema="derogold-preparation-evidence-catalog-v1",status="INCOMPLETE; not a package acceptance receipt",tool_checkout_commit=commit,artifacts=rows,pending=["full raw reconstruction","complete independent output equality","canonical output structural verification","final manifest/chunks/root","final handoff review"],limitations=["artifact checksums attest saved bytes, not truth of claims","source files may include work newer than checkout commit; commit does not replace per-file receipts"])
with output.open("x") as f:json.dump(receipt,f,indent=2)
print(json.dumps(dict(artifacts=len(rows),status=receipt["status"])))
