# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a closed table of public assets. No filesystem paths at runtime."""
from pathlib import Path
import re
import sys

TYPES = {'.html':'text/html; charset=utf-8', '.css':'text/css; charset=utf-8',
         '.js':'text/javascript; charset=utf-8', '.json':'application/json',
         '.svg':'image/svg+xml', '.png':'image/png', '.jpg':'image/jpeg',
         '.webp':'image/webp', '.ico':'image/x-icon', '.woff2':'font/woff2'}

def generate(root):
    if root.is_symlink() or not (root / 'index.html').is_file():
        raise ValueError('www must be a directory containing index.html')
    files = []
    code = []
    for path in sorted(root.rglob('*')):
        name = path.relative_to(root).as_posix()
        if path.is_symlink() or any(p.startswith('.') for p in path.relative_to(root).parts):
            raise ValueError('Remove hidden files and symlinks from www: ' + name)
        if path.is_dir():
            continue
        if not re.fullmatch(r'[A-Za-z0-9_./-]{1,180}', name) or path.suffix not in TYPES:
            raise ValueError('Unsupported public file: ' + name)
        data = path.read_bytes()
        symbol = 'file_' + str(len(files))
        code.append(f'static const uint8_t {symbol}[] = {{')
        for i in range(0,len(data),24):
            code.append(','.join(str(b) for b in data[i:i+24])+',')
        code.append('0};')
        files.append(f'{{"/{name}","{TYPES[path.suffix]}",{symbol},sizeof({symbol})-1}},')
    return '\n'.join(code + ['static const site_asset_t assets[] = {'] + files + ['};',''])

if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])), encoding='ascii')
