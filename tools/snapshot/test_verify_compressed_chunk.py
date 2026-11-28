import unittest,tempfile,hashlib,subprocess
from pathlib import Path
from verify_compressed_chunk import verify
class Tests(unittest.TestCase):
 def test_valid_and_faults(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d);data=b"DGOUT001"+bytes(86)
   packed=subprocess.check_output(["zstd","-q","-c"],input=data);(root/"one.zst").write_bytes(packed)
   c=dict(path="one.zst",compressed_bytes=len(packed),uncompressed_bytes=len(data),compressed_hash=hashlib.sha256(packed).hexdigest(),logical_hash=hashlib.sha256(data).hexdigest())
   self.assertEqual(verify(root,c)["status"],"PASS")
   for mutation in [dict(path="../one.zst"),dict(path="/one.zst"),dict(compressed_hash="0"*64),dict(logical_hash="0"*64),dict(uncompressed_bytes=1),dict(uncompressed_bytes=95),dict(compressed_bytes=1)]:
    with self.assertRaises(ValueError):verify(root,dict(c,**mutation))
   (root/"link.zst").symlink_to(root/"one.zst")
   with self.assertRaises(ValueError):verify(root,dict(c,path="link.zst"))
   with self.assertRaises(ValueError):verify(root,c,limit=1)
if __name__=="__main__":unittest.main()
