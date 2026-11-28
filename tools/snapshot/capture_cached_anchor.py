"""Read saved checkpoint metadata for the private anchor; no RPC or node changes."""
import json,subprocess,hashlib
from pathlib import Path
heights=[0]+list(range(2699994,2700002))
prefix=bytes.fromhex("0111010101010201010401360c080566697273740a0436067365636f6e6406")
endian="little"
keys="".join(f"{i} {(prefix+h.to_bytes(4,endian)).hex()} {h}\n" for i,h in enumerate(heights))
rows=subprocess.check_output(["./probe-nine"],input=keys.encode()).splitlines()
if len(rows)!=9:raise ValueError("metadata row count")
fields=[("block_hash",b"\x0ablock_hash\x0a\x80",32),("timestamp",b"\x09timestamp\x05",8),("block_size",b"\x0ablock_size\x06",4),("cumulative_difficulty",b"\x15cumulative_difficulty\x05",8),("already_generated_coins",b"\x17already_generated_coins\x05",8),("already_generated_transactions",b"\x23already_generated_transaction_count\x05",8)]
parsed=[]
for height,row in zip(heights,rows):
 data=bytes.fromhex(row.decode());p=bytes.fromhex("0111010101010201010401360c18")
 if not data.startswith(p):raise ValueError("metadata prefix")
 offset=len(p);record={"height":height}
 for name,marker,size in fields:
  if data[offset:offset+len(marker)]!=marker:raise ValueError("field "+name)
  offset+=len(marker);value=data[offset:offset+size]
  if len(value)!=size:raise ValueError("truncated field")
  offset+=size;record[name]=value.hex() if name=="block_hash" else int.from_bytes(value,"little")
 if offset!=len(data):raise ValueError("trailing metadata")
 parsed.append(record)
headers=json.loads(Path("anchor-headers.json").read_text());header=next(b for b in headers if b["height"]==2700000)
anchor=next(b for b in parsed if b["height"]==2700000)
if (anchor["block_hash"],anchor["timestamp"])!=(header["hash"],header["timestamp"]):raise ValueError("saved header disagreement")
receipt=dict(rpc_block_size=header["block_size"],size_note="cache size and RPC block size are different fields; consensus size provenance requires verification",scope="candidate anchor metadata; not a completed manifest",genesis_hash=parsed[0]["block_hash"],anchor=anchor,anchor_previous_hash=header["prev_hash"],anchor_major_version=header["major_version"],anchor_minor_version=header["minor_version"],source_rows_sha256=hashlib.sha256(b"\n".join(rows)+b"\n").hexdigest())
Path("candidate-anchor-cache-rows.hex").write_bytes(b"\n".join(rows)+b"\n")
Path("candidate-anchor-metadata.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps(receipt))
