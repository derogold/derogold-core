"""Assemble a candidate only from the independently checked window receipts."""
import json,subprocess,struct,hashlib
from pathlib import Path
from consensus_record import encode,raw_block_digest
from raw_archive_envelope import decode_envelope
from raw_block_outputs import decode_block
H=2700000
work=json.loads(Path("difficulty-window-verified.json").read_text())["rows"]
sizes=json.loads(Path("reward-size-window-verified.json").read_text())["rows"]
if [r["height"] for r in work]!=list(range(H-60,H+1)):raise ValueError("work heights")
if [r["height"] for r in sizes]!=list(range(H-99,H+1)):raise ValueError("reward heights")
p=subprocess.run(["./stream-raw-blocks","archive-checkpoint-20261127/DB",str(H),str(H)],capture_output=True,check=True)
h,n=struct.unpack("<IQ",p.stdout[:12])
if h!=H or n!=len(p.stdout)-12:raise ValueError("raw frame")
blob,txs=decode_envelope(p.stdout[12:])
if decode_block(blob)["miner"]["height"]!=H:raise ValueError("anchor height")
record=encode(H,[r["timestamp"] for r in work],[r["cumulative_difficulty"] for r in work],[r["reward_size"] for r in sizes],raw_block_digest(blob))
for name,data in [("anchor-2700000.raw-block.bin",blob),("consensus-window-2700000.candidate.bin",record)]:
 with open(name,"xb") as f:f.write(data)
receipt=dict(status="candidate; final package still pending",bytes=len(record),record_sha256=hashlib.sha256(record).hexdigest(),raw_block_sha256=raw_block_digest(blob).hex(),timestamps=61,cumulative_difficulties=61,reward_sizes=100)
with open("consensus-window-candidate.json","x") as f:json.dump(receipt,f,indent=2)
print(json.dumps(receipt))
