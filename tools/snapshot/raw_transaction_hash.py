"""Legacy Keccak-256 for archived transaction identities (not SHA3-256).

Uses the independent system nettle permutation. Supported host: little-endian
Linux with libnettle.so.8. No database/index-derived hashes are used.
"""
import ctypes,sys
if sys.byteorder!="little":raise RuntimeError("little-endian host required")
_lib=ctypes.CDLL("libnettle.so.8")
_permute=_lib.nettle_sha3_permute
_permute.argtypes=[ctypes.POINTER(ctypes.c_uint64)]
_permute.restype=None

def transaction_hash(data):
 state=(ctypes.c_uint64*25)()
 octets=(ctypes.c_ubyte*200).from_buffer(state)
 padded=bytearray(data)+b"\x01"
 padded.extend(bytes(-len(padded)%136));padded[-1]|=128
 for start in range(0,len(padded),136):
  for i,x in enumerate(padded[start:start+136]):octets[i]^=x
  _permute(state)
 return bytes(octets[:32])
