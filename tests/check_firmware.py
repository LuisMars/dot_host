# SPDX-License-Identifier: GPL-3.0-or-later
"""Validate the standalone image and all public web files. Never touches USB."""
from pathlib import Path
import runpy

root = Path(__file__).resolve().parents[1]
build = root/'build'
plan = (build/'flash_args').read_text().splitlines()
if len(plan)!=2 or not plan[0].startswith('--flash-mode ') or plan[1].split()!=['0x1a00000','dot_host.bin']:
    raise SystemExit('Unexpected flash plan')
binary = (build/'dot_host.bin').read_bytes()
if not 0 < len(binary) <= 0x5ff000:
    raise SystemExit('Image outside the app mailbox size')
generate = runpy.run_path(str(root/'components/dot_host/embed.py'))['generate']
if (build/'esp-idf/dot_host/assets.inc').read_text()!=generate(root/'www'):
    raise SystemExit('Generated site is stale')
for path in sorted((root/'www').rglob('*')):
    if path.is_file() and path.read_bytes() not in binary:
        raise SystemExit('Missing from app binary: '+path.name)
print(f'{len(binary):,} bytes. All current www assets present. Single app image at 0x1a00000.')
