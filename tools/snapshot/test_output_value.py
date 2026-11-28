import unittest
from output_value import decode_output_value, canonical_record, FIELDS
from output_key import PREFIX, MIDDLE
import struct

class Tests(unittest.TestCase):
    def setUp(self):
        self.value = b"".join(m+v for (m,n),v in zip(FIELDS, (b"p"*32,b"t"*32,struct.pack("<Q",2**64-1),struct.pack("<H",65535))))
    def test_fields(self):
        self.assertEqual(decode_output_value(self.value),(b"p"*32,b"t"*32,2**64-1,65535))
    def test_every_truncation(self):
        for i in range(len(self.value)):
            with self.assertRaises(ValueError): decode_output_value(self.value[:i])
    def test_trailing_and_marker(self):
        for bad in (self.value+b"x",b"x"+self.value[1:]):
            with self.assertRaises(ValueError): decode_output_value(bad)
    def test_codec_layout(self):
        key=PREFIX+struct.pack("<Q",123)+MIDDLE+struct.pack("<I",456)
        self.assertEqual(canonical_record(key,self.value),b"DGOUT001"+struct.pack("<QI",123,456)+b"p"*32+b"t"*32+struct.pack("<HQ",65535,2**64-1))
if __name__ == "__main__": unittest.main()
