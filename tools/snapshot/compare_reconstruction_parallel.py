"""Externally sort reconstruction and compare its merge directly to canonical
export. Avoids a second full-size sorted copy. No source/temp deletion.
"""
import hashlib,heapq,json
from concurrent.futures import ProcessPoolExecutor
import os,shutil
from pathlib import Path
from contextlib import ExitStack
from sort_output_records import records,key,SIZE

def sort_run(task):
 source,path,start,count=task
 with open(source,"rb") as f:
  f.seek(start*SIZE)
  data=f.read(count*SIZE)
 if len(data)!=count*SIZE:raise ValueError("short source read")
 batch=[data[i:i+SIZE] for i in range(0,len(data),SIZE)]
 batch.sort(key=key)
 with open(path,"xb") as out:out.writelines(batch)
 return count

def compare(reconstruction,canonical,scratch,chunk_records=1000000,workers=10):
 if not 1<=chunk_records<=1000000:raise ValueError("chunk bounds")
 source,reference,root=map(Path,(reconstruction,canonical,scratch))
 if source.stat().st_size!=reference.stat().st_size or source.stat().st_size==0:raise ValueError("section size mismatch/empty")
 if not 1<=workers<=24:raise ValueError("worker bounds")
 size=source.stat().st_size
 if size%SIZE:raise ValueError("truncated record")
 if shutil.disk_usage(root.parent).free<size+32*1024**3:raise ValueError("insufficient scratch space")
 total=size//SIZE
 if (total+chunk_records-1)//chunk_records>800:raise ValueError("run descriptor limit")
 before=(source.stat().st_size,source.stat().st_mtime_ns)
 root.mkdir(mode=0o700);runs=[];tasks=[]
 for start in range(0,total,chunk_records):
  path=root/("run-%06d"%len(runs));runs.append(path)
  tasks.append((str(source),str(path),start,min(chunk_records,total-start)))
 with ProcessPoolExecutor(max_workers=workers) as pool:
  for n,count in enumerate(pool.map(sort_run,tasks),1):
   print("comparison_runs=%d/%d workers=%d"%(n,len(runs),workers),flush=True)
 if before!=(source.stat().st_size,source.stat().st_mtime_ns):raise ValueError("source changed")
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
 return dict(status="PASS",records=count,bytes=count*SIZE,canonical_sha256=digest.hexdigest(),comparison="complete byte equality after numeric sorting",sort_workers=workers,merge_workers=1)

if __name__=="__main__":
 import sys
 result=compare(*sys.argv[1:4])
 with Path(sys.argv[4]).open("x") as f:json.dump(result,f,indent=2)
 print(json.dumps(result))
