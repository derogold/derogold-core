"""Bounded-memory external sort for DGOUT001; never overwrites inputs/outputs.

Run only after successful exporter completion. Scratch directory must be new.
Intermediate runs are retained on errors for diagnosis. Final output is private
and must still pass independent verification before packaging.
"""
import argparse, heapq, os, struct
from pathlib import Path
from contextlib import ExitStack
SIZE=94

def key(record):
    if len(record)!=SIZE or record[:8]!=b"DGOUT001":
        raise ValueError("invalid/truncated DGOUT001 record")
    return struct.unpack_from("<QI", record, 8)

def records(stream):
    while True:
        r=stream.read(SIZE)
        if not r:return
        key(r)
        yield r

def sort_file(source, destination, scratch, chunk_records=1000000):
    if chunk_records<1:raise ValueError("chunk size must be positive")
    source,destination,scratch=map(Path,(source,destination,scratch))
    if destination.exists():raise FileExistsError(destination)
    scratch.mkdir(mode=0o700)
    runs=[]; total=0
    with source.open("rb") as stream:
        iterator=records(stream)
        while True:
            batch=[]
            for _ in range(chunk_records):
                r=next(iterator,None)
                if r is None:break
                batch.append(r)
            if not batch:break
            batch.sort(key=key)
            path=scratch/("run-%06d"%len(runs))
            with path.open("xb") as out:
                for r in batch:out.write(r)
            runs.append(path);total+=len(batch)
            print("sorted_runs=%d records=%d"%(len(runs),total),flush=True)
    if not total:raise ValueError("empty output section")
    # With 1M rows/run the current source requires fewer than 700 descriptors.
    if len(runs)>800:raise ValueError("too many runs; increase chunk size")
    with ExitStack() as stack:
        inputs=[records(stack.enter_context(p.open("rb"))) for p in runs]
        fd=os.open(destination,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
        out=stack.enter_context(os.fdopen(fd,"wb"))
        previous=None;written=0
        for r in heapq.merge(*inputs,key=key):
            current=key(r)
            if previous is not None and current<=previous:
                raise ValueError("duplicate/noncanonical output index")
            out.write(r);previous=current;written+=1
        if written!=total:raise ValueError("sort record count mismatch")
        out.flush();os.fsync(out.fileno())
    print("PASS records=%d bytes=%d order=amount,index"%(written,written*SIZE),flush=True)
    return written

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("source");p.add_argument("destination");p.add_argument("scratch");p.add_argument("--chunk-records",type=int,default=1000000)
    a=p.parse_args();sort_file(a.source,a.destination,a.scratch,a.chunk_records)
