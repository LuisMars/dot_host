# Dot Host component

Embed a website in an ESP-IDF application and optionally expose an application-defined JSON snapshot at `GET /api/status`. The library handles file packaging, URI lookup and the HTTP server. The application supplies the site, network connection, lifecycle and data. There is no dependency on a display, input controls, the Kode SDK or a particular JSON schema.

## Add it to a project

1. Copy the `dot_host` component directory into your project's `components/` folder. Keep the licence and notices with your distribution.
2. Create `www/index.html` at the project root. Add any public assets under `www/`. The [generator](embed.py) defines the supported extensions and rejects hidden files, symlinks and unsupported names.
3. Add `dot_host` to your application's `PRIV_REQUIRES` in its component CMakeLists.txt. ESP-IDF provides the underlying `esp_http_server` dependency.
4. Build with `idf.py build`. Rebuild after changing web files. At runtime, bring up networking before starting the server.

```text
my_project/
    CMakeLists.txt
    components/dot_host/
    main/CMakeLists.txt
    main/main.c
    www/index.html
```

## Lifecycle

Call the [public API](include/dot_host.h) from one worker task. Use `dot_host_start(NULL)` to serve files alone. The following example adds optional status data.

```c
#include "dot_host.h"
#include <stdio.h>

static int32_t status_json(char *dst, size_t capacity)
{
    return snprintf(dst, capacity, "{\"ready\":true}");
}

esp_err_t start_site(void)
{
    return dot_host_start(status_json);
}

esp_err_t stop_site(void)
{
    return dot_host_stop();
}
```

- One instance listens on port 80. The application decides when to stop or restart it, including on network changes. Stopping leaves the network connection alone.
- The callback runs on the HTTP task. Read shared state safely, keep work short and return the JSON byte count excluding the terminator. A negative return or a length at least as large as the 512-byte buffer produces HTTP 500. Keep callback state valid until stop succeeds.
- A GET to `/` serves `index.html`. Other file paths are case sensitive. An enabled status callback owns `/api/status`. Clients can use a relative URL to stay on the same origin.
- All embedded files and responses are public to anyone who can reach the listener. Use a trusted network. There is no authentication or TLS. Keep secrets out of web assets and responses.

## Verification

The parent project's `tests/test_component.py` builds an isolated ESP32-P4 consumer with ESP-IDF 6.1.1, the component and a new site. It checks the firmware for the consumer's page and any leaked demo files. This is a compile and packaging test. It never connects to a device.

GPL-3.0-or-later with the additional permission in the project's [licence notices](https://github.com/LuisMars/dot_host/blob/main/NOTICE.md).
