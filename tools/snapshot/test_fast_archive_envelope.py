import random,unittest
from fast_archive_envelope import decode_envelope
from raw_archive_envelope import decode_envelope as baseline
from test_reconstruct_raw_outputs import vector,var
class Tests(unittest.TestCase):
 def test_equal(self):
  rng=random.Random(2700000)
  for n in (1,127,128,255,256,10000):
   block=bytes(rng.randrange(256) for _ in range(n));tx=bytes(range(256));data=vector(block)+var(1)+vector(tx)
   self.assertEqual(decode_envelope(data),baseline(data))
 def test_invalid(self):
  data=vector(bytes(range(256)))+b"\x00"
  for bad in [data[:i] for i in range(len(data))]+[data+b"x",b"\x01\x80\x00\x00",b"\x01\xff\x02\x00",b"\x00\x00"]:
   with self.assertRaises(ValueError):decode_envelope(bad)
if __name__=="__main__":unittest.main()
