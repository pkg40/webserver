#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
#if defined(ESP32) || defined(ESP8266)
#include <Update.h>
#endif

class firmwareWebModule : public iWebModule {
    htmlRenderer* _renderer;
    
    // Platform-specific upload size limits
    #ifdef ESP8266
        static constexpr size_t MAX_UPLOAD_SIZE = 64 * 1024;  // 64KB max for ESP8266
        static constexpr uint32_t MIN_HEAP_FOR_UPDATE = 12000;  // 12KB minimum
    #else
        static constexpr size_t MAX_UPLOAD_SIZE = 1024 * 1024;  // 1MB for ESP32
        static constexpr uint32_t MIN_HEAP_FOR_UPDATE = 32000;  // 32KB minimum
    #endif
    
public:
    firmwareWebModule(htmlRenderer* rend) : _renderer(rend) {}
    
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto* adapter = static_cast<asyncWebServerAdapter*>(serverIface);
        auto& server = adapter->getServer();
        
        server.on("/firmware", HTTP_GET, [this, adapter](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            // Check memory availability (platform-specific thresholds)
            if (!adapter->canAcceptRequest()) {
                adapter->decrementActiveRequests();
                request->send(503, "text/plain", "Service temporarily busy - try again later");
                return;
            }
            
            #if defined(ESP8266) || defined(ESP32)
                if (ESP.getFreeHeap() < MIN_HEAP_FOR_UPDATE) {
                    adapter->decrementActiveRequests();
                    request->send(503, "text/plain", "Insufficient memory for firmware update");
                    return;
                }
            #endif
            
            // Use original string-based method
            String html = _renderer->generateFirmwareUpdatePage();
            request->send(200, "text/html", html);
            
            adapter->decrementActiveRequests();
        });
        
        server.on(
            "/update", HTTP_POST,
            [adapter](AsyncWebServerRequest* request) {
                // Use streaming response for update completion page
                AsyncResponseStream *response = request->beginResponseStream("text/html");
                response->print("<!DOCTYPE html><html><head><title>Update Complete</title>");
                response->print("<meta http-equiv='refresh' content='10;url=/'>");
                response->print("<style>body{font-family:Arial;text-align:center;margin:50px;}</style></head>");
                response->print("<body><h1>🔧 Firmware Update Complete!</h1>");
                response->print("<p>✅ Firmware updated successfully!</p>");
                response->print("<p>🔄 Device will restart in 3 seconds...</p>");
                response->print("<div id='countdown'>3</div>");
                response->print("<script>var count=3;setInterval(function(){count--;");
                response->print("document.getElementById('countdown').innerHTML=count;if(count<=0)");
                response->print("{document.body.innerHTML='<h2>Restarting...</h2>';}},1000);</script>");
                response->print("</body></html>");
                request->send(response);
                
                delay(1000);
                ESP.restart();
            },
            [adapter](AsyncWebServerRequest* request, String filename, size_t index,
               uint8_t* data, size_t len, bool final) {
                static size_t totalReceived = 0;
                static size_t contentLen = 0;
                static bool updateStarted = false;
                
                if (index == 0) {
                    contentLen = request->contentLength();
                    totalReceived = 0;
                    updateStarted = false;
                    
                    // Platform-specific size and memory checks
                    if (contentLen > MAX_UPLOAD_SIZE) {
                        Serial.printf("[Firmware] Upload too large: %u bytes (max: %u)\n", 
                                    contentLen, MAX_UPLOAD_SIZE);
                        return;
                    }
                    
                    #if defined(ESP8266) || defined(ESP32)
                        if (ESP.getFreeHeap() < 8000) {
                            Serial.println("[Firmware] Insufficient memory for update");
                            return;
                        }
                        
                        Serial.printf("[Firmware] Update starting, size: %u bytes, platform: %s\n", 
                                    contentLen, 
                                    #ifdef ESP8266
                                    "ESP8266"
                                    #else
                                    "ESP32"
                                    #endif
                                    );
                    #endif
                    
                    if (!Update.begin()) {
                        Update.printError(Serial);
                        return;
                    }
                    updateStarted = true;
                }
                
                if (!updateStarted) return;
                
                totalReceived += len;
                
                // Progress monitoring (more frequent for ESP8266 due to memory constraints)
                #ifdef ESP8266
                    if (totalReceived % 4096 == 0) {  // Every 4KB
                        Serial.printf("[Firmware] Progress: %u/%u bytes, Free heap: %u\n", 
                                    totalReceived, contentLen, ESP.getFreeHeap());
                    }
                #else
                    if (totalReceived % 16384 == 0) {  // Every 16KB for ESP32
                        Serial.printf("[Firmware] Progress: %u/%u bytes\n", totalReceived, contentLen);
                    }
                #endif
                
                if (Update.write(data, len) != len) {
                    Update.printError(Serial);
                    return;
                }
                
                if (final) {
                    if (Update.end(true)) {
                        Serial.printf("[Firmware] OTA Complete. Total: %u bytes\n", totalReceived);
                        #if defined(ESP8266) || defined(ESP32)
                            Serial.printf("[Firmware] Final heap: %u bytes\n", ESP.getFreeHeap());
                        #endif
                    } else {
                        Update.printError(Serial);
                    }
                }
            });
            
        if (verbose) {
            Serial.println("[FirmwareWebModule] Registered endpoints: /firmware, /update");
            Serial.printf("[FirmwareWebModule] Max upload size: %u bytes\n", MAX_UPLOAD_SIZE);
        }
    }

private:
    // Unified streaming method for all platforms
    void streamFirmwareUpdatePage(AsyncResponseStream* response) const {
        response->print("<!DOCTYPE html><html><head><title>Firmware Update</title>");
        response->print("<meta name='viewport' content='width=device-width,initial-scale=1'>");
        response->print("<style>body{font-family:Arial;margin:20px;background:#f5f5f5;}");
        response->print(".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:10px;}");
        response->print(".warning{background:#fff3cd;border:1px solid #ffeaa7;padding:15px;margin:10px 0;border-radius:5px;}");
        response->print(".upload-form{background:#f8f9fa;padding:20px;border-radius:5px;margin:20px 0;}");
        response->print("input[type=file]{margin:10px 0;padding:10px;width:100%;box-sizing:border-box;}");
        response->print("input[type=submit]{background:#007bff;color:white;padding:12px 24px;border:none;border-radius:5px;cursor:pointer;font-size:16px;}");
        response->print("input[type=submit]:hover{background:#0056b3;}");
        response->print(".info{background:#d1ecf1;padding:15px;border-radius:5px;margin:10px 0;}");
        response->print("@media (max-width:600px){body{margin:10px;}.container{padding:15px;}}</style></head>");
        
        response->print("<body><div class='container'>");
        response->print("<h1>🔧 Firmware Update</h1>");
        
        response->print("<div class='warning'>");
        response->print("<h3>⚠️ Important Update Information:</h3><ul>");
        response->printf("<li><strong>Maximum file size:</strong> %u KB</li>", MAX_UPLOAD_SIZE / 1024);
        response->print("<li><strong>Supported format:</strong> .bin files only</li>");
        response->print("<li><strong>Power requirement:</strong> Stable power supply essential</li>");
        response->print("<li><strong>Restart:</strong> Device will restart automatically after update</li>");
        response->print("<li><strong>Safety:</strong> Do not power off during update process</li>");
        response->print("</ul></div>");
        
        response->print("<div class='info'>");
        #if defined(ESP8266) || defined(ESP32)
            response->printf("<p><strong>Current Platform:</strong> %s</p>", 
                           #ifdef ESP8266
                           "ESP8266"
                           #else
                           "ESP32"
                           #endif
                           );
            response->printf("<p><strong>Free Memory:</strong> %u bytes</p>", ESP.getFreeHeap());
        #endif
        response->printf("<p><strong>Max Upload Size:</strong> %u KB</p>", MAX_UPLOAD_SIZE / 1024);
        response->print("</div>");
        
        response->print("<div class='upload-form'>");
        response->print("<h3>📁 Select Firmware File</h3>");
        response->print("<form method='POST' action='/update' enctype='multipart/form-data'>");
        response->print("<label for='firmware'>Choose firmware file (.bin):</label><br>");
        response->print("<input type='file' name='firmware' id='firmware' accept='.bin' required><br>");
        response->print("<input type='submit' value='🚀 Upload Firmware' onclick='this.disabled=true;this.value=\"Uploading...\";this.form.submit();'>");
        response->print("</form></div>");
        
        response->print("<p style='text-align:center;margin-top:30px;'>");
        response->print("<a href='/' style='color:#007bff;text-decoration:none;'>← Back to Home</a>");
        response->print("</p></div></body></html>");
    }
};
