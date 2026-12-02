import unittest,struct
from consensus_record import encode,raw_block_digest
from test_stream_logical_root import vector
class Tests(unittest.TestCase):
 def test_core_vector(self):
  expected=bytes.fromhex(vector("expectedConsensusHex"));height=struct.unpack_from("<I",expected,8)[0];pos=12;windows=[]
  for _ in range(3):
   n=struct.unpack_from("<H",expected,pos)[0];pos+=2
   windows.append(list(struct.unpack_from("<"+"Q"*n,expected,pos)));pos+=8*n
  self.assertEqual(encode(height,*windows,expected[pos:]),expected)
 def test_digest(self):
  self.assertEqual(raw_block_digest(b"abc").hex(),"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
 def test_bounds(self):
  with self.assertRaises(ValueError):encode(0,[0]*2049,[],[],bytes(32))
  with self.assertRaises(ValueError):encode(0,[],[],[],bytes(31))
if __name__=="__main__":unittest.main()
