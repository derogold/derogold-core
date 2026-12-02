"""Compress verified staging chunks into a new directory and round-trip each.
Bounded proof helper; no final manifest approval and no source deletion.
"""
import hashlib,json,subprocess
from pathlib import Path

def digest(stream,max_bytes=None):
 h=hashlib.sha256();n=0
 while True:
  b=stream.read(1024*1024)
  if not b:break
  n+=len(b)
  if max_bytes is not None and n>max_bytes:raise ValueError("decoded chunk exceeds expected size")
  h.update(b)
 return n,h.hexdigest()

def compress(source,destination):
 source=Path(source);root=Path(destination);metadata=json.loads((source/"chunks.json").read_text());root.mkdir(mode=0o700)
 receipts=[]
 for chunk in metadata["chunks"]:
  name=chunk["path"]
  if Path(name).name!=name or name in (".","..") or "\\" in name:raise ValueError("unsafe staging path")
  path=source/name
  if path.is_symlink():raise ValueError("symlink staging chunk")
  with path.open("rb") as f:
   if digest(f)!=(chunk["bytes"],chunk["sha256"]):raise ValueError("staging bytes/hash changed")
  output=root/(name+".zst")
  with output.open("xb") as f:subprocess.run(["zstd","-q","-3","-T1","-c","--",str(path)],stdout=f,check=True)
  with output.open("rb") as f:compressed_bytes,compressed_hash=digest(f)
  p=subprocess.Popen(["zstd","-dcq","--",str(output)],stdout=subprocess.PIPE)
  try:
   decoded_bytes,decoded_hash=digest(p.stdout,chunk["bytes"])
   if p.wait()!=0 or (decoded_bytes,decoded_hash)!=(chunk["bytes"],chunk["sha256"]):raise ValueError("compressed roundtrip mismatch")
  finally:
   p.stdout.close()
   if p.poll() is None:p.terminate();p.wait()
  receipts.append(dict(index=chunk["index"],path=output.name,records=chunk["records"],uncompressed_bytes=decoded_bytes,compressed_bytes=compressed_bytes,logical_hash=decoded_hash,compressed_hash=compressed_hash))
 result=dict(status="verified chunk compression only; not final package",section=metadata["section"],chunks=receipts,zstd_version=subprocess.check_output(["zstd","--version"],text=True).strip())
 with (root/"compressed-chunks.json").open("x") as f:json.dump(result,f,indent=2)
 return result
