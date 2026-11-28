import tempfile,struct,unittest,hashlib
from pathlib import Path
from compare_reconstruction_parallel import compare
r=lambda a,i:b"DGOUT001"+struct.pack("<QI",a,i)+bytes(74)
class Tests(unittest.TestCase):
 def test_equal(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);canonical=r(1,0)+r(1,1)+r(256,0)
   (p/"a").write_bytes(r(256,0)+r(1,1)+r(1,0));(p/"b").write_bytes(canonical)
   result=compare(p/"a",p/"b",p/"runs",1)
   self.assertEqual(result["records"],3);self.assertEqual(result["canonical_sha256"],hashlib.sha256(canonical).hexdigest())
 def test_reject(self):
  for source,expected in [(r(1,0)*2,r(1,0)+r(1,1)),(r(1,0),r(2,0)),(r(1,0),r(1,0)+r(1,1)),(r(1,0)[:-1],r(1,0)[:-1])]:
   with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/"a").write_bytes(source);(p/"b").write_bytes(expected)
    with self.assertRaises(ValueError):compare(p/"a",p/"b",p/"runs",1)
if __name__=="__main__":unittest.main()
