#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <LittleFS.h>
class schemaManualWebModule : public iWebModule {
public:
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto& server = static_cast<asyncWebServerAdapter*>(serverIface)->getServer();
        server.on("/schema_manual", HTTP_GET, [](AsyncWebServerRequest* request) {
            request->send(LittleFS, "/schema_manual.html", "text/html", false);
        });
    }
};
