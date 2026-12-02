"""Independent structural verifier for sorted DGOUT001 files.

Checks order and contiguous global indexes, not raw-chain equivalence.
All historical outputs (including spent decoys) must be retained.
"""
import hashlib,json,sys
from pathlib import Path

def verify(path):
    digest=hashlib.sha256();count=0;previous_amount=None;previous_index=None
    with Path(path).open("rb") as f:
        while True:
            record=f.read(94)
            if not record:break
            if len(record)!=94 or record[0:8]!=b"DGOUT001":raise ValueError("record framing")
            amount=int.from_bytes(record[8:16],"little")
            index=int.from_bytes(record[16:20],"little")
            if previous_amount is not None and amount<previous_amount:raise ValueError("amount order")
            expected=previous_index+1 if amount==previous_amount else 0
            if index!=expected:raise ValueError("missing, duplicate or unordered global index")
            digest.update(record);count+=1;previous_amount,previous_index=amount,index
    if not count:raise ValueError("empty stream")
    return dict(records=count,bytes=count*94,sha256=digest.hexdigest(),structural_check="PASS",raw_chain_equivalence="NOT_CHECKED")
if __name__=="__main__":print(json.dumps(verify(sys.argv[1]),sort_keys=True))
