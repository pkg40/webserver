# webserver

Modular, interface-based async web server library for ESP32.  Wraps ESPAsyncWebServer behind a clean module system — each feature (config page, file browser, firmware update, restart, info) is an independent `iWebModule` that registers its own HTTP routes.

## Components

| Class | Description |
|-------|-------------|
| `iWebServer` | Abstract web server interface |
| `iWebModule` | Abstract module interface |
| `asyncWebServerAdapter` | ESPAsyncWebServer adapter |
| `WebServerManager` | One-shot setup of all built-in modules |
| `homeWebModule` | Root `/` landing page |
| `configWebModule` | Configuration form page |
| `infoWebModule` | System info page (`/info`) |
| `firmwareWebModule` | OTA firmware upload (`/firmware`) |
| `fileWebModule` | LittleFS file browser |
| `restartWebModule` | Remote restart endpoint |
| `schemaManualWebModule` | Schema documentation page |
| `htmlRenderer` | Shared HTML page generator |

## Quick Start

```cpp
#include <manager/WebServerManager.hpp>

wifiConfig_p cfg;
htmlRenderer renderer;

WebServerManager* web = new WebServerManager(&cfg, &renderer, /*port=*/80, /*verbose=*/true);
if (web->initialize()) {
    web->start();
}
```

See [USERS_GUIDE.md](USERS_GUIDE.md) for full documentation and custom module guide.
