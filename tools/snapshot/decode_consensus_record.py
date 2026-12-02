"""Strict DGCW0001 framing; window semantics require separate chain proof."""
import struct
from consensus_record import encode

def decode(data,expected_height):
 if len(data)>49202 or len(data)<50 or data[:8]!=b"DGCW0001":raise ValueError("consensus framing")
 height=struct.unpack_from("<I",data,8)[0]
 if height!=expected_height:raise ValueError("consensus anchor")
 pos=12;windows=[]
 for _ in range(3):
  if pos+2>len(data):raise ValueError("truncated count")
  n=struct.unpack_from("<H",data,pos)[0];pos+=2
  if n>2048 or pos+8*n>len(data):raise ValueError("window bound/truncation")
  windows.append(list(struct.unpack_from("<"+"Q"*n,data,pos)));pos+=8*n
 if len(data)-pos!=32:raise ValueError("digest/trailing bytes")
 digest=data[pos:]
 if encode(height,*windows,digest)!=data:raise ValueError("noncanonical record")
 return dict(height=height,timestamps=windows[0],work=windows[1],sizes=windows[2],raw_block_digest=digest.hex())
