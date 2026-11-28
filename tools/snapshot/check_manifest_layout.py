"""Descriptor layout preflight only; does not verify files, roots or consensus."""
def check(m,chunks,expected_identity):
 required=("network","genesis_hash","anchor_height","anchor_hash")
 if any(k not in expected_identity for k in required):raise ValueError("missing trusted identity")
 if any(m.get(k)!=v for k,v in expected_identity.items()):raise ValueError("unexpected identity")
 totals={1:0,2:0,3:0};indexes={1:0,2:0,3:0};previous=0
 for c in chunks:
  kind=c["type"]
  if kind not in totals or kind<previous or c["index"]!=indexes[kind]:raise ValueError("noncontiguous section descriptors")
  if c["uncompressed_bytes"]<=0 or c["compressed_bytes"]<=0:raise ValueError("empty chunk")
  if kind in (1,2) and c["uncompressed_bytes"]%{1:94,2:44}[kind]:raise ValueError("partial fixed record")
  totals[kind]+=c["uncompressed_bytes"];indexes[kind]+=1;previous=kind
 if totals[1]!=m["output_count"]*94 or totals[2]!=m["key_image_count"]*44:raise ValueError("section count/size mismatch")
 if m["consensus_record_count"]!=1 or indexes[3]!=1:raise ValueError("private consensus section policy")
 return dict(status="descriptor preflight only",section_bytes=totals)
