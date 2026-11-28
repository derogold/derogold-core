"""Fail-closed archive value decoding; emits existing DGOUT001 codec bytes."""
import struct
from output_key import decode_output_key

FIELDS = (
    (bytes.fromhex("01110101010102010104016a0c10") + b"\x0apublic_key\x0a\x80", 32),
    (b"\x10transaction_hash\x0a\x80", 32),
    (b"\x0bunlock_time\x05", 8),
    (b"\x0coutput_index\x07", 2),
)

def decode_output_value(value):
    pos, fields = 0, []
    for marker, size in FIELDS:
        if value[pos:pos+len(marker)] != marker:
            raise ValueError("unexpected output value field")
        pos += len(marker)
        field = value[pos:pos+size]
        if len(field) != size:
            raise ValueError("truncated output value")
        fields.append(field)
        pos += size
    if pos != len(value):
        raise ValueError("trailing output value bytes")
    public_key, tx_hash, unlock, index = fields
    return public_key, tx_hash, int.from_bytes(unlock, "little"), int.from_bytes(index, "little")

def canonical_record(key, value):
    amount, global_index = decode_output_key(key)
    public_key, tx_hash, unlock, index = decode_output_value(value)
    return b"DGOUT001" + struct.pack("<QI", amount, global_index) + public_key + tx_hash + struct.pack("<HQ", index, unlock)
