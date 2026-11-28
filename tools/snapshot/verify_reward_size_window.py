"""Reproduce reward-window sizes from raw transactions, not RPC blob size."""
import json,struct,subprocess,statistics,hashlib
from pathlib import Path
from raw_archive_envelope import decode_envelope
from raw_block_outputs import decode_block
H=2700000
prefix=bytes.fromhex("0111010101010201010401360c080566697273740a0436067365636f6e6406")
heights=list(range(H-99,H+1));metadata={};endian="little"
for offset in range(0,len(heights),9):
 batch=heights[offset:offset+9];padded=batch+[batch[-1]]*(9-len(batch))
 keys="".join(f"{i} {(prefix+h.to_bytes(4,endian)).hex()} {h}\n" for i,h in enumerate(padded))
 rows=subprocess.check_output(["./probe-nine"],input=keys.encode()).splitlines()
 if len(rows)!=9:raise ValueError("row count")
 for h,row in zip(batch,rows):
  data=bytes.fromhex(row.decode());tag=b"\x0ablock_size\x06"
  if data.count(tag)!=1:raise ValueError("size field ambiguity")
  metadata[h]=int.from_bytes(data.split(tag)[1][:4],"little")
p=subprocess.run(["./stream-raw-blocks","archive-checkpoint-20261127/DB",str(H-99),str(H)],capture_output=True,check=True)
data=p.stdout;pos=0;results=[]
for expected in heights:
 h,n=struct.unpack_from("<IQ",data,pos);pos+=12
 if h!=expected:raise ValueError("height ordering")
 blob,txs=decode_envelope(data[pos:pos+n]);pos+=n;b=decode_block(blob)
 size=len(b["miner"]["raw"])+sum(map(len,txs))
 if size!=metadata[h]:raise ValueError("reward size disagreement at "+str(h))
 results.append(dict(height=h,reward_size=size,raw_block_bytes=len(blob)))
if pos!=len(data):raise ValueError("trailing frames")
receipt=dict(scope="100 reward sizes through H; raw transaction lengths equal cache",start=H-99,end=H,median=statistics.median([r["reward_size"] for r in results]),rows=results,raw_frames_sha256=hashlib.sha256(data).hexdigest())
Path("reward-size-window-verified.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps({k:v for k,v in receipt.items() if k!="rows"}))
