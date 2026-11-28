"""Bounded direct compression of verified fixed records; no uncompressed staging.
Caller supplies trusted count/hash. Does not approve a snapshot or logical root.
Failures retain partial compressed outputs but produce no acceptance receipt.
"""
import hashlib,json,subprocess
from pathlib import Path
from chunk_fixed_records import FORMATS
from verify_compressed_chunk import verify

def compress(source,destination,section,expected_count,expected_hash,records_per_chunk=1000000):
 if section not in FORMATS or expected_count<1 or not 1<=records_per_chunk<=1000000:raise ValueError("arguments")
 if len(expected_hash)!=64 or any(c not in "0123456789abcdef" for c in expected_hash):raise ValueError("expected hash")
 size,magic=FORMATS[section];source=Path(source);root=Path(destination)
 if source.stat().st_size!=size*expected_count:raise ValueError("source size")
 root.mkdir(mode=0o700);count=0;digest=hashlib.sha256();chunks=[]
 with source.open("rb") as stream:
  while count<expected_count:
   n=min(records_per_chunk,expected_count-count);data=stream.read(n*size)
   if len(data)!=n*size or any(data[i:i+8]!=magic for i in range(0,len(data),size)):raise ValueError("framing")
   name=f"{section}-{len(chunks):06d}.bin.zst"
   with (root/name).open("xb") as out:subprocess.run(["zstd","-q","-3","-T1","-c"],input=data,stdout=out,check=True)
   h=hashlib.sha256()
   with (root/name).open("rb") as packed:
    for block in iter(lambda:packed.read(1048576),b""):h.update(block)
   c=dict(index=len(chunks),path=name,records=n,uncompressed_bytes=len(data),compressed_bytes=(root/name).stat().st_size,logical_hash=hashlib.sha256(data).hexdigest(),compressed_hash=h.hexdigest())
   verify(root,c);chunks.append(c);digest.update(data);count+=n
  if stream.read(1):raise ValueError("source grew")
 if digest.hexdigest()!=expected_hash:raise ValueError("source identity mismatch")
 result=dict(status="verified fixed section only; not final package",section=section,records=count,logical_sha256=digest.hexdigest(),chunks=chunks)
 with (root/"compressed-chunks.json").open("x") as out:json.dump(result,out,indent=2)
 return result
