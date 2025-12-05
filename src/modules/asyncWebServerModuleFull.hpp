#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <configManager.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
#if defined(ESP32)
#  include <Update.h>
#elif defined(ESP8266)
#  include <Update.h>
#endif


// Full-featured modular webserver module using interface-based config and renderer

class asyncWebServerModuleFull {
    AsyncWebServer server;
    iConfigProvider* configProvider;
    htmlRenderer* renderer;

  public:
    asyncWebServerModuleFull(iConfigProvider* provider, htmlRenderer* rend)
        : server(80), configProvider(provider), renderer(rend) {}

    void begin() {
        // Home page
        server.on("/", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateHomePage();
            request->send(200, "text/html", html);
        });
        // Info page
        server.on("/info", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateInfoPage();
            request->send(200, "text/html", html);
        });
        // Config form
        server.on("/config", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateConfigFormPage(configProvider, true);
            request->send(200, "text/html", html);
        });
        // All sections page
        server.on("/all", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateAllSectionsPage();
            request->send(200, "text/html", html);
        });
        // Config update (POST)
        server.on("/config/update", HTTP_POST, [this](AsyncWebServerRequest* request) {
            String section = request->getParam("section", true)->value();
            for (size_t i = 0; i < request->params(); ++i) {
                const AsyncWebParameter* p = request->getParam(i);
                if (p->name() != "section") {
                    configProvider->setValue(section, p->name(), p->value());
                }
            }
            request->send(200, "text/html",
                          "<html><body><h2>Config updated!</h2><a "
                          "href='/config'>Back</a></body></html>");
        });
        // LittleFS file list
        server.on("/files", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateSPIFFSFileListPage();
            request->send(200, "text/html", html);
        });
        // File view
        server.on("/files/view", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html;
            if (!request->hasParam("name")) {
                html = renderer->generateConfigErrorPage("Missing file name");
                request->send(400, "text/html", html);
                return;
            }
            String filename = request->getParam("name")->value();
            File file = LittleFS.open(filename, "r");
            bool fileFound = file && file.size() > 0;
            String content = fileFound ? file.readString() : "";
            if (!fileFound) {
                html = String("<html><head><meta charset='UTF-8'><title>File Not Found</title>") + embeddedStyle + "</head><body>";
                html += "<h1 style='color:red;'>File Not Found</h1>";
                html += "<table class='config-table'><tr><td style='background:#ffd6d6;'>";
                html += "File <code>" + filename + "</code> not found.";
                html += "</td></tr></table>";
                html += "<br><a href='/files'>Back to Files</a> | <a href='/home'>Home</a></body></html>";
            } else {
                html = renderer->generateFileContentPage(filename, content, fileFound);
            }
            if (file) file.close();
            request->send(200, "text/html", html);
        });
        // File download
        server.on("/download", HTTP_GET, [this](AsyncWebServerRequest* request) {
            if (!request->hasParam("filename")) {
                request->send(400, "text/plain", "Missing 'filename' parameter");
                return;
            }
            String filename = "/" + request->getParam("filename")->value();
            if (!LittleFS.exists(filename)) {
                request->send(404, "text/plain", "File not found: " + filename);
                return;
            }
            File file = LittleFS.open(filename, "r");
            request->send(file, filename, "application/octet-stream");
        });
        // Upload page
        server.on("/upload", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateUploadPage();
            request->send(200, "text/html", html);
        });
        // Upload handler
        server.on(
            "/upload", HTTP_POST,
            [](AsyncWebServerRequest* request) {
                request->send(200, "text/html",
                              "<html><body><h2>File uploaded!</h2><a href='/files'>Back "
                              "to Files</a></body></html>");
            },
            [](AsyncWebServerRequest* request, String filename, size_t index,
               uint8_t* data, size_t len, bool final) {
                static File uploadFile;
                if (index == 0) {
                    if (LittleFS.exists("/" + filename)) LittleFS.remove("/" + filename);
                    uploadFile = LittleFS.open("/" + filename, FILE_WRITE);
                }
                if (uploadFile) uploadFile.write(data, len);
                if (final && uploadFile) uploadFile.close();
            });
        // Firmware update page
        server.on("/firmware", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateFirmwareUpdatePage();
            request->send(200, "text/html", html);
        });
        // Firmware update handler
        server.on(
            "/update", HTTP_POST,
            [](AsyncWebServerRequest* request) {
                request->send(
                    200, "text/html",
                    "<html><body><h2>Firmware updated! Rebooting...</h2></body></html>");
                delay(1000);
                ESP.restart();
            },
            [](AsyncWebServerRequest* request, String filename, size_t index,
               uint8_t* data, size_t len, bool final) {
                static size_t totalReceived = 0;
                static size_t contentLen = 0;
                if (index == 0) {
                    contentLen = request->contentLength();
                    totalReceived = 0;
                    if (!Update.begin()) Update.printError(Serial);
                }
                totalReceived += len;
                if (Update.write(data, len) != len) Update.printError(Serial);
                if (final) {
                    if (Update.end(true)) {
                        Serial.printf("OTA Complete. Total: %u bytes\n", totalReceived);
                    } else {
                        Update.printError(Serial);
                    }
                }
            });
        // Restart page
        server.on("/restart", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = renderer->generateRestartPage();
            request->send(200, "text/html", html);
            delay(500);
            ESP.restart();
        });
        // Schema manual
        server.on("/schema_manual", HTTP_GET, [](AsyncWebServerRequest* request) {
            request->send(LittleFS, "/schema_manual.html", "text/html", false);
        });
        server.begin();
    }
};
