#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <htmlRenderer/htmlRenderer.hpp>

class homeWebModule : public iWebModule {
    htmlRenderer* _renderer;
    
public:
    homeWebModule(htmlRenderer* rend) : _renderer(rend) {}
    
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto* adapter = static_cast<asyncWebServerAdapter*>(serverIface);
        auto& server = adapter->getServer();

        server.on("/", HTTP_GET, [this, adapter](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            if (!adapter->canAcceptRequest()) {
                adapter->decrementActiveRequests();
                request->send(503, "text/plain", "Service temporarily busy");
                return;
            }
            
            // Use original string-based method for consistency
            String html = _renderer->generateHomePage();
            request->send(200, "text/html", html);
            
            adapter->decrementActiveRequests();
        });
        
        server.on("/home", HTTP_GET, [this, adapter](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            if (!adapter->canAcceptRequest()) {
                adapter->decrementActiveRequests();
                request->send(503, "text/plain", "Service temporarily busy");
                return;
            }
            
            String html = _renderer->generateHomePage();
            request->send(200, "text/html", html);
            
            adapter->decrementActiveRequests();
        });
        
        if (verbose) {
            Serial.println("[HomeWebModule] Registered endpoints: /, /home");
            Serial.println("[HomeWebModule] Using original HTML renderer");
        }
    }
};
