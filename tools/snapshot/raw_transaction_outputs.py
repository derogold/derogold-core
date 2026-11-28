"""Independent v1 transaction decoder for raw-block reconstruction.

Unknown versions/input/output types fail closed. This is not a validator of
signatures or consensus. Hashing, block traversal and global indexes are separate.
"""
class Reader:
 def __init__(self,data):self.data=data;self.pos=0
 def take(self,n):
  if n<0 or n>len(self.data)-self.pos:raise ValueError("truncated transaction")
  b=self.data[self.pos:self.pos+n];self.pos+=n;return b
 def var(self):
  value=0
  for i in range(10):
   c=self.take(1)[0]
   if i==9 and c>1:raise ValueError("varint overflow")
   value|=(c&127)<<(7*i)
   if c<128:
    if i and c==0:raise ValueError("noncanonical varint")
    return value
  raise ValueError("unterminated varint")
 def count(self):
  n=self.var()
  if n>len(self.data)-self.pos:raise ValueError("unbounded count")
  return n

def decode(data):
 r=Reader(data)
 if r.var()!=1:raise ValueError("unsupported transaction version")
 unlock=r.var();inputs=r.count();signatures=0;generation=False
 if not inputs:raise ValueError("empty inputs")
 for _ in range(inputs):
  tag=r.take(1)[0]
  if tag==255:
   if inputs!=1:raise ValueError("mixed generation input")
   r.var();generation=True
  elif tag==2:
   r.var();ring=r.count()
   if not ring:raise ValueError("empty ring")
   for _ in range(ring):r.var()
   r.take(32);signatures+=ring
  else:raise ValueError("unsupported input type")
 outputs=[]
 for index in range(r.count()):
  amount=r.var()
  if r.take(1)!=b"\x02":raise ValueError("unsupported output type")
  outputs.append((amount,r.take(32),index))
 r.take(r.count());r.take(64*signatures)
 if r.pos!=len(data):raise ValueError("trailing transaction bytes")
 return dict(unlock_time=unlock,generation=generation,outputs=outputs)
