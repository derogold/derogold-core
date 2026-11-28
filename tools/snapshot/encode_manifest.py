"""Encode bounded DGSNAPM1 descriptors after data verification; no approval implied."""
import struct
from stream_logical_root import state_header

def text(value,limit):
 data=value.encode("utf-8")
 if len(data)>limit:raise ValueError("string bound")
 return struct.pack("<H",len(data))+data

def hash32(value):
 data=bytes.fromhex(value)
 if len(data)!=32:raise ValueError("hash length")
 return data

def encode(m,chunks,root):
 if m["format_version"]!=1 or m["min_reader_version"]!=1:raise ValueError("unsupported version")
 if len(chunks)>65536:raise ValueError("chunk limit")
 for name,limit in [("output_count",2000000000),("key_image_count",1000000000),("consensus_record_count",1024)]:
  if not 0<=m[name]<=limit:raise ValueError("record count limit")
 header=state_header(m)
 result=b"DGSNAPM1"+header[8:10]+struct.pack("<H",m["min_reader_version"])+header[10:-24]
 result+=text(m["source_commit"],128)+struct.pack("<I",m["source_db_schema_version"])+header[-24:]+struct.pack("<Q",len(chunks))
 previous=None;paths=set()
 for c in chunks:
  key=(c["type"],c["index"]);path=c["path"]
  if c["type"] not in (1,2,3) or (previous is not None and key<=previous):raise ValueError("chunk type/order/duplicate")
  if not path or path.startswith("/") or "\\" in path or "\x00" in path or ":" in path or any(x in ("",".","..") for x in path.split("/")):raise ValueError("unsafe chunk path")
  if path in paths:raise ValueError("duplicate chunk path")
  paths.add(path);previous=key
  result+=struct.pack("<BIQQ",c["type"],c["index"],c["uncompressed_bytes"],c["compressed_bytes"])+hash32(c["logical_hash"])+hash32(c["compressed_hash"])+text(path,240)
 result+=hash32(root)
 if len(result)>1024*1024:raise ValueError("manifest size limit")
 return result
