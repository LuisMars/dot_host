#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lv=managed_components/lvgl__lvgl
if [[ ! -f $lv/lvgl.h ]]; then
    echo "Fetch the app's dependencies with idf.py reconfigure first." >&2
    exit 1
fi
for tool in cmake ninja; do
    if ! command -v "$tool" >/dev/null; then
        for exe in "$HOME"/.espressif/tools/"$tool"/*/{bin/,}"$tool"; do
            if [[ -x "$exe" ]]; then export PATH="$(dirname "$exe"):$PATH"; break; fi
        done
    fi
done
flags=(-DLV_USE_QRCODE=1 -DLV_CONF_SKIP=1 -DLV_FONT_MONTSERRAT_{16,18,20,24,28,32}=1 -DLV_MEM_SIZE=1048576)
cmake -G Ninja -S "$lv" -B build-sim/lv -DLV_CONF_SKIP=ON -DCONFIG_LV_BUILD_DEMOS=OFF \
    -DCONFIG_LV_BUILD_EXAMPLES=OFF -DCONFIG_LV_USE_THORVG_INTERNAL=OFF \
    -DCONFIG_LV_USE_THORVG=OFF -DLV_BUILD_INSTALL=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    "-DCMAKE_C_FLAGS=${flags[*]}"
cmake --build build-sim/lv --parallel 6
cc -std=c11 -O2 -Wall -Wextra -Werror -I main -I "$lv" -Imanaged_components/kodediy__kui/core/{include,src} -I managed_components/kodediy__kui/glass/include -I managed_components/kodediy__kbsp/board/include "${flags[@]}" \
    managed_components/kodediy__kui/glass/src/kui_glass.c main/screen.c tests/screens.c build-sim/lv/liblvgl.a -lm -o build-sim/screens
build-sim/screens
python3 tests/check_qr.py
python3 tests/test_host.py
