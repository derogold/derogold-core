"""Bounded block framing for independent reconstruction; no consensus validation.

Parent extra parsing follows the historical core parser, including ignored tags.
"""
from raw_transaction_outputs import Reader
from raw_transaction_hash import transaction_hash

def base(r,parent=False):
 start=r.pos;version=r.var()
 if version not in ((0,1,2) if parent else (1,)):raise ValueError("base version")
 unlock=r.var()
 inputs=r.var();height=None
 if parent and inputs==0:pass
 elif inputs==1 and r.take(1)==b"\xff":height=r.var()
 else:raise ValueError("base generation input")
 outputs=[]
 for i in range(r.count()):
  amount=r.var()
  if r.take(1)!=b"\x02":raise ValueError("base output type")
  outputs.append((amount,r.take(32),i))
 extra=r.take(r.count())
 if parent and version>=2:r.var()
 return dict(height=height,unlock_time=unlock,outputs=outputs,extra=extra,raw=r.data[start:r.pos])

def merge_depth(extra):
 r=Reader(extra);depth=None;seen=set()
 while r.pos<len(extra):
  tag=r.take(1)[0]
  # Historical core returns success at repeated padding/pubkey/nonce.
  if tag in (0,1,2) and tag in seen:break
  seen.add(tag)
  if tag==0:
   if any(r.take(len(extra)-r.pos)):raise ValueError("padding")
  elif tag==1:r.take(32)
  elif tag==2:r.take(r.take(1)[0])
  elif tag==3:
   if depth is not None:continue  # core consumes only the duplicate tag byte
   field=Reader(r.take(r.count()));depth=field.var();field.take(32)
   if depth>256:raise ValueError("merge tag bounds")
   # getMergeMiningTagFromExtra retains the first parsed tag even if
   # parsing later extra bytes fails; trailing field bytes are ignored.
   return depth
  else:continue  # historical core ignores unknown tag bytes
 if depth is None:raise ValueError("missing merge tag")
 return depth

def decode_block(blob):
 r=Reader(blob);major=r.var();r.var()
 if not 1<=major<=7:raise ValueError("block version")
 if major==1:r.var();r.take(32);r.take(4)
 else:
  r.take(32);r.var();r.var();r.var();r.take(32);r.take(4)
  count=r.var()
  if not 1<=count<=65535:raise ValueError("parent transaction count")
  r.take(32*(count.bit_length()-1));parent=base(r,parent=True)
  r.take(32*merge_depth(parent["extra"]))
 miner=base(r);hashes=[r.take(32) for _ in range(r.count())]
 if r.pos!=len(blob):raise ValueError("trailing block bytes")
 return dict(major_version=major,miner=miner,miner_hash=transaction_hash(miner["raw"]),transaction_hashes=hashes)
