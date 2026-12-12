#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Wrap development C4 for the matching experimental CoralFlower player."""
import argparse
import os
import shlex
import subprocess
import tempfile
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
    if size!=len(blob) or size>MAX_SIZE or schema not in (1,2) or any(blob[40:64]): raise ValueError('invalid C4 pack bounds/schema')
    if zlib.crc32(blob[:36])!=header_crc or zlib.crc32(blob[64:])!=crc: raise ValueError('C4 pack checksum mismatch')
    if blob[64:68]!=b'T2C4': raise ValueError('not a shared C4 stream')
    body=struct.unpack_from('<H',blob,68)[0]+struct.unpack_from('<H',blob,72)[0]
    if (schema==1 and body!=size-64) or (schema==2 and blob[64+body:68+body]!=b'T4B1'):
        raise ValueError('C4 collection directory does not match schema')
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

def local_validator(directory):
    # The validator depends only on the checked-in headers and a C11 compiler.
    # A clean author checkout needs no generated CoralFlower firmware assets.
    path=directory/'validate'
    compiler=shlex.split(os.environ.get('CC','cc'))
    if not compiler: raise ValueError('Set CC to a C11 compiler')
    subprocess.run([*compiler,'-std=c11','-DCF4_UI_BINDINGS','-o',path,
                    Path(__file__).resolve().with_name('test_schema.c')],check=True,timeout=30)
    return path

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--validator',type=Path,help='existing UI validator (default: compile a temporary one)')
    p.add_argument('--independent',action='store_true',help='number independent lessons in input order')
    p.add_argument('--walk',type=Path,metavar='TEST_UI',help='simulate each lesson before writing the pack')
    p.add_argument('--credits',type=Path)
    p.add_argument('output',type=Path)
    p.add_argument('lessons',nargs='+',type=Path)
    a=p.parse_args()
    if a.output.suffix!='.tcf4' or a.output.resolve() in [x.resolve() for x in a.lessons]: p.error('use a separate .tcf4 output')
    try:
        with tempfile.TemporaryDirectory(prefix='cf4-validate-') as tmp:
            validator=a.validator.resolve() if a.validator else local_validator(Path(tmp))
            data=envelope(compile_course(a.lessons,validator,a.credits,independent=a.independent))
        if a.walk:
            from walk import walk_pack
            walk_pack(a.lessons,data,a.walk.resolve())
            print(f'PASS simulator: {len(a.lessons)} lesson(s) from this pack')
        a.output.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=a.output.parent) as tmp:
            ready=Path(tmp)/'course.tcf4'
            ready.write_bytes(data)
            ready.replace(a.output)
    except (ValueError,OSError,subprocess.SubprocessError) as exc:
        p.error(str(exc))
    print(f'C4/schema 1 pack: {len(data)}/{MAX_SIZE} bytes; matching experimental firmware required.')
