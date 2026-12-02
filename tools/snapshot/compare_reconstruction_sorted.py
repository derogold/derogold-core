"""Externally sort reconstruction and compare its merge directly to canonical
export. Avoids a second full-size sorted copy. No source/temp deletion.
"""
import hashlib,heapq,json
from pathlib import Path
from contextlib import ExitStack
from sort_output_records import records,key,SIZE

def compare(reconstruction,canonical,scratch,chunk_records=1000000):
 if not 1<=chunk_records<=1000000:raise ValueError("chunk bounds")
 source,reference,root=map(Path,(reconstruction,canonical,scratch))
 if source.stat().st_size!=reference.stat().st_size or source.stat().st_size==0:raise ValueError("section size mismatch/empty")
 root.mkdir(mode=0o700);runs=[];total=0
 with source.open("rb") as f:
  it=records(f)
  while True:
   batch=[]
   for _ in range(chunk_records):
    row=next(it,None)
    if row is None:break
    batch.append(row)
   if not batch:break
   batch.sort(key=key);path=root/("run-%06d"%len(runs))
   with path.open("xb") as out:
    for row in batch:out.write(row)
   total+=len(batch);runs.append(path)
   print("comparison_runs=%d records=%d"%(len(runs),total),flush=True)
 if len(runs)>800:raise ValueError("run descriptor limit")
 digest=hashlib.sha256();previous=None;count=0
 with ExitStack() as stack:
  streams=[records(stack.enter_context(path.open("rb"))) for path in runs]
  expected=stack.enter_context(reference.open("rb"))
  for row in heapq.merge(*streams,key=key):
   current=key(row)
   if previous is not None and current<=previous:raise ValueError("duplicate/noncanonical reconstruction index")
   if row!=expected.read(SIZE):raise ValueError("canonical byte mismatch at record "+str(count))
   digest.update(row);previous=current;count+=1
  if expected.read(1) or count!=total:raise ValueError("comparison length mismatch")
 return dict(status="PASS",records=count,bytes=count*SIZE,canonical_sha256=digest.hexdigest(),comparison="complete byte equality after numeric sorting")

if __name__=="__main__":
 import sys
 result=compare(*sys.argv[1:4])
 with Path(sys.argv[4]).open("x") as f:json.dump(result,f,indent=2)
 print(json.dumps(result))
