"""Capture private reference fixtures, not a consensus snapshot."""
import hashlib, json, pathlib, sys, urllib.request
H = 2700000
EXPECTED = "088438ac255023638252a926c0ff4177a90224a90453d5764902d1f844e3394c"
def rpc(method, params):
    body = json.dumps(dict(jsonrpc="2.0", id="1", method=method, params=params)).encode()
    req = urllib.request.Request("http://127.0.0.1:6969/json_rpc", data=body, headers={"Content-Type":"application/json"})
    with urllib.request.urlopen(req, timeout=15) as response:
        return json.load(response)["result"]["block_header"]
headers = [rpc("getblockheaderbyheight", {"height":h}) for h in range(H-60,H+2)]
if headers[-2]["hash"] != EXPECTED or any(r["height"]!=i for i,r in enumerate(headers,H-60)) or any(b["prev_hash"]!=a["hash"] for a,b in zip(headers,headers[1:])):
    raise ValueError("anchor or parent linkage mismatch")
out = pathlib.Path(sys.argv[1])
with out.open("x") as f:
    json.dump(headers,f,sort_keys=True,indent=2)
print(len(headers), hashlib.sha256(out.read_bytes()).hexdigest())
