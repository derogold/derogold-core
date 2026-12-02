"""Read-only immutable private package verification. Trusted expected identity,
root and consensus digest must come from separately approved chain evidence.
Does not implement importer/mining/wallet acceptance or establish provenance.
"""
import hashlib,subprocess
from pathlib import Path
from parse_manifest import parse
from check_manifest_layout import check
from verify_compressed_chunk import verify
from stream_logical_root import DOMAIN,state_header
from key_image_record import decode as decode_key
from decode_consensus_record import decode as decode_consensus

def verify_package(directory,manifest_name,identity,expected_root,expected_consensus_hash):
 root=Path(directory).resolve(strict=True);manifest=root/manifest_name
 if Path(manifest_name).name!=manifest_name or manifest.is_symlink():raise ValueError("manifest path")
 with manifest.open("rb") as f:data=f.read(1024*1024+1)
 m,chunks,claimed=parse(data);check(m,chunks,identity)
 if claimed!=expected_root:raise ValueError("untrusted root")
 digest=hashlib.sha256(DOMAIN+state_header(m));last_output=None;last_key=None;counts={1:0,2:0,3:0}
 for c in chunks:
  verify(root,c)
  process=subprocess.Popen(["zstd","-dcq","--",str(root/c["path"])],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
  try:
   content=process.stdout.read(c["uncompressed_bytes"]+1)
   if len(content)!=c["uncompressed_bytes"] or process.wait()!=0:raise ValueError("chunk changed/size")
  finally:
   process.stdout.close()
   if process.poll() is None:process.terminate();process.wait()
  if hashlib.sha256(content).hexdigest()!=c["logical_hash"]:raise ValueError("chunk changed/hash")
  digest.update(content);kind=c["type"]
  if kind==1:
   for offset in range(0,len(content),94):
    record=content[offset:offset+94]
    if record[:8]!=b"DGOUT001":raise ValueError("output framing")
    amount=int.from_bytes(record[8:16],"little");index=int.from_bytes(record[16:20],"little")
    expected=last_output[1]+1 if last_output and amount==last_output[0] else 0
    if (last_output and amount<last_output[0]) or index!=expected:raise ValueError("output order/index")
    last_output=(amount,index);counts[1]+=1
  elif kind==2:
   for offset in range(0,len(content),44):
    key,_=decode_key(content[offset:offset+44],m["anchor_height"])
    if last_key is not None and key<=last_key:raise ValueError("key image order")
    last_key=key;counts[2]+=1
  else:
   decode_consensus(content,m["anchor_height"])
   if hashlib.sha256(content).hexdigest()!=expected_consensus_hash:raise ValueError("consensus identity")
   counts[3]+=1
 if [counts[i] for i in (1,2,3)]!=[m[k] for k in ("output_count","key_image_count","consensus_record_count")]:raise ValueError("counts")
 if digest.hexdigest()!=expected_root:raise ValueError("logical root mismatch")
 return dict(status="PASS private package bytes/structure/expected identity",logical_root=expected_root,counts=counts,provenance="requires separate raw-chain equality proof")

if __name__=="__main__":
 import argparse,json
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument("directory")
 parser.add_argument("manifest_name")
 parser.add_argument("trusted_inputs",help="separately verified JSON; never derive trust from downloaded manifest")
 args=parser.parse_args()
 with open(args.trusted_inputs,"rb") as f:encoded=f.read(65537)
 if len(encoded)>65536:raise ValueError("trusted input size limit")
 trusted=json.loads(encoded)
 result=verify_package(args.directory,args.manifest_name,trusted["identity"],trusted["expected_root"],trusted["expected_consensus_hash"])
 print(json.dumps(result,sort_keys=True))
