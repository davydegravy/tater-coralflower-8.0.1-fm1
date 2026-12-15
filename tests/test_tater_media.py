# SPDX-License-Identifier: GPL-3.0-only
import contextlib
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import tater_media as media


class Captions(unittest.TestCase):
    def test_timed_sources(self):
        for source in ['1\r\n00:00:01,100 --> 00:00:02,000\r\n<i>Tap</i> it.',
                       'WEBVTT\n\n00:01.100 --> 00:02.000 align:start\nTap it.',
                       '0:00:01.100,0:00:02.000\nTap it.',
                       '[0:01.100] Tap it.\n0:02\n[Music]']:
            self.assertEqual(media.captions(source,4),[dict(id=1,start=1.1,end=2,text='Tap it.')])
        cues = media.captions('0:00\nFirst\n0:04\nSecond',7)
        self.assertEqual(cues[1]['start'],4)
        self.assertEqual(cues[0]['end'],4)
        self.assertIsNone(media.captions('Untimed words',10)[0]['start'])

    def test_invalid(self):
        for s in ['', '[Music]', '02:10 --> 02:14\nTap.', '0:03\nHere\n0:01\nThere',
                  '00:00 --> missing\nHello']:
            with self.assertRaises(ValueError):
                media.captions(s,5)

    def cli(self,*args):
        with patch.object(sys,'argv',['tater_media.py',*map(str,args)]),contextlib.redirect_stdout(io.StringIO()) as out:
            media.main()
            return json.loads(out.getvalue())

    @unittest.skipUnless(shutil.which('ffmpeg') and shutil.which('ffprobe'),'requires FFmpeg')
    def test_cached_local_video(self):
        with tempfile.TemporaryDirectory() as tmp,patch.object(media,'CACHE',Path(tmp).resolve()/'cache'):
            video = Path(tmp)/'lesson.mkv'
            subprocess.run(['ffmpeg','-v','error','-f','lavfi','-i','testsrc2=size=320x240:rate=5:duration=4',
                            '-c:v','ffv1',video],check=True)
            transcript = Path(tmp)/'captions.vtt'
            transcript.write_text('WEBVTT\n\n00:00.200 --> 00:03.000\nI turn the dial.')
            args = ('prepare',video,'--captions',transcript)
            r = self.cli(*args,'--mode','off')
            folder = Path(r['session'])
            self.assertFalse(r['transcript_cached'])
            self.assertFalse((folder.parent/'frames').exists())
            frames = ('frames',folder,'--cues','1','--reason','Verify dial','--crop','90:90:8:12')
            with self.assertRaises(SystemExit),contextlib.redirect_stderr(io.StringIO()):
                self.cli(*frames)
            self.assertTrue(self.cli(*args)['transcript_cached'])
            single = self.cli(*frames)
            self.assertEqual(single['extracted'],1)
            key = single['frames'][0]['id']
            self.assertEqual(self.cli(*frames)['extracted'],0)
            self.assertEqual(self.cli(*frames,'--mode','detailed')['extracted'],2)
            self.cli('record',folder,'--seen',key,'--note','Dial is visible.')
            report = self.cli('report',folder)
            self.assertEqual((report['frames_extracted'],report['frame_views']),(3,1))
            self.assertIsNone(report['reported_tokens'])
            self.cli('record',folder,'--note','Measured usage','--tokens',12,'--human-minutes',1.5)
            self.assertEqual(self.cli('report',folder)['reported_tokens'],12)
            transcript.write_text('New words')
            self.assertNotEqual(self.cli(*args)['session'],str(folder))


if __name__ == '__main__':
    unittest.main()
