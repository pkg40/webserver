#pragma once
#include "modules/AsyncWebServerAdapter.hpp"
#include <Arduino.h>

/**
 * @brief ESP8266 Memory Management for Webserver
 * 
 * Provides ESP8266-specific memory monitoring and management for the webserver.
 * This class helps prevent memory exhaustion and heap fragmentation.
 */
class ESP8266WebServerManager {
private:
    asyncWebServerAdapter* _adapter;
    unsigned long _lastMemoryCheck = 0;
    static constexpr unsigned long MEMORY_CHECK_INTERVAL = 30000;  // 30 seconds
    static constexpr uint32_t CRITICAL_HEAP_THRESHOLD = 5000;     // 5KB critical
    static constexpr uint32_t WARNING_HEAP_THRESHOLD = 10000;     // 10KB warning
    static constexpr uint32_t MIN_BLOCK_SIZE_WARNING = 4000;      // 4KB fragmentation warning
    
    bool _emergencyMode = false;
    uint32_t _emergencyModeStartTime = 0;
    static constexpr uint32_t EMERGENCY_MODE_DURATION = 60000;    // 1 minute
    
public:
    ESP8266WebServerManager(asyncWebServerAdapter* adapter) : _adapter(adapter) {}
    
    /**
     * @brief Regular memory monitoring - call from main loop
     */
    void update() {
        #ifdef ESP8266
            unsigned long now = millis();
            if (now - _lastMemoryCheck >= MEMORY_CHECK_INTERVAL) {
                performMemoryCheck();
                _lastMemoryCheck = now;
            }
            
            // Check if emergency mode can be disabled
            if (_emergencyMode && (now - _emergencyModeStartTime) > EMERGENCY_MODE_DURATION) {
                if (ESP.getFreeHeap() > WARNING_HEAP_THRESHOLD) {
                    _emergencyMode = false;
                    Serial.println("[WebServerManager] Emergency mode disabled - memory recovered");
                }
            }
        #endif
    }
    
    /**
     * @brief Check if server can accept new requests
     */
    bool canAcceptRequest() const {
        #ifdef ESP8266
            if (_emergencyMode) {
                return false;  // Reject all requests in emergency mode
            }
            return _adapter->canAcceptRequest();
        #else
            return true;
        #endif
    }
    
    /**
     * @brief Force memory check and cleanup if needed
     */
    void forceMemoryCheck() {
        #ifdef ESP8266
            performMemoryCheck();
        #endif
    }
    
    /**
     * @brief Get current memory status
     */
    void printMemoryStatus() const {
        #ifdef ESP8266
            uint32_t free = ESP.getFreeHeap();
            uint32_t maxBlock = ESP.getMaxFreeBlockSize();
            uint32_t fragmentation = 100 - ((maxBlock * 100) / free);
            
            Serial.printf("[Memory] Free: %u bytes, Max block: %u bytes, Fragmentation: %u%%, Active requests: %u\n",
                         free, maxBlock, fragmentation, _adapter->getActiveRequestCount());
                         
            if (_emergencyMode) {
                Serial.printf("[Memory] EMERGENCY MODE ACTIVE (started %u seconds ago)\n", 
                             (millis() - _emergencyModeStartTime) / 1000);
            }
        #endif
    }
    
    /**
     * @brief Memory stress test for development
     */
    void performMemoryStressTest() {
        #ifdef ESP8266
            Serial.println("=== ESP8266 Memory Stress Test ===");
            
            uint32_t initialHeap = ESP.getFreeHeap();
            Serial.printf("Initial heap: %u bytes\n", initialHeap);
            
            // Test memory allocation patterns
            for (int i = 0; i < 10; i++) {
                // Simulate config data allocation
                String* testStrings = new String[20];
                for (int j = 0; j < 20; j++) {
                    testStrings[j] = String("TestKey") + String(j) + String("=TestValue") + String(j);
                }
                
                Serial.printf("Test %d: Free heap: %u bytes, Max block: %u bytes\n", 
                             i + 1, ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
                
                // Cleanup
                delete[] testStrings;
                
                delay(100);  // Allow for cleanup
            }
            
            uint32_t finalHeap = ESP.getFreeHeap();
            Serial.printf("Final heap: %u bytes, Difference: %d bytes\n", 
                         finalHeap, (int32_t)finalHeap - (int32_t)initialHeap);
            
            if (finalHeap < initialHeap - 1000) {
                Serial.println("WARNING: Potential memory leak detected!");
            }
            
            Serial.println("=== Stress Test Complete ===");
        #endif
    }
    
private:
    void performMemoryCheck() {
        #ifdef ESP8266
            uint32_t freeHeap = ESP.getFreeHeap();
            uint32_t maxBlock = ESP.getMaxFreeBlockSize();
            
            // Check for critical memory conditions
            if (freeHeap < CRITICAL_HEAP_THRESHOLD) {
                if (!_emergencyMode) {
                    _emergencyMode = true;
                    _emergencyModeStartTime = millis();
                    Serial.printf("[WebServerManager] EMERGENCY: Critical memory - %u bytes free\n", freeHeap);
                    Serial.println("[WebServerManager] Emergency mode activated - rejecting new requests");
                }
            }
            else if (freeHeap < WARNING_HEAP_THRESHOLD) {
                Serial.printf("[WebServerManager] WARNING: Low memory - %u bytes free\n", freeHeap);
            }
            
            // Check for heap fragmentation
            if (maxBlock < MIN_BLOCK_SIZE_WARNING) {
                Serial.printf("[WebServerManager] WARNING: Heap fragmentation - max block: %u bytes\n", maxBlock);
            }
            
            // Log current status
            if (_adapter->getActiveRequestCount() > 0 || freeHeap < WARNING_HEAP_THRESHOLD) {
                _adapter->checkMemoryUsage();
            }
        #endif
    }
};

/**
 * @brief Global helper functions for ESP8266 webserver optimization
 */
namespace ESP8266WebServer {
    
    /**
     * @brief Create optimized response headers for ESP8266
     */
    inline void setOptimizedHeaders(AsyncWebServerResponse* response) {
        #ifdef ESP8266
            response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
            response->addHeader("Pragma", "no-cache");
            response->addHeader("Expires", "0");
            response->addHeader("Connection", "close");  // Close connection to free memory
        #endif
    }
    
    /**
     * @brief Safe string allocation for ESP8266
     */
    inline bool safeStringAllocation(size_t size) {
        #ifdef ESP8266
            return ESP.getFreeHeap() > (size * 2 + 8000);  // 2x size + 8KB buffer
        #else
            return true;
        #endif
    }
    
    /**
     * @brief Emergency response for low memory conditions
     */
    inline void sendLowMemoryResponse(AsyncWebServerRequest* request) {
        AsyncResponseStream *response = request->beginResponseStream("text/html");
        response->print("<!DOCTYPE html><html><head><title>Service Unavailable</title></head>");
        response->print("<body style='font-family:Arial;text-align:center;margin:50px;'>");
        response->print("<h1>🚨 Service Temporarily Unavailable</h1>");
        response->print("<p>The device is currently low on memory. Please try again in a few moments.</p>");
        response->printf("<p>Current free memory: %u bytes</p>", ESP.getFreeHeap());
        response->print("<p><a href='javascript:location.reload()'>Retry</a></p>");
        response->print("</body></html>");
        response->setCode(503);
        request->send(response);
    }
}
