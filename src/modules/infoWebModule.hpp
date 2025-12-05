#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
class infoWebModule : public iWebModule {
    htmlRenderer* _renderer;
public:
    infoWebModule(htmlRenderer* rend) : _renderer(rend) {}
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto& server = static_cast<asyncWebServerAdapter*>(serverIface)->getServer();
        server.on("/info", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = _renderer->generateInfoPage();
            request->send(200, "text/html", html);
        });
    }
};
