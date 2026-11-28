import unittest
from raw_archive_envelope import decode_envelope
class Tests(unittest.TestCase):
 def test_vectors(self):
  self.assertEqual(decode_envelope(b"\x02\x00\xff\x01\x01\x01\x80\x01"),(b"\x00\xff",[b"\x80"]))
 def test_invalid(self):
  for data in [b"",b"\x00\x00",b"\x01\x80\x02\x00",b"\x01\x00\x00x",b"\x01\x80",b"\x02\x00"]:
   with self.assertRaises(ValueError):decode_envelope(data)
if __name__=="__main__":unittest.main()
