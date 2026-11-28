"""Encode DGCW0001; anchor raw digest is SHA-256 of exact RawBlock.block bytes."""
import struct,hashlib

def encode(height,timestamps,work,sizes,raw_block_digest):
 if len(raw_block_digest)!=32:raise ValueError("raw block digest length")
 result=b"DGCW0001"+struct.pack("<I",height)
 for values in (timestamps,work,sizes):
  if len(values)>2048:raise ValueError("window limit")
  result+=struct.pack("<H",len(values))
  result+=b"".join(struct.pack("<Q",value) for value in values)
 return result+raw_block_digest

def raw_block_digest(block):return hashlib.sha256(block).digest()
