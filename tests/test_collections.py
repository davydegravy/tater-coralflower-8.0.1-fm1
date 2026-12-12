# SPDX-License-Identifier: GPL-3.0-only
"""Cross-check the JS compiler, Python reader and allocation-free C reader."""
from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from tater_collection import catalog_course, read_bank, short_label
from tater_course_stream import FIELD, Step, write_transfer, read_content
from tater_scene import compile_scene


def entry(title, author, song):
    card = Step(1,0,((FIELD['TEXT'],compile_scene("card",title)),))
    pack = write_transfer([(1,title,[card])],song,'example')
    return catalog_course(pack[32:-1024],dict(title=title,author=author,id=title,fit='example'),
                          check=valid_music if song else None)


def valid_music(raw):
    if raw not in (b'one', b'two'):
        raise ValueError('unknown resource')


@unittest.skipUnless(shutil.which('node'), 'Node is needed for the shared browser compiler')
class Collections(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.wrapper = Path(self.tmp.name)/'fixture.mjs'
        self.wrapper.write_text('export const fit="example"; export const wrap=bytes=>({bytes,size:bytes.length,limit:30000});')
        self.program = ROOT/'tools/collection/build.mjs'
        self.first = entry('One','Artist A',b'one')
        self.second = entry('Two','Artist B',b'two')

    def build(self, entries, error=None):
        p = subprocess.run(['node',self.program,self.wrapper],input=json.dumps(dict(courses=entries)).encode(),
                           stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=15)
        if error:
            self.assertNotEqual(p.returncode,0)
            self.assertIn(error,p.stderr.decode())
            return
        self.assertEqual(p.returncode,0,p.stderr)
        return p.stdout

    def test_renumber_credits_and_shared_music(self):
        image = self.build([self.first,self.first,self.second])
        programs,bank = read_content(image,lambda step,n,supports: None)
        self.assertEqual(len(programs),3)
        self.assertEqual(bank[4],2)
        self.assertEqual(read_bank(bank,3,valid_music),[
            ('Artist A','One',b'one'),('Artist A','One',b'one'),('Artist B','Two',b'two')])
        self.assertEqual(short_label('Artist A'),'Artist A')
        self.assertLessEqual(len(short_label('A rather lengthy course title')),24)
        with self.assertRaises(ValueError):
            short_label('not\na label')

    def test_music_in_setup_only(self):
        content = self.build([entry('Study','Guest',b'')])
        _,bank = read_content(content,lambda step,n,supports: None)
        self.assertEqual(read_bank(bank,1),[('Guest','Study',None)])
        with self.assertRaises(ValueError):
            read_bank(bank,1,valid_music)

    def test_limits_and_incompatible_sources(self):
        self.build([], 'at least one')
        self.build([self.first,entry('Study','Guest',b'')], 'missing music')
        self.build([self.first]*64,'63')
        self.build([self.first,dict(self.second,fit='other')],'matching firmware')
        self.build([self.first,dict(self.second,font='different')],'matching firmware')
        self.build([dict(self.first,resources=[])],'Missing lesson score')
        self.wrapper.write_text('export const fit="example"; export const wrap=bytes=>({bytes,size:bytes.length,limit:50});')
        self.build([self.first],'Over capacity')

    @unittest.skipUnless(shutil.which('cc'),'C compiler required')
    def test_menu_navigation(self):
        output = Path(self.tmp.name)/'menu'
        subprocess.run(['cc','-std=c11','-I',ROOT/'player',ROOT/'tests/menu_navigation.c','-o',output],check=True)
        subprocess.run([output],check=True)

    @unittest.skipUnless(shutil.which('cc'),'C compiler required')
    def test_device_reader(self):
        output = Path(self.tmp.name)/'read'
        subprocess.run(['cc','-std=c11','-I',ROOT/'player',ROOT/'tests/read_collection.c','-o',output],check=True)
        image = self.build([self.first,self.first,self.second])
        _,bank = read_content(image,lambda step,n,supports: None)
        def accepts(raw):
            return subprocess.run([output],input=raw).returncode==0
        self.assertTrue(accepts(bank))
        bad = [bank[:i] for i in (0,4,8,17,len(bank)-1)]
        for off in [0,4,5,6,9,10,19,20,23,24,len(bank)-1]:
            x=bytearray(bank)
            x[off]^=255
            bad.append(bytes(x))
        for b in bad:
            with self.assertRaises(ValueError):
                read_bank(b,3,valid_music)
            self.assertFalse(accepts(b))


if __name__=='__main__':
    unittest.main()
