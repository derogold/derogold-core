import hashlib,io,json,subprocess,sys,tempfile,unittest
from pathlib import Path
from encode_manifest import encode
from parse_manifest import parse
from consensus_record import encode as consensus
from stream_logical_root import logical_root
from test_encode_manifest import MANIFEST
from verify_private_package import verify_package

class Tests(unittest.TestCase):
 def package(self,p,duplicate=False,key_data=None):
  output=b"DGOUT001"+bytes(86)
  sections=[output*(2 if duplicate else 1),b"DGKI0001"+bytes(36),consensus(2700000,[1],[2],[3],bytes(32))]
  if key_data is not None:sections[1]=key_data
  m=dict(MANIFEST,output_count=2 if duplicate else 1,key_image_count=len(sections[1])//44)
  root=logical_root(m,[io.BytesIO(s) for s in sections]);chunks=[]
  for i,s in enumerate(sections,1):
   packed=subprocess.check_output(["zstd","-q","-c"],input=s);name=f"{i}.zst";(p/name).write_bytes(packed)
   chunks.append(dict(type=i,index=0,path=name,uncompressed_bytes=len(s),compressed_bytes=len(packed),logical_hash=hashlib.sha256(s).hexdigest(),compressed_hash=hashlib.sha256(packed).hexdigest()))
  (p/"manifest.bin").write_bytes(encode(m,chunks,root))
  identity={k:m[k] for k in ("network","genesis_hash","anchor_height","anchor_hash")}
  return identity,root,hashlib.sha256(sections[2]).hexdigest()
 def test_positive_and_identity_corruption(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,root,c=self.package(p)
   self.assertEqual(verify_package(p,"manifest.bin",identity,root,c)["counts"],{1:1,2:1,3:1})
   for ident,r,ch in [(dict(identity,network="testnet"),root,c),(identity,"0"*64,c),(identity,root,"0"*64)]:
    with self.assertRaises(ValueError):verify_package(p,"manifest.bin",ident,r,ch)
   original=(p/"manifest.bin").read_bytes()
   (p/"manifest.bin").write_bytes(original[:-32]+bytes(32))
   with self.assertRaisesRegex(ValueError,"logical root mismatch"):verify_package(p,"manifest.bin",identity,"0"*64,c)
   (p/"manifest.bin").write_bytes(original)
   (p/"1.zst").write_bytes(b"corrupt")
   with self.assertRaises(ValueError):verify_package(p,"manifest.bin",identity,root,c)
 def test_self_consistent_duplicate_rejected(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,root,c=self.package(p,True)
   with self.assertRaisesRegex(ValueError,"output order/index"):verify_package(p,"manifest.bin",identity,root,c)
 def test_cross_chunk_duplicate_rejected(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,root,c=self.package(p,True)
   m,chunks,claimed=parse((p/"manifest.bin").read_bytes())
   row=b"DGOUT001"+bytes(86);packed=subprocess.check_output(["zstd","-q","-c"],input=row)
   outputs=[]
   for i in range(2):
    name=f"output-{i}.zst";(p/name).write_bytes(packed)
    outputs.append(dict(type=1,index=i,path=name,uncompressed_bytes=len(row),compressed_bytes=len(packed),logical_hash=hashlib.sha256(row).hexdigest(),compressed_hash=hashlib.sha256(packed).hexdigest()))
   (p/"manifest.bin").write_bytes(encode(m,outputs+chunks[1:],claimed))
   with self.assertRaisesRegex(ValueError,"output order/index"):verify_package(p,"manifest.bin",identity,root,c)
 def test_valid_cross_chunk_indexes(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,_,c=self.package(p,True)
   m,chunks,_=parse((p/"manifest.bin").read_bytes())
   rows=[b"DGOUT001"+bytes(86),b"DGOUT001"+bytes(8)+(1).to_bytes(4,"little")+bytes(74)]
   outputs=[]
   for i,row in enumerate(rows):
    packed=subprocess.check_output(["zstd","-q","-c"],input=row);name=f"part-{i}.zst";(p/name).write_bytes(packed)
    outputs.append(dict(type=1,index=i,path=name,uncompressed_bytes=len(row),compressed_bytes=len(packed),logical_hash=hashlib.sha256(row).hexdigest(),compressed_hash=hashlib.sha256(packed).hexdigest()))
   key=b"DGKI0001"+bytes(36);cw=consensus(2700000,[1],[2],[3],bytes(32))
   root=logical_root(m,[io.BytesIO(b"".join(rows)),io.BytesIO(key),io.BytesIO(cw)])
   (p/"manifest.bin").write_bytes(encode(m,outputs+chunks[1:],root))
   self.assertEqual(verify_package(p,"manifest.bin",identity,root,c)["counts"][1],2)
 def test_key_image_semantic_rejections(self):
  def row(key,height=0):return b"DGKI0001"+bytes([key])*32+height.to_bytes(4,"little")
  for data in (row(1)+row(1),row(2)+row(1),row(1,2700001)):
   with self.subTest(data=data),tempfile.TemporaryDirectory() as d:
    p=Path(d);identity,root,c=self.package(p,key_data=data)
    with self.assertRaises(ValueError):verify_package(p,"manifest.bin",identity,root,c)
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,root,c=self.package(p,key_data=row(1)+row(2,2700000))
   self.assertEqual(verify_package(p,"manifest.bin",identity,root,c)["counts"][2],2)
 def test_cli_trust_input_bounds_and_results(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);identity,root,c=self.package(p)
   trusted=p/"trusted.json";trusted.write_text(json.dumps(dict(identity=identity,expected_root=root,expected_consensus_hash=c)))
   command=[sys.executable,str(Path(__file__).with_name("verify_private_package.py")),str(p),"manifest.bin",str(trusted)]
   result=subprocess.run(command,capture_output=True,text=True)
   self.assertEqual(result.returncode,0,result.stderr)
   self.assertEqual(json.loads(result.stdout)["counts"],{"1":1,"2":1,"3":1})
   for content in ("{" , "{}", " "*65537):
    trusted.write_text(content);result=subprocess.run(command,capture_output=True,text=True)
    self.assertNotEqual(result.returncode,0)
    self.assertEqual(result.stdout,"")
if __name__=="__main__":unittest.main()
