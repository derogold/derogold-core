import struct,unittest
from encode_manifest import encode
from test_stream_logical_root import M,vector
from stream_logical_root import state_header
MANIFEST=dict(M,min_reader_version=1,source_commit="0123456789abcdef",source_db_schema_version=3)
def chunks_from_reference():
 data=bytes.fromhex(vector("expectedManifestHex"))
 # Header length + min-reader + source string + schema + chunk count.
 pos=len(state_header(M))+2+2+16+4
 count=struct.unpack_from("<Q",data,pos)[0];pos+=8;chunks=[]
 for _ in range(count):
  kind,index,raw,compressed=struct.unpack_from("<BIQQ",data,pos);pos+=21
  logical=data[pos:pos+32].hex();pos+=32;packed=data[pos:pos+32].hex();pos+=32
  n=struct.unpack_from("<H",data,pos)[0];pos+=2;path=data[pos:pos+n].decode();pos+=n
  chunks.append(dict(type=kind,index=index,uncompressed_bytes=raw,compressed_bytes=compressed,logical_hash=logical,compressed_hash=packed,path=path))
 return chunks
class Tests(unittest.TestCase):
 def test_golden(self):
  self.assertEqual(encode(MANIFEST,chunks_from_reference(),vector("expectedRoot")),bytes.fromhex(vector("expectedManifestHex")))
 def test_rejects(self):
  chunks=chunks_from_reference()
  for path in ("../x","/x","a//b","a/./b","a\\b","C:x","a\x00b"):
   with self.assertRaises(ValueError):encode(MANIFEST,[dict(chunks[0],path=path)],vector("expectedRoot"))
  for bad in (chunks[::-1],[chunks[0],chunks[0]]):
   with self.assertRaises(ValueError):encode(MANIFEST,bad,vector("expectedRoot"))
  with self.assertRaises(ValueError):encode(dict(MANIFEST,format_version=2),chunks,vector("expectedRoot"))
if __name__=="__main__":unittest.main()
