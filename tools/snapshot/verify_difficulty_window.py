"""Verify cached 61-block retarget inputs against saved linked header evidence."""
import json,subprocess,hashlib
from pathlib import Path
H=2700000;heights=list(range(H-60,H+1));endian="little"
prefix=bytes.fromhex("0111010101010201010401360c080566697273740a0436067365636f6e6406")
headers={h["height"]:h for h in json.loads(Path("anchor-headers.json").read_text())}
rows=[]
for offset in range(0,61,9):
 batch=heights[offset:offset+9];padded=batch+[batch[-1]]*(9-len(batch))
 keys="".join(f"{i} {(prefix+h.to_bytes(4,endian)).hex()} {h}\n" for i,h in enumerate(padded))
 values=subprocess.check_output(["./probe-nine"],input=keys.encode()).splitlines()
 if len(values)!=9:raise ValueError("row count")
 for height,value in zip(batch,values):
  data=bytes.fromhex(value.decode());record={"height":height}
  for name,tag,size in [("hash",b"\x0ablock_hash\x0a\x80",32),("timestamp",b"\x09timestamp\x05",8),("cumulative_difficulty",b"\x15cumulative_difficulty\x05",8)]:
   if data.count(tag)!=1:raise ValueError("field ambiguity")
   raw=data.split(tag)[1][:size]
   if len(raw)!=size:raise ValueError("truncated field")
   record[name]=raw.hex() if name=="hash" else int.from_bytes(raw,"little")
  header=headers[height]
  if (record["hash"],record["timestamp"])!=(header["hash"],header["timestamp"]):raise ValueError("header mismatch")
  if rows:
   if header["prev_hash"]!=rows[-1]["hash"]:raise ValueError("linkage")
   if record["cumulative_difficulty"]-rows[-1]["cumulative_difficulty"]!=header["difficulty"]:raise ValueError("work delta")
  rows.append(record)
s=[max(-1200,min(1800,b["timestamp"]-a["timestamp"])) for a,b in zip(rows,rows[1:])]
L=sum(i*t for i,t in enumerate(s,1));work=rows[-1]["cumulative_difficulty"]-rows[0]["cumulative_difficulty"]
previous=headers[H]["difficulty"]
if L<=0:raise ValueError("unsupported retarget branch")
difficulty=max(previous*67//100,min(previous*150//100,work*300*61*99//(200*L)))
if sum(s[-3:])<240:difficulty=max(difficulty,previous*108//100)
if difficulty!=headers[H+1]["difficulty"]:raise ValueError("next difficulty mismatch")
receipt=dict(scope="cached work/timestamps match linked headers and H+1 retarget",rows=rows,next_difficulty=difficulty,source_headers_sha256=hashlib.sha256(Path("anchor-headers.json").read_bytes()).hexdigest())
Path("difficulty-window-verified.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps(dict(blocks=len(rows),next_difficulty=difficulty,status="PASS")))
