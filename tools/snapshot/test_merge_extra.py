import unittest
from raw_block_outputs import merge_depth
class Tests(unittest.TestCase):
 def test_historical_first_tag(self):
  tag=b"\x03\x21\x00"+bytes(32)
  for suffix in (b"",b"\x03",b"\x00garbage",b"\xff"):
   self.assertEqual(merge_depth(tag+suffix),0)
 def test_missing_or_truncated(self):
  for extra in (b"",b"\x03\x21\x00"):
   with self.assertRaises(ValueError):merge_depth(extra)
if __name__=="__main__":unittest.main()
