"""Read-only compressed/logical byte proof; not whole-package acceptance.
Use an immutable private package directory; rejects symlink path components.
"""
import hashlib,subprocess
from pathlib import Path

def verify(root,chunk,limit=128*1024*1024):
 root=Path(root).resolve(strict=True);name=chunk["path"]
 if not name or name.startswith("/") or "\\" in name or "\x00" in name or ":" in name or any(x in ("",".","..") for x in name.split("/")):raise ValueError("unsafe chunk path")
 raw=chunk["uncompressed_bytes"];compressed=chunk["compressed_bytes"]
 if not 0<raw<=limit or not 0<compressed<=limit:raise ValueError("chunk size policy")
 path=root
 for part in name.split("/"):
  path=path/part
  if path.is_symlink():raise ValueError("symlink chunk path")
 if not path.is_file() or path.stat().st_size!=compressed:raise ValueError("compressed size mismatch")
 digest=hashlib.sha256()
 with path.open("rb") as f:
  while True:
   block=f.read(1024*1024)
   if not block:break
   digest.update(block)
 if digest.hexdigest()!=chunk["compressed_hash"]:raise ValueError("compressed hash mismatch")
 process=subprocess.Popen(["zstd","-dcq","--",str(path)],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
 digest=hashlib.sha256();count=0
 try:
  while True:
   block=process.stdout.read(min(1024*1024,raw-count+1))
   if not block:break
   count+=len(block)
   if count>raw:raise ValueError("decompressed size exceeded")
   digest.update(block)
  if process.wait()!=0 or count!=raw or digest.hexdigest()!=chunk["logical_hash"]:raise ValueError("logical chunk mismatch")
 finally:
  process.stdout.close()
  if process.poll() is None:process.terminate();process.wait()
 return dict(compressed_bytes=compressed,uncompressed_bytes=count,logical_hash=digest.hexdigest(),status="PASS")
