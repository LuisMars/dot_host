# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a plain ESP-IDF project using only the reusable component and a new site."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    with tempfile.TemporaryDirectory(prefix="dot_host_consumer_") as folder:
        project = Path(folder)
        shutil.copytree(ROOT / 'components/dot_host', project / 'components/dot_host',
                        ignore=shutil.ignore_patterns('__pycache__'))
        (project / 'main').mkdir()
        (project / 'www').mkdir()
        (project / 'CMakeLists.txt').write_text("""cmake_minimum_required(VERSION 3.22)
set(IDF_TARGET esp32p4)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(component_check)
""")
        (project / 'main/CMakeLists.txt').write_text(
            'idf_component_register(SRCS "main.c" PRIV_REQUIRES dot_host)\n')
        # Link both lifecycle calls. This compile-only fixture has no network setup.
        (project / 'main/main.c').write_text("""#include "dot_host.h"
void app_main(void)
{
    if ( ESP_OK == dot_host_start(NULL) )
    {
        (void)dot_host_stop();
    }
}
""")
        site = b'<!doctype html><title>Standalone component check</title>'
        (project / 'www/index.html').write_bytes(site)
        subprocess.run(['idf.py', 'build'], check=True, cwd=project)
        image = (project / 'build/component_check.bin').read_bytes()
        if site not in image:
            raise SystemExit('Consumer site missing from firmware')
        if any(f.read_bytes() in image for f in (ROOT / 'www').rglob('*')
               if f.is_file() and f.stat().st_size):
            raise SystemExit('Unexpected demo asset in consumer firmware')
        print('Standalone ESP-IDF build passed with only the consumer site.')


if __name__ == '__main__':
    main()
