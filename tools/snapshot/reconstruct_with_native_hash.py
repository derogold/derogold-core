"""Explicit optional hash-backend entry point; does not alter baseline modules.
Usage: reconstruct_with_native_hash.py LIBRARY END_HEIGHT NEW_OUTPUT
Backend installed before dependent module imports. Output schema is unchanged.
"""
import ctypes,json,sys
from pathlib import Path
import raw_transaction_hash
lib=ctypes.CDLL(str(Path(sys.argv[1]).resolve()));fn=lib.dego_keccak256
fn.argtypes=[ctypes.c_char_p,ctypes.c_size_t,ctypes.c_void_p];fn.restype=ctypes.c_int

def native_hash(data):
 output=ctypes.create_string_buffer(32)
 if fn(data,len(data),output):raise ValueError("native hash rejected host")
 return output.raw
for data in (b"",b"abc",bytes(range(256)),bytes(135),bytes(136),bytes(137)):
 if native_hash(data)!=raw_transaction_hash.transaction_hash(data):raise ValueError("backend self-test")
raw_transaction_hash.transaction_hash=native_hash
from reconstruct_raw_outputs import reconstruct
end=int(sys.argv[2])
if not 0<=end<=2700000:raise ValueError("height bounds")
with open(sys.argv[3],"xb") as out:
 result=reconstruct(sys.stdin.buffer,out,end);out.flush()
print(json.dumps(result),file=sys.stderr)
