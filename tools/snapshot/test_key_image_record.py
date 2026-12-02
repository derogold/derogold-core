import unittest,struct
from key_image_record import decode,encode
from test_stream_logical_root import vector
class Tests(unittest.TestCase):
 def test_core_vector(self):
  expected=bytes.fromhex(vector("expectedKeyImageHex"));self.assertEqual(encode(*decode(expected)),expected)
 def test_boundaries(self):
  for h in (0,225948,2700000):self.assertEqual(decode(encode(bytes(32),h)),(bytes(32),h))
  for bad in (b"",encode(bytes(32),0)[:-1],encode(bytes(32),0)+b"x",b"BADMAGIC"+bytes(36),b"DGKI0001"+bytes(32)+struct.pack("<I",2700001)):
   with self.assertRaises(ValueError):decode(bad)
if __name__=="__main__":unittest.main()
