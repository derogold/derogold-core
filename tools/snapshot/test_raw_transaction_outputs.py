import unittest
from raw_transaction_outputs import decode,Reader
class Tests(unittest.TestCase):
 def test_generation(self):
  tx=b"\x01\x00\x01\xff\x00\x01\x07\x02"+b"k"*32+b"\x00"
  self.assertEqual(decode(tx),dict(unlock_time=0,generation=True,outputs=[(7,b"k"*32,0)]))
  for i in range(len(tx)):
   with self.assertRaises(ValueError):decode(tx[:i])
  with self.assertRaises(ValueError):decode(tx+b"x")
 def test_varints(self):
  for bad in (b"\x80\x00",b"\xff"*9+b"\x02",b"\x80"*10):
   with self.assertRaises(ValueError):Reader(bad).var()
if __name__=="__main__":unittest.main()
