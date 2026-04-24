#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <LittleFS.h>

class imageWebModule : public iWebModule {
private:
    // Helper function to get MIME type from file extension
    String getMimeType(const String& filename) {
        String lower = filename;
        lower.toLowerCase();
        if (lower.endsWith(".png")) return "image/png";
        if (lower.endsWith(".jpg") || lower.endsWith(".jpeg")) return "image/jpeg";
        if (lower.endsWith(".ico")) return "image/x-icon";
        if (lower.endsWith(".gif")) return "image/gif";
        if (lower.endsWith(".svg")) return "image/svg+xml";
        return "application/octet-stream";
    }

public:
    imageWebModule() {}
    
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto& server = static_cast<asyncWebServerAdapter*>(serverIface)->getServer();

        // Favicon routes with proper MIME types
        server.on("/favicon.ico", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[ImageWebModule] /favicon.ico handler entered");
            if (LittleFS.exists("/favicon.ico")) {
                request->send(LittleFS, "/favicon.ico", "image/x-icon");
            } else {
                request->send(404, "text/plain", "Favicon not found");
            }
        });

        server.on("/favicon.png", HTTP_GET, [verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[ImageWebModule] /favicon.png handler entered");
            if (LittleFS.exists("/favicon.png")) {
                if (verbose) Serial.println("[ImageWebModule] favicon.png found in LittleFS, serving...");
                request->send(LittleFS, "/favicon.png", "image/png");
            } else {
                if (verbose) Serial.println("[ImageWebModule] favicon.png NOT found in LittleFS");
                request->send(404, "text/plain", "Favicon not found");
            }
        });

        server.on("/favicon.jpg", HTTP_GET, [verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[ImageWebModule] /favicon.jpg handler entered");
            if (LittleFS.exists("/favicon.jpg")) {
                request->send(LittleFS, "/favicon.jpg", "image/jpeg");
            } else {
                request->send(404, "text/plain", "Favicon not found");
            }
        });

        // Generic image serving route that handles any image file request
        // This uses a wildcard handler that checks if the requested file is an image
        server.onNotFound([this, verbose](AsyncWebServerRequest* request) {
            String path = request->url();
            
            // Only handle GET requests
            if (request->method() != HTTP_GET) {
                request->send(405, "text/plain", "Method not allowed");
                return;
            }
            
            if (verbose) Serial.println("[ImageWebModule] onNotFound checking: " + path);
            
            // Only handle requests that look like image files
            String lowerPath = path;
            lowerPath.toLowerCase();
            if (!lowerPath.endsWith(".png") && !lowerPath.endsWith(".jpg") &&
                !lowerPath.endsWith(".jpeg") && !lowerPath.endsWith(".ico") &&
                !lowerPath.endsWith(".gif") && !lowerPath.endsWith(".svg")) {
                if (verbose) Serial.println("[ImageWebModule] Not an image file: " + path);
                request->send(404, "text/plain", "Not found");
                return;
            }

            if (verbose) Serial.println("[ImageWebModule] Processing image file: " + path);
            
            // Ensure path starts with /
            if (!path.startsWith("/")) {
                path = "/" + path;
            }

            if (LittleFS.exists(path)) {
                String mimeType = getMimeType(path);
                if (verbose) Serial.println("[ImageWebModule] Serving " + path + " as " + mimeType);
                request->send(LittleFS, path, mimeType);
            } else {
                if (verbose) Serial.println("[ImageWebModule] Image file not found in LittleFS: " + path);
                request->send(404, "text/plain", "Image not found");
            }
        });

        if (verbose) Serial.println("[ImageWebModule] Registered favicon and image serving routes");
    }
};
