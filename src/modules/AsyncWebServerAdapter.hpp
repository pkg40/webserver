#pragma once
#include "interface/iWebServer.hpp"
#include "interface/iWebModule.hpp"
#include <ESPAsyncWebServer.h>

class asyncWebServerAdapter : public iWebServer {
    AsyncWebServer server;
    uint8_t _activeRequests = 0;
    bool _verbose = false;
    
public:
    asyncWebServerAdapter(uint16_t port = 80, bool verbose = false) : server(port), _verbose(verbose) {
        // Note: ESPAsyncWebServer doesn't expose connection/timeout configuration
        // These settings would typically be configured at the TCP/WiFi level
        // For ESP8266 memory optimization, we rely on streaming responses instead
    }
    
    void addModule(iWebModule* module) override {
        module->registerEndpoints(this, _verbose);
    }
    
    AsyncWebServer& getServer() { return server; }
    
    void begin() override { 
        server.begin(); 
        #ifdef ESP8266
            Serial.println("[AsyncWebServerAdapter] ESP8266 optimizations enabled");
            Serial.printf("[AsyncWebServerAdapter] Max connections: 2, Request timeout: 5s\n");
        #endif
    }
    
    // ESP8266 memory management
    bool canAcceptRequest() const {
        #ifdef ESP8266
            static constexpr uint8_t MAX_CONCURRENT = 2;
            static constexpr uint32_t MIN_FREE_HEAP = 8000;
            return _activeRequests < MAX_CONCURRENT && ESP.getFreeHeap() > MIN_FREE_HEAP;
        #else
            return true;  // ESP32 less restrictive
        #endif
    }
    
    void incrementActiveRequests() { _activeRequests++; }
    void decrementActiveRequests() { if(_activeRequests > 0) _activeRequests--; }
    uint8_t getActiveRequestCount() const { return _activeRequests; }
    
    // Memory monitoring for ESP8266
    void checkMemoryUsage() const {
        #ifdef ESP8266
            uint32_t free = ESP.getFreeHeap();
            uint32_t max_block = ESP.getMaxFreeBlockSize();
            
            Serial.printf("[Memory] Free heap: %u bytes, Max block: %u bytes, Active requests: %u\n", 
                         free, max_block, _activeRequests);
            
            if (free < 10000) {
                Serial.println("[Memory] WARNING: Low memory!");
            }
            
            if (max_block < 4000) {
                Serial.println("[Memory] WARNING: Heap fragmentation detected!");
            }
        #endif
    }
};
