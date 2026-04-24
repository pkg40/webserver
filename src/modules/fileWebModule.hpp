#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
#include <interface/iFileSystemProvider.hpp>

class fileWebModule : public iWebModule {
    htmlRenderer* _renderer;
    iFileSystemProvider* _fsProvider;
public:
    fileWebModule(htmlRenderer* rend, iFileSystemProvider* fsProvider) 
        : _renderer(rend), _fsProvider(fsProvider) {}
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto& server = static_cast<asyncWebServerAdapter*>(serverIface)->getServer();

        server.on("/files/view", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[FileWebModule] /files/view handler entered");
            if (!request->hasParam("name")) {
                String html = _renderer->generateConfigErrorPage("Missing file name");
                request->send(400, "text/html", html);
                return;
            }
            // Ensure filesystem is mounted
            if (!_fsProvider || !_fsProvider->begin()) {
                String html = _renderer->generateConfigErrorPage("Filesystem mount failed");
                request->send(500, "text/html", html);
                return;
            }
            String filename = request->getParam("name")->value();
            if (!filename.startsWith("/")) filename = "/" + filename;
            bool asHtml = request->hasParam("as_html");
            fs::File file = _fsProvider->open(filename.c_str(), "r");
            if (!file) {
                String html = _renderer->generateFileContentPage(filename, "", false);
                request->send(404, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] File not found: " + filename);
                return;
            }
            String content;
            while (file.available()) content += file.readStringUntil('\n') + "\n";
            file.close();
            if (verbose) Serial.println("[FileWebModule] File: " + filename + ", Content length: " + String(content.length()));
            if (asHtml) {
                if (content.length() == 0) {
                    request->send(404, "text/html", "<html><body><h2>File is empty or could not be read.</h2></body></html>");
                    if (verbose) Serial.println("[FileWebModule] File is empty or could not be read: " + filename);
                } else {
                    request->send(200, "text/html", content);
                    if (verbose) Serial.println("[FileWebModule] Served as HTML: " + filename);
                }
            } else {
                String html = _renderer->generateFileContentPage(filename, content, true);
                request->send(200, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] Served as wrapped HTML: " + filename);
            }
        });
        if (verbose) Serial.println("[FileWebModule] Registered /files/view route");

        server.on("/files", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[FileWebModule] /files handler entered");
            if (!_fsProvider) {
                String html = _renderer->generateConfigErrorPage("Filesystem provider not available. Config system may not be initialized.");
                request->send(500, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] ERROR: Filesystem provider is null");
                return;
            }
            // Ensure filesystem is mounted
            if (!_fsProvider->begin()) {
                String html = _renderer->generateConfigErrorPage("Filesystem mount failed");
                request->send(500, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] ERROR: Filesystem mount failed");
                return;
            }
            String html = _renderer->generateSPIFFSFileListPage(_fsProvider);
            request->send(200, "text/html", html);
        });
        
        server.on("/files/list", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (verbose) Serial.println("[FileWebModule] /files/list handler entered");
            if (!_fsProvider) {
                String html = _renderer->generateConfigErrorPage("Filesystem provider not available. Config system may not be initialized.");
                request->send(500, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] ERROR: Filesystem provider is null");
                return;
            }
            // Ensure filesystem is mounted
            if (!_fsProvider->begin()) {
                String html = _renderer->generateConfigErrorPage("Filesystem mount failed");
                request->send(500, "text/html", html);
                if (verbose) Serial.println("[FileWebModule] ERROR: Filesystem mount failed");
                return;
            }
            String html = _renderer->generateSPIFFSFileListPage(_fsProvider);
            request->send(200, "text/html", html);
        });
        if (verbose) Serial.println("[FileWebModule] Registered /files and /files/list routes");

        server.on("/download", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (!request->hasParam("filename")) {
                request->send(400, "text/plain", "Missing 'filename' parameter");
                return;
            }
            // Ensure filesystem is mounted
            if (!_fsProvider || !_fsProvider->begin()) {
                request->send(500, "text/plain", "Filesystem mount failed");
                return;
            }
            String filename = "/" + request->getParam("filename")->value();
            if (verbose) Serial.println("[FileWebModule] Requested filename: " + filename);
            if (!_fsProvider->exists(filename.c_str())) {
                request->send(404, "text/plain", "File not found: " + filename);
                return;
            }
            fs::File file = _fsProvider->open(filename.c_str(), "r");
            request->send(file, filename, "application/octet-stream");
        });

        server.on("/files/download", HTTP_GET, [this, verbose](AsyncWebServerRequest* request) {
            if (!request->hasParam("filename")) {
                request->send(400, "text/plain", "Missing 'filename' parameter");
                return;
            }
            // Ensure filesystem is mounted
            if (!_fsProvider || !_fsProvider->begin()) {
                request->send(500, "text/plain", "Filesystem mount failed");
                return;
            }
            String filename = "/" + request->getParam("filename")->value();
            if (verbose) Serial.println("[FileWebModule] Requested filename: " + filename);
            if (!_fsProvider->exists(filename.c_str())) {
                request->send(404, "text/plain", "File not found: " + filename);
                return;
            }
            fs::File file = _fsProvider->open(filename.c_str(), "r");
            request->send(file, filename, "application/octet-stream");
        });

        server.on("/downloadPage", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = _renderer->generateDownloadPage();
            request->send(200, "text/html", html);
        });
        if (verbose) Serial.println("[FileWebModule] Registered /downloadPage route");

        server.on("/upload", HTTP_GET, [this](AsyncWebServerRequest* request) {
            String html = _renderer->generateUploadPage();
            request->send(200, "text/html", html);
        });

        server.on(
            "/upload", HTTP_POST,
            [](AsyncWebServerRequest* request) {
                request->send(200, "text/html",
                              "<html><body><h2>File uploaded!</h2><a href='/files'>Back to Files</a></body></html>");
            },
            [this](AsyncWebServerRequest* request, String filename, size_t index,
               uint8_t* data, size_t len, bool final) {
                static fs::File uploadFile;
                if (index == 0) {
                    // Ensure filesystem is mounted
                    if (!_fsProvider || !_fsProvider->begin()) {
                        request->send(500, "text/plain", "Filesystem mount failed");
                        return;
                    }
                    String fullPath = "/" + filename;
                    if (_fsProvider->exists(fullPath.c_str())) _fsProvider->remove(fullPath.c_str());
                    uploadFile = _fsProvider->open(fullPath.c_str(), "w");
                }
                if (uploadFile) uploadFile.write(data, len);
                if (final && uploadFile) uploadFile.close();
            });
    }
};
