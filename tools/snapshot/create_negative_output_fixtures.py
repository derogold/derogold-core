"""Create deterministic synthetic parser fixtures; contains no real wallet data."""
import hashlib,json,struct,sys
from pathlib import Path
from verify_output_stream import verify

def create(destination):
 root=Path(destination);root.mkdir(mode=0o700)
 def record(amount,index):
  return b"DGOUT001"+struct.pack("<QI",amount,index)+bytes([17])*32+bytes([34])*32+struct.pack("<HQ",0,0)
 a,b,c=record(1,0),record(1,1),record(256,0)
 cases={"valid":(a+b+c,True),"truncated":((a+b+c)[:-1],False),"trailing":(a+b+c+b"x",False),"wrong-magic":(b"BADMAGIC"+a[8:],False),"duplicate":(a+a,False),"missing-index":(a+record(1,2),False),"reordered":(c+a,False),"nonzero-first-index":(b,False),"empty":(b"",False)}
 receipts=[]
 for name,(data,accepted) in cases.items():
  path=root/(name+".bin");path.write_bytes(data)
  try:verify(path);observed=True;error=None
  except ValueError as e:observed=False;error=str(e)
  if observed!=accepted:raise AssertionError(name)
  receipts.append(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),expected_accept=accepted,observed_accept=observed,observed_error=error))
 manifest=dict(scope="synthetic output-stream structure only; not package/import/consensus validation",fixtures=receipts)
 (root/"fixtures.json").write_text(json.dumps(manifest,indent=2)+"\n")
 return manifest
if __name__=="__main__":
 result=create(sys.argv[1]);print(json.dumps(dict(fixtures=len(result["fixtures"]),status="PASS")))
