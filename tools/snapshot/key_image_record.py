"""Strict DGKI0001 decoding for private fixture verification."""
import struct

def decode(record,floor=2700000):
 if len(record)!=44 or record[:8]!=b"DGKI0001":raise ValueError("key-image framing")
 height=struct.unpack_from("<I",record,40)[0]
 if height>floor:raise ValueError("key-image spend after floor")
 return record[8:40],height

def encode(key,height):
 if len(key)!=32 or not 0<=height<=2700000:raise ValueError("key-image bounds")
 return b"DGKI0001"+key+struct.pack("<I",height)
