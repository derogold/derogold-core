"""Rebuild output indexes from genesis, using raw blocks only. Input is framed
by stream_raw_blocks; output remains unsorted until external canonical sorting.
"""
import sys,struct,json
from collections import defaultdict
from raw_archive_envelope import decode_envelope
from raw_block_outputs import decode_block
from raw_transaction_outputs import decode
from raw_transaction_hash import transaction_hash

# CryptoNoteConfig.h + Core::addBlock gate: existing mainnet historical rule.
SHUFFLE_CHECK_HEIGHT=1800000

def check_inclusion(height,ids,listed):
 if len(ids)!=len(listed):raise ValueError("transaction count mismatch")
 if height>=SHUFFLE_CHECK_HEIGHT:
  if ids!=listed or len(set(ids))!=len(ids):raise ValueError("transaction inclusion/order mismatch")
 return ids!=listed

def reconstruct(stream,out,end):
 counts=defaultdict(int);written=0
 def take(n):
  data=stream.read(n)
  if len(data)!=n:raise ValueError("truncated raw stream")
  return data
 for expected in range(end+1):
  height,size=struct.unpack("<IQ",take(12))
  if height!=expected or not 0<size<=256*1024*1024:raise ValueError("raw frame height/size")
  blob,transactions=decode_envelope(take(size));block=decode_block(blob)
  if block["miner"]["height"]!=height:raise ValueError("miner height mismatch")
  ids=[transaction_hash(tx) for tx in transactions]
  if check_inclusion(height,ids,block["transaction_hashes"]):
   print(json.dumps(dict(historical_inclusion_difference=height,stored=[h.hex() for h in ids],listed=[h.hex() for h in block["transaction_hashes"]])),file=sys.stderr,flush=True)
  txs=[(block["miner_hash"],block["miner"])]+[(h,decode(t)) for h,t in zip(ids,transactions)]
  for txhash,tx in txs:
   for amount,key,index in tx["outputs"]:
    global_index=counts[amount]
    record=b"DGOUT001"+struct.pack("<QI",amount,global_index)+key+txhash+struct.pack("<HQ",index,tx["unlock_time"])
    if out.write(record)!=94:raise OSError("short output write")
    counts[amount]+=1;written+=1
  if height%10000==0:print("height=%d outputs=%d"%(height,written),file=sys.stderr,flush=True)
 if stream.read(1):raise ValueError("trailing raw frames")
 return dict(last_height=end,outputs=written,amounts=len(counts),order="UNSORTED")
if __name__=="__main__":
 end=int(sys.argv[1])
 if not 0<=end<=2700000:raise ValueError("height bounds")
 with open(sys.argv[2],"xb") as out:
  result=reconstruct(sys.stdin.buffer,out,end);out.flush()
 print(json.dumps(result),file=sys.stderr)
