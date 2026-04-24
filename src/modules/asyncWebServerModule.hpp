#pragma once
#include <ESPAsyncWebServer.h>
#include <configManager.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
#include <LittleFS.h>

// Modular webserver module using interface-based config and concrete renderer
class asyncWebServerModule {
    AsyncWebServer server;
    iConfigProvider* configProvider;
    htmlRenderer* renderer;
public:
    asyncWebServerModule(iConfigProvider* provider, htmlRenderer* rend)
        : server(80), configProvider(provider), renderer(rend) {}

    void begin() {
        // Home page
        server.on("/", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateHomePage();
            request->send(200, "text/html", html);
        });
        // Config form - need to pass the actual config from configProvider
        server.on("/config", HTTP_GET, [this](AsyncWebServerRequest* request) {
            // Convert iConfigProvider data to the format htmlRenderer expects
            std::map<String, std::map<String, String>> config;
            auto sections = configProvider->getFormatSections();
            for (const auto& section : sections) {
                auto keys = configProvider->getKeys(section);
                for (const auto& key : keys) {
                    config[section][key] = configProvider->getValue(section, key);
                }
            }
            String html = renderer->generateConfigFormPage(config, true);
            request->send(200, "text/html", html);
        });
        // Config update (POST)
        server.on("/config/update", HTTP_POST, [this](AsyncWebServerRequest* request) {
            String section = request->getParam("section", true)->value();
            for (size_t i = 0; i < request->params(); ++i) {
                AsyncWebParameter* p = request->getParam(i);
                if (p->name() != "section") {
                    configProvider->setValue(section, p->name(), p->value());
                }
            }
            request->send(200, "text/html", "<html><body><h2>Config updated!</h2><a href='/config'>Back</a></body></html>");
        });
        // Add more routes as needed, using only the interfaces
        server.begin();
    }
};
