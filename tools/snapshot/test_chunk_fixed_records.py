import tempfile,unittest,hashlib
from pathlib import Path
from chunk_fixed_records import chunk,FORMATS
from stream_logical_root import logical_root
from test_stream_logical_root import M,vector
import io
class Tests(unittest.TestCase):
 def test_chunk_boundaries(self):
  for section,(size,magic) in FORMATS.items():
   data=b"".join(magic+bytes([i])*(size-8) for i in range(5))
   with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/"source").write_bytes(data)
    for limit in (1,2,5):
     root=p/str(limit);receipt=chunk(p/"source",root,section,5,limit)
     rebuilt=b"".join((root/c["path"]).read_bytes() for c in receipt["chunks"])
     self.assertEqual(rebuilt,data);self.assertEqual(receipt["logical_sha256"],hashlib.sha256(data).hexdigest())
     self.assertEqual(sum(c["records"] for c in receipt["chunks"]),5)
     with self.assertRaises(FileExistsError):chunk(p/"source",root,section,5,limit)
 def test_rejects(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/"source").write_bytes(bytes(94))
   with self.assertRaises(ValueError):chunk(p/"source",p/"badcount","outputs",2)
   with self.assertRaises(ValueError):chunk(p/"source",p/"badmagic","outputs",1)
 def test_golden_root_after_chunking(self):
  sections=[bytes.fromhex(vector(n)) for n in ("expectedOutputHex","expectedKeyImageHex","expectedConsensusHex")]
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/"source").write_bytes(sections[0]);r=chunk(p/"source",p/"chunks","outputs",1,1)
   sections[0]=b"".join((p/"chunks"/c["path"]).read_bytes() for c in r["chunks"])
   self.assertEqual(logical_root(M,[io.BytesIO(s) for s in sections]),vector("expectedRoot"))
if __name__=="__main__":unittest.main()
