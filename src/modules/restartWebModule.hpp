#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <htmlRenderer/htmlRenderer.hpp>

class restartWebModule : public iWebModule {
    htmlRenderer* _renderer;
    
public:
    restartWebModule(htmlRenderer* rend) : _renderer(rend) {}
    
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto* adapter = static_cast<asyncWebServerAdapter*>(serverIface);
        auto& server = adapter->getServer();
        
        server.on("/restart", HTTP_GET, [this, adapter](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            // Use original string-based method
            String html = _renderer->generateRestartPage();
            request->send(200, "text/html", html);
            
            adapter->decrementActiveRequests();
        });
        
        // Add confirmation endpoint
        server.on("/restart/confirm", HTTP_POST, [this, adapter](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            // Send restarting page and then restart
            String html = _renderer->generateRestartPage();
            request->send(200, "text/html", html);
            
            adapter->decrementActiveRequests();
            
            // Perform restart after sending response
            Serial.println("[RestartWebModule] Restart requested via web interface");
            #if defined(ESP8266) || defined(ESP32)
                Serial.printf("[RestartWebModule] Final heap before restart: %u bytes\n", ESP.getFreeHeap());
            #endif
            
            delay(1000);  // Allow response to be sent
            ESP.restart();
        });
        
        if (verbose) {
            Serial.println("[RestartWebModule] Registered endpoints: /restart, /restart/confirm");
            Serial.println("[RestartWebModule] Using original HTML renderer");
        }
    }

private:
    // Unified streaming methods for all platforms
    void streamRestartPage(AsyncResponseStream* response) const {
        response->print("<!DOCTYPE html><html><head><title>Restart Device</title>");
        response->print("<meta name='viewport' content='width=device-width,initial-scale=1'>");
        response->print("<style>");
        response->print("body{font-family:Arial,sans-serif;margin:0;background:linear-gradient(135deg,#ff6b6b,#ffa500);min-height:100vh;}");
        response->print(".container{max-width:600px;margin:0 auto;padding:20px;}");
        response->print(".card{background:rgba(255,255,255,0.95);border-radius:15px;padding:30px;box-shadow:0 8px 32px rgba(0,0,0,0.2);text-align:center;}");
        response->print("h1{color:#333;margin-bottom:20px;}");
        response->print(".warning{background:#fff3cd;border:1px solid #ffeaa7;padding:20px;margin:20px 0;border-radius:10px;border-left:5px solid #ffc107;}");
        response->print(".warning h3{color:#856404;margin-top:0;}");
        response->print(".warning ul{text-align:left;margin:10px 0;}");
        response->print(".buttons{margin:30px 0;}");
        response->print(".btn{display:inline-block;padding:15px 30px;margin:10px;text-decoration:none;border-radius:8px;font-weight:bold;cursor:pointer;border:none;font-size:16px;transition:all 0.3s ease;}");
        response->print(".btn-danger{background:#dc3545;color:white;}.btn-danger:hover{background:#c82333;transform:translateY(-2px);}");
        response->print(".btn-secondary{background:#6c757d;color:white;}.btn-secondary:hover{background:#5a6268;transform:translateY(-2px);}");
        response->print(".info{background:#d1ecf1;padding:15px;border-radius:8px;margin:20px 0;}");
        response->print("@media (max-width:600px){.container{padding:15px;}.card{padding:20px;}.btn{display:block;margin:10px auto;}}");
        response->print("</style></head>");
        
        response->print("<body><div class='container'><div class='card'>");
        response->print("<h1>🔄 Restart Device</h1>");
        
        response->print("<div class='warning'>");
        response->print("<h3>⚠️ Warning</h3>");
        response->print("<p>Restarting the device will:</p>");
        response->print("<ul>");
        response->print("<li>Terminate all active connections</li>");
        response->print("<li>Clear temporary data from memory</li>");
        response->print("<li>Reset all runtime statistics</li>");
        response->print("<li>Reload configuration from flash storage</li>");
        response->print("<li>Reinitialize all system components</li>");
        response->print("</ul>");
        response->print("<p><strong>The restart process typically takes 10-15 seconds.</strong></p>");
        response->print("</div>");
        
        response->print("<div class='info'>");
        #if defined(ESP8266) || defined(ESP32)
            response->printf("<p><strong>Platform:</strong> %s</p>", 
                           #ifdef ESP8266
                           "ESP8266"
                           #else
                           "ESP32"
                           #endif
                           );
            response->printf("<p><strong>Current uptime:</strong> %lu seconds</p>", millis() / 1000);
            response->printf("<p><strong>Free memory:</strong> %u bytes</p>", ESP.getFreeHeap());
        #else
            response->printf("<p><strong>Current uptime:</strong> %lu seconds</p>", millis() / 1000);
        #endif
        response->print("</div>");
        
        response->print("<div class='buttons'>");
        response->print("<form method='POST' action='/restart/confirm' style='display:inline;'>");
        response->print("<input type='submit' value='🔄 Confirm Restart' class='btn btn-danger'>");
        response->print("</form>");
        response->print("<a href='/' class='btn btn-secondary'>❌ Cancel</a>");
        response->print("</div>");
        
        response->print("<p style='margin-top:30px;color:#666;font-size:14px;'>");
        response->print("💡 <strong>Tip:</strong> The device will be accessible again shortly after restart.");
        response->print("</p></div></div></body></html>");
    }
    
    void streamRestartingPage(AsyncResponseStream* response) const {
        response->print("<!DOCTYPE html><html><head><title>Restarting Device</title>");
        response->print("<meta http-equiv='refresh' content='15;url=/'>");
        response->print("<meta name='viewport' content='width=device-width,initial-scale=1'>");
        response->print("<style>");
        response->print("body{font-family:Arial,sans-serif;margin:0;background:linear-gradient(135deg,#4facfe,#00f2fe);min-height:100vh;display:flex;align-items:center;justify-content:center;}");
        response->print(".card{background:rgba(255,255,255,0.95);border-radius:15px;padding:40px;box-shadow:0 8px 32px rgba(0,0,0,0.2);text-align:center;max-width:500px;}");
        response->print("h1{color:#333;margin-bottom:20px;}");
        response->print(".spinner{border:4px solid #f3f3f3;border-top:4px solid #007bff;border-radius:50%;width:50px;height:50px;animation:spin 1s linear infinite;margin:20px auto;}");
        response->print("@keyframes spin{0%{transform:rotate(0deg);}100%{transform:rotate(360deg);}}");
        response->print(".countdown{font-size:24px;color:#007bff;font-weight:bold;margin:20px 0;}");
        response->print("@media (max-width:600px){.card{padding:30px;margin:20px;}}");
        response->print("</style></head>");
        
        response->print("<body><div class='card'>");
        response->print("<h1>🔄 Device Restarting</h1>");
        response->print("<div class='spinner'></div>");
        response->print("<p>Please wait while the device restarts...</p>");
        response->print("<div class='countdown' id='countdown'>15</div>");
        response->print("<p>This page will automatically redirect to the home page in <span id='seconds'>15</span> seconds.</p>");
        
        response->print("<script>");
        response->print("var count=15;");
        response->print("function updateCountdown(){");
        response->print("count--;");
        response->print("document.getElementById('countdown').innerHTML=count;");
        response->print("document.getElementById('seconds').innerHTML=count;");
        response->print("if(count<=0){");
        response->print("document.body.innerHTML='<div class=\"card\"><h2>🔄 Attempting to reconnect...</h2><p>If this page doesn\\'t load automatically, <a href=\"/\">click here</a>.</p></div>';");
        response->print("}");
        response->print("}");
        response->print("setInterval(updateCountdown,1000);");
        response->print("</script>");
        
        response->print("</div></body></html>");
    }
};
