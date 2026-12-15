#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run focused C4 checks using existing cc/Python; never installs dependencies."""
from pathlib import Path
import argparse
import os
import shlex
import subprocess
import sys

root=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--generated',type=Path,help='existing CoralFlower generated headers; enables native musical check')
p.add_argument('--sanitize',action='store_true',help='ASan/UBSan for isolated C4 checks (use Linux)')
p.add_argument('--author-only',action='store_true',help='prepare and check the local author tools in build/authoring')
a=p.parse_args()
os.chdir(root)
build=root/('build/authoring' if a.author_only else 'build/parity'); build.mkdir(parents=True,exist_ok=True)
cc=shlex.split(os.environ.get('CC','cc'))
flags=['-std=c11','-Wall','-Wextra','-Wno-unused-function','-O1']
if a.sanitize: flags+=['-g','-fsanitize=address,undefined','-fno-omit-frame-pointer']
def run(*args):
    subprocess.run([str(x) for x in args],check=True,timeout=60)
def compile(name,source,extra=()):
    run(*cc,*flags,*extra,'-o',build/name,root/'port/c4'/source)
def author_checks(generated):
    for name in ('test_ui','test_author_music'):
        run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
            '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/name,f'port/c4/{name}.c')
    run(sys.executable,'-B','port/c4/test_author_music.py','--build',build)
if a.author_only:
    if not a.generated or not a.generated.is_dir():
        p.error('--author-only needs --generated with existing native headers')
    compile('test_schema_ui','test_schema.c',['-DCF4_UI_BINDINGS'])
    author_checks(a.generated.resolve())
    sys.exit(0)
compile('test_schema','test_schema.c')
compile('test_schema_bound','test_schema.c',['-DCF4_BINDINGS'])
compile('test_schema_ui','test_schema.c',['-DCF4_UI_BINDINGS'])
compile('test_engine','test_engine.c')
compile('test_controls','test_controls.c')
compile('test_music_clock','test_music_clock.c')
run(sys.executable,'-B','port/c4/check_schema.py',build/'test_schema')
run(sys.executable,'-B','port/c4/check_compiler.py',build/'test_schema_bound')
run(sys.executable,'-B','port/c4/check_engine.py',build/'test_schema_bound',build/'test_engine')
run(build/'test_controls')
run(build/'test_music_clock')
run(sys.executable,'-B','port/c4/compile_course.py','--validator',build/'test_schema_bound',
    build/'chord.tc4','lessons/01-major-chord.md')
if a.generated:
    generated=a.generated.resolve()
    if not generated.is_dir(): p.error('generated headers do not exist; no toolchain will be installed')
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_native','port/c4/test_native.c')
    run(build/'test_native',build/'chord.tc4')
    author_checks(generated)
    run(sys.executable,'-B','port/c4/check_ui.py',build/'test_schema_ui',build/'test_ui')
    run(sys.executable,'-B','port/c4/check_walk.py')
    run(sys.executable,'-B','port/c4/check_contributors.py',build/'test_ui')
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_performance','port/c4/test_performance.c')
    run(sys.executable,'-B','port/c4/check_performance.py',build/'test_schema_ui',build/'test_performance')
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_session','port/c4/test_session.c')
    run(build/'test_session')
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_play','port/c4/test_play.c')
    run(sys.executable,'-B','port/c4/check_play.py',build/'test_schema_ui',build/'test_play',build)
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_dials','port/c4/test_dials.c')
    run(sys.executable,'-B','port/c4/check_dials.py',build/'test_schema_ui',build/'test_dials')
    run(*cc,'-O1','-g','-w','-std=gnu11','-Ifirmware/tools/emu/web/compat',f'-I{generated}',
        '-Ifirmware/firmware/src','-DEMU_WEB','-o',build/'test_storage','port/c4/test_storage.c')
    run(sys.executable,'-B','port/c4/check_sender.py',build/'test_storage',build/'ui.tc4')
    run(sys.executable,'-B','port/c4/check_collection.py',build)
    run(sys.executable,'-B','port/c4/check_host.py',build/'test_storage',build/'test_schema_ui')
    run(build/'test_storage',build/'ui.tcf4',build/'c4-flash.bin','fresh')
    run(build/'test_storage',build/'ui.tcf4',build/'c4-flash.bin','resume')
else:
    print('Native musical check not run: pass --generated with existing firmware headers.')
