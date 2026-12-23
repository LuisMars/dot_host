# Dot Host

Serve a website from a Kode Dot over Wi-Fi. Scan the address with your phone, press a button on the Dot and watch the counter change in your browser. The page lives in the firmware, so you can use it without an internet connection or a computer.

<p align="center"><img src="appdata/screenshots/1.png" alt="Start the server on saved Wi-Fi" width="29%"> <img src="appdata/screenshots/2.png" alt="Change the counter or stop hosting" width="29%"> <img src="appdata/screenshots/3.png" alt="Scan a QR code to open the website" width="29%"></p>

**Simulator previews.** These show a sample address. Use the address on your own Dot. This independent source project is awaiting physical testing.

## What you need

- A Kode Dot running kodeOS with Wi-Fi enabled and a trusted network saved. Without Wi-Fi, hosting stays off. No microSD card or additional module is required.
- A phone or computer on the same network with a modern browser. You can still change the local counter without a browser. A phone hotspot works only if it allows access to connected devices.
- To try the website without hardware, use the [desktop preview](#desktop-preview).

## Using it

1. [Build and install](#building) Dot Host, then open it from Apps. The server stays off until you tap **Start server** or press **A**.
2. Allow up to 30 seconds to connect. Open the full `http://` address, or press Left or Right and scan the QR code. Press either direction again to return to the counter.
3. Press **A** or Up to add one. Down subtracts one. You can also tap the on-screen controls. The count resets on every new server session.
4. Press **B** to stop hosting or cancel a connection. A pending Wi-Fi request may take up to 30 seconds to finish. Holding the bottom button returns to kodeOS.

## What it does

- Serves the files in [www](www/) and a read-only [JSON status endpoint](#use-your-own-page). The browser refreshes every 750 ms while visible and retries after a connection loss.
- Shows the QR code only on request. The number ranges from 0 to 999999.
- Stops serving when the address changes or disappears. Start again and use the new address. Stopping leaves the system Wi-Fi connection alone.

**Use a trusted local network.** Anyone who can reach the Dot can view the page, count and uptime over unencrypted HTTP. There is no login. Keep credentials and personal information out of web files. The demo has no upload or remote control endpoints. Stop hosting explicitly when finished.

## Not there yet

Dot Host joins a saved network. It cannot create an access point. Guest networks with client isolation can prevent a phone from reaching the Dot. The demo needs physical verification before a catalog submission.

---

## Building

Use ESP-IDF **6.1.1** with the ESP32-P4 toolchain active. The first build needs internet access to fetch [Kode SDK v0.1.5](main/idf_component.yml), LVGL 9.6.0 and the other [locked dependencies](dependencies.lock).

```bash
git clone https://github.com/LuisMars/dot_host.git
cd dot_host
idf.py build
python3 tests/check_firmware.py
```

The output is `build/dot_host.bin`. The check verifies the embedded files and that the flash plan contains only this application at `0x1a00000`.

## Installing a build

Use a Dot you control. With kodeOS on screen, connect a USB data cable and replace `PORT` with the serial port. Run [kcli.py](https://github.com/kodediy/KodeOS/blob/main/tools/kcli.py) from a full KodeOS checkout with pyserial installed.

```bash
python path/to/KodeOS/tools/kcli.py -p PORT install build/dot_host.bin
```

Installation resets the board and starts the app. Dot Host stores no counter history, credentials or other application data. The OS manages saved Wi-Fi. For the optional launcher icon, use [appdata](appdata/) and the [icon instructions](https://docs.kode.diy/internals/app-icon) with the project name `dot_host`. If the app fails to start, hold the bottom button and Left for about a second to reset into kodeOS.

## Desktop preview

Run from the root of this project with Python 3 and a C compiler.

```sh
python3 tests/preview.py
```

Open [the local preview](http://127.0.0.1:8766/) on this computer. The preview uses the same embedded file table and C lookup function as the Dot. Python supplies the loopback HTTP listener and simulates a button press every three seconds. Stop with Ctrl+C.

<img src="docs/browser.png" width="300" alt="The connected counter and the Dot's physical button guide in a phone browser">

## Use your own page

Replace `www/index.html`, add your CSS and scripts under `www/`, and run the build again. All supported files in that folder become public, including nested files. Use ASCII filenames with letters, digits, dots, underscores or dashes. The [asset generator](components/dot_host/embed.py) lists the supported extensions and rejects hidden files, symlinks and unrecognized types. URLs are exact and case sensitive. Only the root maps to an index file automatically.

To reuse the component in another ESP-IDF app, copy `components/dot_host/` and a project-level `www/` folder. Add `dot_host` to the consuming component's `PRIV_REQUIRES`. Once your app has a Wi-Fi address, call from a worker task.

```c
#include "dot_host.h"

// Start a static site.
esp_err_t rc = dot_host_start(NULL);
// Later, from the same worker, stop it.
if (rc == ESP_OK) rc = dot_host_stop();
```

To add a read-only API, pass a callback instead of NULL. The callback runs on the HTTP task and returns the JSON byte count. Keep the result below 512 bytes and use a snapshot of shared state. The [example](main/app_main.c) uses an atomic counter. The browser reads `GET /api/status` and receives, for example, `{"value":42,"uptime":61}`. Uptime is seconds since this server session began.

### AstroHopper

The component can be linked into AstroHopper to share a catalog or live pointing information on a local network. Running this standalone example does not run AstroHopper at the same time. Automatic phone location and Web Bluetooth generally require a [secure browser context](https://developer.mozilla.org/en-US/docs/Web/Security/Secure_Contexts). Keep an HTTPS option for those features.

## Tested

- `./test.sh` builds the LVGL screens and checks their bounds against the curved glass. It decodes the rendered QR code when libzbar is installed and tests the asset generator and loopback HTTP responses. Run after fetching the IDF dependencies. Requires CMake, Ninja, a host C/C++ toolchain and Python 3.
- With the preview running, use `node tests/browser.cjs` with Playwright and Chromium installed. The optional `CHROME` variable selects a Chromium executable. Tests cover widths of 320, 390 and 800 pixels, changing values, tab visibility, disconnection and recovery.
- `python3 tests/check_firmware.py` validates the built image without connecting a device.

**Validation status.** Local prototype. Physical Wi-Fi joining, serving a phone on the LAN, scanning the actual display, sleep and stopping on the Dot still need hardware verification.

See [CONTRIBUTING.md](CONTRIBUTING.md) for catalog checks and the hardware checklist. The images in [appdata/screenshots](appdata/screenshots/) are simulator renders. Replace them with board captures before catalog submission.

## Credits and licence

Dot Host uses the [Kode app template](https://github.com/kodediy/kode-app-template), [Kode SDK](https://github.com/kodediy/kode-sdk/tree/v0.1.5), [LVGL](https://github.com/lvgl/lvgl) and [ESP-IDF HTTP server](https://docs.espressif.com/projects/esp-idf/en/stable/esp32p4/api-reference/protocols/esp_http_server.html). The app and simulator draw on [Dot Reader](https://github.com/LuisMars/dot-reader) and [Hue Dot](https://github.com/LuisMars/hue-dot).

[GPL-3.0-or-later](LICENSE) with the [section 7 additional permission](NOTICE.md#additional-permission-under-gnu-gpl-version-3-section-7). Kode Dot and kodeOS are trademarks of Kode. See [NOTICE.md](NOTICE.md) for provenance, third-party terms and redistribution guidance.
