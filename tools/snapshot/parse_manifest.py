"""Bounded private v1 manifest reader. Does not approve its root or chunk bytes."""
import struct
from encode_manifest import encode

def parse(data):
 if len(data)>1024*1024:raise ValueError("manifest size limit")
 position=0
 def take(n):
  nonlocal position
  if n<0 or n>len(data)-position:raise ValueError("truncated manifest")
  result=data[position:position+n];position+=n;return result
 def integer(fmt):return struct.unpack("<"+fmt,take(struct.calcsize("<"+fmt)))[0]
 def string(limit):
  n=integer("H")
  if n>limit:raise ValueError("string limit")
  return take(n).decode("utf-8")
 if take(8)!=b"DGSNAPM1":raise ValueError("manifest magic")
 m=dict(format_version=integer("H"),min_reader_version=integer("H"),network=string(32))
 m["genesis_hash"]=take(32).hex();m["anchor_height"]=integer("I")
 for name in ("anchor_hash","anchor_previous_hash"):m[name]=take(32).hex()
 m["anchor_timestamp"]=integer("Q");m["anchor_major_version"]=integer("B");m["anchor_minor_version"]=integer("B")
 for name in ("cumulative_difficulty","already_generated_coins","already_generated_transactions"):m[name]=integer("Q")
 m["source_commit"]=string(128);m["source_db_schema_version"]=integer("I")
 for name in ("output_count","key_image_count","consensus_record_count"):m[name]=integer("Q")
 n=integer("Q")
 if n>65536:raise ValueError("chunk count limit")
 chunks=[]
 for _ in range(n):
  chunks.append(dict(type=integer("B"),index=integer("I"),uncompressed_bytes=integer("Q"),compressed_bytes=integer("Q"),logical_hash=take(32).hex(),compressed_hash=take(32).hex(),path=string(240)))
 root=take(32).hex()
 if position!=len(data):raise ValueError("trailing manifest bytes")
 if encode(m,chunks,root)!=data:raise ValueError("noncanonical manifest")
 return m,chunks,root
