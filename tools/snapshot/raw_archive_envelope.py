"""Decode DBUtils raw-block vectors independently of the output index.

The archive serializes each uint8 vector element as a varint, not raw bytes.
"""
from raw_transaction_outputs import Reader

def decode_envelope(data):
 r=Reader(data)
 def vector():
  result=bytearray()
  for _ in range(r.count()):
   value=r.var()
   if value>255:raise ValueError("archive byte overflow")
   result.append(value)
  return bytes(result)
 block=vector();transactions=[vector() for _ in range(r.count())]
 if r.pos!=len(data):raise ValueError("trailing archive envelope")
 if not block:raise ValueError("empty archived block")
 return block,transactions
