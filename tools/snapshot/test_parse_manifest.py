import unittest
from parse_manifest import parse
from encode_manifest import encode
from test_stream_logical_root import vector
class Tests(unittest.TestCase):
 def test_golden(self):
  data=bytes.fromhex(vector("expectedManifestHex"));m,chunks,root=parse(data)
  self.assertEqual(m["anchor_height"],2700000);self.assertEqual(len(chunks),3);self.assertEqual(root,vector("expectedRoot"));self.assertEqual(encode(m,chunks,root),data)
 def test_all_truncations(self):
  data=bytes.fromhex(vector("expectedManifestHex"))
  for i in range(len(data)):
   with self.assertRaises(ValueError):parse(data[:i])
 def test_wrong_or_trailing(self):
  data=bytes.fromhex(vector("expectedManifestHex"))
  for bad in (data+b"x",b"BADMAGIC"+data[8:],data[:8]+b"\x02\x00"+data[10:],bytes(1024*1024+1)):
   with self.assertRaises(ValueError):parse(bad)
if __name__=="__main__":unittest.main()
