import io,struct,unittest
from reconstruct_raw_outputs import reconstruct
from raw_transaction_hash import transaction_hash

def var(n):
 b=bytearray()
 while n>=128:b.append((n&127)|128);n>>=7
 return bytes(b)+bytes([n])
def vector(b):return var(len(b))+b"".join(var(v) for v in b)
def fixture(height,amount=7,hashes=b"\x00"):
 miner=b"\x01\x00\x01\xff"+var(height)+b"\x01"+var(amount)+b"\x02"+b"k"*32+b"\x00"
 block=b"\x01\x00\x00"+bytes(36)+miner+hashes
 envelope=vector(block)+b"\x00"
 return struct.pack("<IQ",height,len(envelope))+envelope,miner
class Tests(unittest.TestCase):
 def test_index_assignment(self):
  a,miner0=fixture(0);b,miner1=fixture(1);c,miner2=fixture(2,8)
  out=io.BytesIO();result=reconstruct(io.BytesIO(a+b+c),out,2)
  expected=b""
  for amount,index,miner in [(7,0,miner0),(7,1,miner1),(8,0,miner2)]:
   expected+=b"DGOUT001"+struct.pack("<QI",amount,index)+b"k"*32+transaction_hash(miner)+struct.pack("<HQ",0,0)
  self.assertEqual(out.getvalue(),expected);self.assertEqual(result["outputs"],3)
 def test_bad_frames(self):
  a,_=fixture(0);b,_=fixture(1);missing,_=fixture(0,hashes=b"\x01"+bytes(32))
  for data,end in [(a[:-1],0),(b,0),(a+a,1),(a+b,0),(missing,0)]:
   with self.assertRaises(ValueError):reconstruct(io.BytesIO(data),io.BytesIO(),end)
if __name__=="__main__":unittest.main()
