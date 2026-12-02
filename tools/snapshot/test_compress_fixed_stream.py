import hashlib,tempfile,unittest
from pathlib import Path
from compress_fixed_stream import compress
class Tests(unittest.TestCase):
 def test_roundtrip_and_gates(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);data=(b"DGOUT001"+bytes(86))*5;(p/"input").write_bytes(data);h=hashlib.sha256(data).hexdigest()
   a=compress(p/"input",p/"a","outputs",5,h,2)
   self.assertEqual(len(a["chunks"]),3)
   self.assertEqual(a,compress(p/"input",p/"b","outputs",5,h,2))
   with self.assertRaises(FileExistsError):compress(p/"input",p/"a","outputs",5,h,2)
   with self.assertRaises(ValueError):compress(p/"input",p/"bad","outputs",5,"0"*64,2)
   self.assertFalse((p/"bad/compressed-chunks.json").exists())
   (p/"input").write_bytes(bytes(len(data)))
   with self.assertRaises(ValueError):compress(p/"input",p/"framing","outputs",5,h,2)
 def test_key_images_and_argument_rejection(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);data=(b"DGKI0001"+bytes(36))*3;(p/"input").write_bytes(data);h=hashlib.sha256(data).hexdigest()
   result=compress(p/"input",p/"keys","key-images",3,h,2)
   self.assertEqual([c["records"] for c in result["chunks"]],[2,1])
   self.assertEqual(result["logical_sha256"],h)
   for section,count,digest,bound in [("unknown",3,h,2),("key-images",0,h,2),("key-images",3,h,0),("key-images",3,h,1000001),("key-images",3,"z"*64,2),("key-images",4,h,2)]:
    with self.assertRaises(ValueError):compress(p/"input",p/"rejected",section,count,digest,bound)
    self.assertFalse((p/"rejected").exists())
if __name__=="__main__":unittest.main()
