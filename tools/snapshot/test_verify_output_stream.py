import tempfile,unittest,struct,hashlib
from pathlib import Path
from verify_output_stream import verify
r=lambda a,i:b"DGOUT001"+struct.pack("<QI",a,i)+bytes(74)
class Tests(unittest.TestCase):
 def test_valid(self):
  data=r(0,0)+r(0,1)+r(256,0)
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/"input";p.write_bytes(data);v=verify(p)
   self.assertEqual(v["records"],3);self.assertEqual(v["sha256"],hashlib.sha256(data).hexdigest())
 def test_invalid(self):
  for data in [b"",r(0,1),r(0,0)+r(0,2),r(0,0)*2,r(256,0)+r(255,0),r(0,0)[:-1]]:
   with tempfile.TemporaryDirectory() as d:
    p=Path(d)/"input";p.write_bytes(data)
    with self.assertRaises(ValueError):verify(p)
if __name__=="__main__":unittest.main()
