"""Deterministic uncompressed staging chunks; not a final package manifest.

Only fixed-size output/key-image sections. Caller must supply a verified source.
No overwrite/resume; errors leave partial staging for inspection.
"""
import hashlib,json,os
from pathlib import Path
FORMATS={"outputs":(94,b"DGOUT001"),"key-images":(44,b"DGKI0001")}

def chunk(source,destination,section,expected_count,records_per_chunk=1000000):
 if section not in FORMATS or expected_count<1 or records_per_chunk<1:raise ValueError("chunk arguments")
 if records_per_chunk>1000000:raise ValueError("chunk bound")
 size,magic=FORMATS[section];source=Path(source);root=Path(destination)
 if source.stat().st_size!=size*expected_count:raise ValueError("source size/count mismatch")
 root.mkdir(mode=0o700);descriptors=[];count=0;logical=hashlib.sha256()
 with source.open("rb") as stream:
  while count<expected_count:
   n=min(records_per_chunk,expected_count-count);name=f"{section}-{len(descriptors):06d}.bin";digest=hashlib.sha256()
   with (root/name).open("xb") as out:
    for _ in range(n):
     record=stream.read(size)
     if len(record)!=size or record[:8]!=magic:raise ValueError("record framing")
     out.write(record);digest.update(record);logical.update(record)
    out.flush();os.fsync(out.fileno())
   descriptors.append(dict(index=len(descriptors),path=name,records=n,bytes=n*size,sha256=digest.hexdigest()));count+=n
  if stream.read(1):raise ValueError("source grew during chunking")
 receipt=dict(status="uncompressed staging only; not approved package",section=section,records=count,bytes=count*size,logical_sha256=logical.hexdigest(),chunks=descriptors)
 with (root/"chunks.json").open("x") as f:json.dump(receipt,f,indent=2)
 return receipt
