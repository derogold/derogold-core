"""Specialized uint8-varint envelope decoder, tested against baseline.
Not installed into the active reconstruction. Counts still use bounded Reader.
"""
from raw_transaction_outputs import Reader

def decode_envelope(data):
 r=Reader(data);length=len(data)
 def vector():
  n=r.count();out=bytearray(n);pos=r.pos
  for i in range(n):
   if pos>=length:raise ValueError("truncated archive byte")
   value=data[pos];pos+=1
   if value>=128:
    if pos>=length:raise ValueError("truncated archive byte")
    if data[pos]!=1:raise ValueError("noncanonical/overflow archive byte")
    pos+=1;value=(value&127)|128
   out[i]=value
  r.pos=pos;return bytes(out)
 block=vector();transactions=[vector() for _ in range(r.count())]
 if r.pos!=length or not block:raise ValueError("trailing/empty archive envelope")
 return block,transactions
