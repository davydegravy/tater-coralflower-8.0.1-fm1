#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Use the existing upstream build with the C4 switch; Linux CI/toolchain only."""
from pathlib import Path
import os
import sys
firmware=Path(__file__).resolve().parents[2]/'firmware'
os.chdir(firmware)
sys.path.insert(0,str(firmware/'tools'))
import build
build.CFLAGS.append('-DTATER_C4_EXPERIMENTAL=1')
raise SystemExit(build.main())
