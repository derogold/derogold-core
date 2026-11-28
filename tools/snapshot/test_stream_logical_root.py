import io,re,unittest
from pathlib import Path
from stream_logical_root import logical_root,state_header
SOURCE=Path(__file__).resolve().parents[2]/"src/cryptotest/main.cpp"
text=SOURCE.read_text()
def vector(name):
 match=re.search(r"const std::string "+name+r"\s*=\s*((?:\s*\"[^\"]*\")+)\s*;",text)
 if not match:raise ValueError("missing core golden vector: "+name)
 return "".join(re.findall(r"\"([^\"]*)\"",match[1]))
M=dict(format_version=1,network="mainnet",genesis_hash=bytes(range(0x20,0x40)).hex(),anchor_height=2700000,anchor_hash="088438ac255023638252a926c0ff4177a90224a90453d5764902d1f844e3394c",anchor_previous_hash=bytes(range(0x55,0x75)).hex(),anchor_timestamp=1702454231,anchor_major_version=4,anchor_minor_version=0,cumulative_difficulty=89906083563503,already_generated_coins=1829293564005886,already_generated_transactions=31263053,output_count=1,key_image_count=1,consensus_record_count=1)
class Tests(unittest.TestCase):
 def test_core_golden_vector(self):
  sections=[bytes.fromhex(vector(n)) for n in ("expectedOutputHex","expectedKeyImageHex","expectedConsensusHex")]
  for size in (1,7,94,8192):
   self.assertEqual(logical_root(M,[io.BytesIO(b) for b in sections],size),vector("expectedRoot"))
 def test_transport_independence(self):
  other=dict(M,source_commit="different",chunks=["repacked"])
  self.assertEqual(state_header(M),state_header(other))
 def test_header_bounds(self):
  for changes in (dict(network="x"*33),dict(anchor_hash="00"),dict(output_count=-1)):
   with self.assertRaises((ValueError,OverflowError,__import__("struct").error)):state_header(dict(M,**changes))
if __name__=="__main__":unittest.main()
