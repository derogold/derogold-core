"""Bounded-memory equivalent of SnapshotCodec::logicalStateRoot.

Hash primitive only: callers must validate canonical section order/counts and
anchor provenance first. A digest alone is NOT snapshot acceptance.
"""
import hashlib,struct
DOMAIN=b"DeroGold consensus snapshot v1 logical root\x00"

def state_header(m):
 network=m["network"].encode("utf-8")
 if len(network)>32:raise ValueError("network length")
 def hash32(name):
  value=bytes.fromhex(m[name])
  if len(value)!=32:raise ValueError("hash length: "+name)
  return value
 header=b"DGSTATE1"+struct.pack("<HH",m["format_version"],len(network))+network
 header+=hash32("genesis_hash")+struct.pack("<I",m["anchor_height"])+hash32("anchor_hash")+hash32("anchor_previous_hash")
 header+=struct.pack("<QBB",m["anchor_timestamp"],m["anchor_major_version"],m["anchor_minor_version"])
 header+=struct.pack("<6Q",*(m[k] for k in ("cumulative_difficulty","already_generated_coins","already_generated_transactions","output_count","key_image_count","consensus_record_count")))
 return header

def logical_root(m,sections,buffer_size=8*1024*1024):
 if len(sections)!=3:raise ValueError("exactly output/key-image/consensus streams required")
 if not 1<=buffer_size<=64*1024*1024:raise ValueError("buffer bounds")
 digest=hashlib.sha256(DOMAIN+state_header(m))
 for stream in sections:
  while True:
   part=stream.read(buffer_size)
   if not part:break
   digest.update(part)
 return digest.hexdigest()
