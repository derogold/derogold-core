"""Targeted format coverage, not random sampling or full-state verification."""
import json,struct,subprocess,sys,time
from raw_archive_envelope import decode_envelope
from raw_block_outputs import decode_block
from raw_transaction_outputs import decode
from raw_transaction_hash import transaction_hash
heights=sorted(set(range(6))|{225948,500000,1000000,1500000,2000000,2250000,2324999,2325000,2325001,2419999,2420000,2420001,2500000,2600000,2699999,2700000})
rows=[]
for height in heights:
 start=time.monotonic()
 result=subprocess.run([sys.argv[1],sys.argv[2],str(height),str(height)],capture_output=True,check=True)
 data=result.stdout
 if len(data)<12:raise ValueError("frame header")
 h,n=struct.unpack("<IQ",data[:12])
 if h!=height or n!=len(data)-12:raise ValueError("frame identity")
 blob,txs=decode_envelope(data[12:]);block=decode_block(blob)
 if block["miner"]["height"]!=height:raise ValueError("miner height")
 if block["transaction_hashes"]!=[transaction_hash(tx) for tx in txs]:raise ValueError("inclusion")
 outputs=len(block["miner"]["outputs"])+sum(len(decode(tx)["outputs"]) for tx in txs)
 row=dict(height=height,major=block["major_version"],transactions=len(txs),outputs=outputs,envelope_bytes=n,seconds=round(time.monotonic()-start,3))
 rows.append(row);print(json.dumps(row),file=sys.stderr,flush=True)
print(json.dumps(dict(scope="targeted historical formats only",blocks=rows),sort_keys=True))
