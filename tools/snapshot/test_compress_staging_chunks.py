import tempfile,unittest
from pathlib import Path
from chunk_fixed_records import chunk
from compress_staging_chunks import compress
class Tests(unittest.TestCase):
 def test_roundtrip_and_reproducible(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);data=(b"DGOUT001"+bytes(86))*5;(p/"input").write_bytes(data)
   chunk(p/"input",p/"stage","outputs",5,2)
   a=compress(p/"stage",p/"a");b=compress(p/"stage",p/"b")
   self.assertEqual(a,b);self.assertEqual(sum(c["uncompressed_bytes"] for c in a["chunks"]),len(data))
   with self.assertRaises(FileExistsError):compress(p/"stage",p/"a")
 def test_changed_source(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/"input").write_bytes(b"DGOUT001"+bytes(86));chunk(p/"input",p/"stage","outputs",1)
   (p/"stage/outputs-000000.bin").write_bytes(bytes(94))
   with self.assertRaises(ValueError):compress(p/"stage",p/"packed")
if __name__=="__main__":unittest.main()
