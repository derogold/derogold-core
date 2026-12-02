import tempfile, unittest, struct
from pathlib import Path
from sort_output_records import sort_file

def record(amount,index):return b"DGOUT001"+struct.pack("<QI",amount,index)+bytes(74)
class Tests(unittest.TestCase):
 def test_multiple_runs(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);rows=[record(256,0),record(255,256),record(255,1),record(0,0),record(2**64-1,2**32-1)]
   (p/"in").write_bytes(b"".join(rows))
   self.assertEqual(sort_file(p/"in",p/"out",p/"scratch",2),5)
   self.assertEqual((p/"out").read_bytes(),b"".join(rows[i] for i in [3,2,1,0,4]))
   with self.assertRaises(FileExistsError):sort_file(p/"in",p/"out",p/"other",2)
 def test_rejections(self):
  for data in [b"",record(1,0)[:-1],b"BADMAGIC"+bytes(86),record(1,0)*2]:
   with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/"in").write_bytes(data)
    with self.assertRaises(ValueError):sort_file(p/"in",p/"out",p/"scratch",1)
if __name__=="__main__":unittest.main()
