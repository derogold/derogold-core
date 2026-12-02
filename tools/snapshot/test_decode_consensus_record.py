import unittest
from consensus_record import encode
from decode_consensus_record import decode
class Tests(unittest.TestCase):
 def test_roundtrip_and_rejections(self):
  b=encode(2700000,[1,2],[3,4],[5],bytes(32))
  self.assertEqual(decode(b,2700000)["work"],[3,4])
  for n in range(len(b)):
   with self.assertRaises(ValueError):decode(b[:n],2700000)
  for bad in (b+b"x",b"X"+b[1:],b[:12]+b"\xff\xff"+b[14:]):
   with self.assertRaises(ValueError):decode(bad,2700000)
  with self.assertRaises(ValueError):decode(b,0)
if __name__=="__main__":unittest.main()
