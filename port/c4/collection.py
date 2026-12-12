#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build a CoralFlower collection or a self-contained lesson installer folder."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
from pack_course import IDENT, validate, local_validator
from tater_collection import WEB, build_collection, catalog_manifest, catalog_course
from tater_course_stream import FIELD

HERE = Path(__file__).resolve().parent/'installer'
FIT = IDENT.decode()
SILENT = b'\0'
REQUEST = b'\1\7'  # one length-prefixed CF4S_COLLECTION operation


def check_image(image, validator):
    content = validate(image)[64:]
    schema = image[32]
    result = subprocess.run([validator, str(schema)], input=struct.pack('<I', len(content))+content,
                            capture_output=True, check=True, timeout=10)
    if result.stdout != b'\1':
        raise ValueError('CoralFlower rejected the lessons or music directory')
    # The fit validator above already checked each individual bank asset.
    return content, (lambda raw: None) if schema == 2 else None, schema == 2


def extract(record):
    """Keep the title, local jumps, scenes, credits and step count byte-exact."""
    step = record.index(0, 2)+1
    score = SILENT
    for index in range(record[1]):
        length, kind = struct.unpack_from('<HB', record, step)
        end = step+length
        at = step+4
        while at < end:
            tag, size = struct.unpack_from('<BH', record, at)
            data = at+3
            if tag == FIELD['SETUP'] and record[data+1] == 4:  # CF4S_BACKING
                if index or kind or score != SILENT:
                    raise ValueError('Backing must be the first setup in a lesson')
                score = bytes(record[data:data+size])
                record[data:data+size] = REQUEST
                end += len(REQUEST)-size
                size = len(REQUEST)
                struct.pack_into('<H', record, at+1, size)
                struct.pack_into('<H', record, step, end-step)
            at = data+size
        step = end
    return score


def catalog(content, info, credits, *, check, bank):
    course = catalog_course(content, info, credits, check=check, bank=bank)
    course['credits'] = credits
    if not bank:
        for lesson in course['lessons']:
            record = bytearray(base64.b64decode(lesson['record']))
            music = base64.b64encode(extract(record)).decode()
            if music not in course['resources']:
                course['resources'].append(music)
            lesson.update(record=base64.b64encode(record).decode(), music=course['resources'].index(music))
    return course


def create(manifest, output, validator, web=False):
    def load(image):
        return check_image(image, validator)
    if not web:
        if output.suffix != '.tcf4':
            raise ValueError('Use a separate .tcf4 output')
        build_collection(manifest, output, FIT, load, load, HERE/'wrap.mjs', catalog=catalog)
        return
    if output.exists() and (not output.is_dir() or any(output.iterdir())):
        raise ValueError('Use a new or empty folder for the web installer')
    courses = catalog_manifest(manifest, output, FIT, load, catalog)
    data = json.dumps(courses, ensure_ascii=True).encode()
    output.mkdir(parents=True, exist_ok=True)
    for name in ('collection.mjs', 'picker.mjs', 'picker.css'):
        shutil.copyfile(WEB/name, output/name)
    for name in ('wrap.mjs', 'sender.mjs', 'page.mjs'):
        shutil.copyfile(HERE/name, output/name)
    (output/'courses.json').write_bytes(data)
    page = (HERE/'index.html').read_text().replace('CATALOG_SHA256', hashlib.sha256(data).hexdigest())
    (output/'index.html').write_text(page)
    print(f'{len(courses)} courses in {output}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--web', action='store_true', help='write a static installer folder')
    parser.add_argument('manifest', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory() as tmp:
            create(args.manifest, args.output, local_validator(Path(tmp)), args.web)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.error(str(error))
