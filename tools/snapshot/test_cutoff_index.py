import pathlib, subprocess, tempfile, struct, sys
exe=sys.argv[1]
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)
 def run(data,name):
  src=p/(name+".input");src.write_bytes(data)
  out=p/(name+".output")
  return subprocess.run([exe,str(src),str(out)],capture_output=True),out
 row=lambda b,h: bytes([b])*32+struct.pack("<I",h)
 r,o=run(row(2,2700000)+row(1,0),"valid")
 assert r.returncode==0 and o.read_bytes()==bytes([1])*32+bytes([2])*32
 assert subprocess.run([exe,str(p/"valid.input"),str(o)],capture_output=True).returncode!=0
 for name,data in [("late",row(1,2700001)),("duplicate",row(1,1)*2),("truncated",row(1,1)[:-1]),("empty",b"")]:
  r,o=run(data,name);assert r.returncode!=0 and not o.exists(),name
 print("PASS: inclusive cutoff, numeric height decode, hash sorting, duplicate/truncation/empty rejection, overwrite protection")
