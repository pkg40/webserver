# webserver — User Guide

## Overview

The `webserver` library provides a fully-featured device management web interface using ESPAsyncWebServer.  All pages are implemented as independent `iWebModule` objects registered with a central `WebServerManager`.

---

## Prerequisites

```ini
; platformio.ini
lib_deps =
    ESPAsyncWebServer
    AsyncTCP
    webserver
    configManager
```

---

## Quick Setup with WebServerManager

```cpp
#include <manager/WebServerManager.hpp>

iConfigProvider* cfg = &myConfigObj;   // implements iConfigProvider
htmlRenderer renderer;

WebServerManager* web = new WebServerManager(cfg, &renderer, 80, /*verbose=*/true);

void setup() {
    LittleFS.begin();
    if (web->initialize()) {
        web->start();
    }
}
```

This registers all built-in modules at once:

| Route | Module | Purpose |
|-------|--------|---------|
| `/` | homeWebModule | Landing page with links |
| `/config` | configWebModule | Configuration form (read/write JSON via iConfigProvider) |
| `/info` | infoWebModule | Chip info, heap, uptime |
| `/firmware` | firmwareWebModule | OTA upload page |
| `/files` | fileWebModule | LittleFS file browser |
| `/restart` | restartWebModule | Remote restart button |
| `/schema` | schemaManualWebModule | Config schema documentation |

---

## Adding Custom Routes

Retrieve the underlying `AsyncWebServer` to register additional endpoints:

```cpp
AsyncWebServer* server = web->getAsyncWebServer();

server->on("/api/status", HTTP_GET, [](AsyncWebServerRequest* req){
    req->send(200, "application/json", "{\"status\":\"ok\"}");
});
```

Custom routes must be added **before** `web->start()`.

---

## Writing a Custom Module

Implement `iWebModule`:

```cpp
#include <interface/iWebModule.hpp>

class MyApiModule : public iWebModule {
public:
    void registerRoutes(iWebServer* server) override {
        server->on("/api/motor", HTTP_GET, [](AsyncWebServerRequest* req){
            req->send(200, "text/plain", motorStatus());
        });
        server->on("/api/motor/set", HTTP_POST, [](AsyncWebServerRequest* req){
            // parse body and apply setting
            req->send(200);
        });
    }
};
```

Register with the manager:

```cpp
MyApiModule myApi;
web->addModule(&myApi);     // call before initialize()
```

---

## Multi-Domain Config Registry

Expose multiple configuration sections through the `/config` page:

```cpp
configDomainRegistry reg;
reg.add(&wifiCfg);
reg.add(&mqttCfg);

WebServerManager* web = new WebServerManager(cfg, &renderer, 80, true, &reg);
```

---

## HTML Renderer

`htmlRenderer` generates the HTML framework (header, navigation, footer).  Inject custom sections via the renderer API before calling `initialize()`:

```cpp
renderer.setTitle("Motor Controller");
renderer.addNavLink("/api/status", "Status");
```

---

## ESP8266 Compatibility

Use `ESP8266WebServerManager` on ESP8266 devices — it wraps the synchronous `ESP8266WebServer` behind the same interface:

```cpp
#include <manager/ESP8266WebServerManager.hpp>

ESP8266WebServerManager web(cfg, &renderer, 80, true);
web.initialize();
web.start();
// Must call web.handleClient() in loop():
void loop() { web.handleClient(); }
```

---

## Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| Pages not loading | `start()` not called | Call `web->start()` after `initialize()` |
| Firmware upload fails | LittleFS not started | Call `LittleFS.begin()` before `initialize()` |
| Config not saved | `iConfigProvider::save()` not implemented | Implement `save()` in your config class |
| Custom route returns 404 | Route added after `start()` | Add all routes before `start()` |
| Heap overflow during init | Too many modules instantiated | Check `ESP.getFreeHeap()`; disable unused modules |
