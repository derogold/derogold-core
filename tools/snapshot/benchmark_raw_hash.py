"""Check optional C absorption helper before considering any pipeline change."""
import ctypes,hashlib,json,time,sys
from pathlib import Path
from raw_transaction_hash import transaction_hash
lib=ctypes.CDLL(sys.argv[1]);c_hash=lib.dego_keccak256
c_hash.argtypes=[ctypes.c_char_p,ctypes.c_size_t,ctypes.c_void_p];c_hash.restype=ctypes.c_int

def fast(data):
 out=ctypes.create_string_buffer(32)
 if c_hash(data,len(data),out):raise ValueError("unsupported native hash host")
 return out.raw
samples=[bytes((i*17)%256 for i in range(n)) for n in (0,1,135,136,137,271,272,273,996,4096,65536)]
samples.append(Path("inclusion-mismatch-tx.bin").read_bytes())
for data in samples:
 if fast(data)!=transaction_hash(data):raise ValueError("hash mismatch at length "+str(len(data)))
data=samples[-2];timings={}
for name,fn in [("python_absorption",transaction_hash),("c_absorption",fast)]:
 start=time.perf_counter()
 for _ in range(50):fn(data)
 timings[name]=time.perf_counter()-start
print(json.dumps(dict(vectors=len(samples),vector_match="PASS",benchmark_bytes=len(data),iterations=50,seconds=timings,speedup=timings["python_absorption"]/timings["c_absorption"],scope="hash helper only; running reconstruction unchanged")))
