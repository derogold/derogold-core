import unittest
from reconstruct_raw_outputs import check_inclusion
class Tests(unittest.TestCase):
 def test_activation(self):
  a,b=bytes(32),bytes([1])*32
  self.assertTrue(check_inclusion(1799999,[a],[b]))
  self.assertFalse(check_inclusion(1800000,[a],[a]))
  for height,ids,listed in [(1800000,[a],[b]),(1800001,[a,b],[b,a]),(1800000,[a,a],[a,a]),(101985,[a],[])]:
   with self.assertRaises(ValueError):check_inclusion(height,ids,listed)
if __name__=="__main__":unittest.main()
