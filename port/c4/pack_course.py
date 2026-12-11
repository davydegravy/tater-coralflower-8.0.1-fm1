#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Wrap development C4 for the matching experimental CoralFlower player."""
import argparse
from pathlib import Path
import struct
import zlib
from compile_course import compile_course
IDENT=b'CF8.0.1-TATER'
MAX_SIZE=0xC000

def validate(blob):
    if len(blob)<76 or blob[:8]!=b'TCF4\1\x40\0\0' or blob[8:24]!=IDENT.ljust(16,b'\0'):
        raise ValueError('not a CoralFlower C4/schema-1 pack')
    size,crc,schema,header_crc=struct.unpack_from('<4I',blob,24)
    if size!=len(blob) or size>MAX_SIZE or schema!=1 or any(blob[40:64]): raise ValueError('invalid C4 pack bounds/schema')
    if zlib.crc32(blob[:36])!=header_crc or zlib.crc32(blob[64:])!=crc: raise ValueError('C4 pack checksum mismatch')
    if blob[64:68]!=b'T2C4': raise ValueError('not a shared C4 stream')
    padded=blob.ljust(MAX_SIZE,b'\xff')
    for off in range(3840,MAX_SIZE,4096):
        if padded[off+6:off+8]==b'AT' and padded[off:off+2]!=b'\0\0': raise ValueError('pack resembles an updater record')
    return blob

def envelope(content):
    header=bytearray(64)
    header[:8]=b'TCF4\1\x40\0\0'; header[8:24]=IDENT.ljust(16,b'\0')
    struct.pack_into('<3I',header,24,64+len(content),zlib.crc32(content),1)
    struct.pack_into('<I',header,36,zlib.crc32(header[:36]))
    return validate(bytes(header)+content)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--validator',type=Path,required=True)
    p.add_argument('--credits',type=Path)
    p.add_argument('output',type=Path)
    p.add_argument('lessons',nargs='+',type=Path)
    a=p.parse_args()
    if a.output.suffix!='.tcf4' or a.output.resolve() in [x.resolve() for x in a.lessons]: p.error('use a separate .tcf4 output')
    data=envelope(compile_course(a.lessons,a.validator.resolve(),a.credits))
    a.output.parent.mkdir(parents=True,exist_ok=True); a.output.write_bytes(data)
    print(f'C4/schema 1 pack: {len(data)}/{MAX_SIZE} bytes; matching experimental firmware required.')
