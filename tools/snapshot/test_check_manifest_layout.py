import unittest
from check_manifest_layout import check
class Tests(unittest.TestCase):
 def test_layout_and_identity(self):
  identity=dict(network="mainnet",genesis_hash="1"*64,anchor_height=2700000,anchor_hash="2"*64)
  m=dict(identity,output_count=2,key_image_count=1,consensus_record_count=1)
  c=[dict(type=t,index=0,uncompressed_bytes=n,compressed_bytes=10) for t,n in [(1,188),(2,44),(3,1826)]]
  self.assertEqual(check(m,c,identity)["section_bytes"][1],188)
  for key,value in [("network","testnet"),("anchor_height",0),("anchor_hash","0"*64)]:
   with self.assertRaises(ValueError):check(dict(m,**{key:value}),c,identity)
  with self.assertRaises(ValueError):check(m,c,{})
  for pos,change in [(0,dict(index=1)),(0,dict(uncompressed_bytes=94)),(1,dict(uncompressed_bytes=43)),(2,dict(compressed_bytes=0))]:
   altered=[dict(x) for x in c];altered[pos].update(change)
   with self.assertRaises(ValueError):check(m,altered,identity)
  with self.assertRaises(ValueError):check(m,c[:2],identity)
if __name__=="__main__":unittest.main()
