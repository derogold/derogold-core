"""Strict archive output-key decoder for the private cutoff exporter.

Numeric tuple ordering is intentional: little-endian DB key order is not
canonical snapshot order. Value decoding and height selection are separate.
"""
import struct

PREFIX = bytes.fromhex("01110101010102010104016a0c080566697273740a046a067365636f6e640c0805666972737405")
MIDDLE = bytes.fromhex("067365636f6e6406")

def decode_output_key(key):
    expected = len(PREFIX) + 8 + len(MIDDLE) + 4
    if len(key) != expected or not key.startswith(PREFIX):
        raise ValueError("unexpected output key layout")
    offset = len(PREFIX) + 8
    if key[offset:offset + len(MIDDLE)] != MIDDLE:
        raise ValueError("unexpected output index field")
    return struct.unpack_from("<Q", key, len(PREFIX))[0], struct.unpack_from("<I", key, offset + len(MIDDLE))[0]

if __name__ == "__main__":
    import unittest
    class Tests(unittest.TestCase):
        def test_bounds(self):
            for amount in (0, 255, 256, 16777216, 2**64-1):
                for index in (0, 255, 256, 2**32-1):
                    key = PREFIX + struct.pack("<Q", amount) + MIDDLE + struct.pack("<I", index)
                    self.assertEqual(decode_output_key(key), (amount, index))
                    for invalid in (key[:-1], key+b"x", b"x"+key[1:]):
                        with self.assertRaises(ValueError): decode_output_key(invalid)
        def test_numeric_order(self):
            keys = [PREFIX + struct.pack("<Q", a) + MIDDLE + struct.pack("<I", 0) for a in (255,256)]
            self.assertNotEqual(sorted(keys), sorted(keys, key=decode_output_key))
    unittest.main()
