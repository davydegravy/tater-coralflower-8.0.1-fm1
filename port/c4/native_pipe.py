# SPDX-License-Identifier: GPL-3.0-only
"""Simulator pipe shared by transfer and live controller checks."""
import os
import select
import struct
import subprocess

class NativePipe:
    def __init__(self,executable):
        self.process=subprocess.Popen([executable,'rpc'],stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE,stderr=subprocess.PIPE)

    def read_exact(self,n):
        data=b''
        while len(data)<n:
            source=self.process.stdout
            if not select.select([source],[],[],10)[0]: raise TimeoutError('native dispatcher timed out')
            part=os.read(source.fileno(),n-len(data))
            if not part: raise RuntimeError('native dispatcher stopped')
            data+=part
        return data

    def exchange(self,frame):
        data=bytes(frame)
        self.process.stdin.write(struct.pack('<I',len(data))+data)
        self.process.stdin.flush()
        n=struct.unpack('<I',self.read_exact(4))[0]
        assert n<=400
        return list(self.read_exact(n))

    def panel(self,kind=0,control=0,value=100):
        return self.exchange([255,kind,control,value&255,(value>>8)&255])
