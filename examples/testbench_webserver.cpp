/*
 * ESP8266-Optimized Webserver Testbench
 * Demonstrates memory-efficient webserver implementation with ESP8266 optimizations
 */

#include <Arduino.h>
#include <AsyncWebServerAdapter.hpp>
#include <ESP8266WebServerManager.hpp>
#include <iWebServer.hpp>
#include <iWebModule.hpp>
#include <configWebModule.hpp>
#include <fileWebModule.hpp>
#include <infoWebModule.hpp>
#include <homeWebModule.hpp>
#include <firmwareWebModule.hpp>
#include <restartWebModule.hpp>
#include <schemaManualWebModule.hpp>
#include <configManager.hpp>
#include <htmlRenderer/htmlRenderer.hpp>

#ifdef ESP8266
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif

AsyncWebServerAdapter webServer;
configManager config;
htmlRenderer renderer;
ESP8266WebServerManager* memoryManager = nullptr;

// ESP8266 optimized module pointers
configWebModule* configModule = nullptr;
fileWebModule* fileModule = nullptr;
infoWebModule* infoModule = nullptr;
homeWebModule* homeModule = nullptr;
firmwareWebModule* firmwareModule = nullptr;
restartWebModule* restartModule = nullptr;
schemaManualWebModule* schemaModule = nullptr;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    #ifdef ESP8266
        Serial.println("\n=== ESP8266 Optimized Webserver Testbench ===");
        Serial.printf("Initial free heap: %u bytes\n", ESP.getFreeHeap());
        Serial.printf("Max free block: %u bytes\n", ESP.getMaxFreeBlockSize());
    #else
        Serial.println("\n=== ESP32 Webserver Testbench ===");
    #endif

    // Initialize memory manager for ESP8266
    #ifdef ESP8266
        memoryManager = new ESP8266WebServerManager(&webServer);
    #endif

    // Create modules with memory monitoring
    Serial.println("Creating web modules...");
    
    #ifdef ESP8266
        // Monitor memory during module creation
        uint32_t heapBefore = ESP.getFreeHeap();
    #endif
    
    configModule = new configWebModule(&config, &renderer);
    #ifdef ESP8266
        Serial.printf("configWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    fileModule = new fileWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("fileWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    infoModule = new infoWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("infoWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    homeModule = new homeWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("homeWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    firmwareModule = new firmwareWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("firmwareWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    restartModule = new restartWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("restartWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        heapBefore = ESP.getFreeHeap();
    #endif
    
    schemaModule = new schemaManualWebModule(&renderer);
    #ifdef ESP8266
        Serial.printf("schemaManualWebModule created, heap used: %u bytes\n", heapBefore - ESP.getFreeHeap());
        Serial.printf("Total modules memory usage: %u bytes\n", ESP.getFreeHeap());
    #endif

    // Register modules with verbose output
    Serial.println("Registering web modules...");
    webServer.addModule(configModule);
    webServer.addModule(fileModule);
    webServer.addModule(infoModule);
    webServer.addModule(homeModule);
    webServer.addModule(firmwareModule);
    webServer.addModule(restartModule);
    webServer.addModule(schemaModule);

    // Start server with optimizations
    Serial.println("Starting webserver...");
    webServer.begin();
    
    #ifdef ESP8266
        Serial.println("ESP8266 webserver optimizations active:");
        Serial.println("- Connection limiting: 2 max concurrent");
        Serial.println("- Request timeout: 5 seconds");
        Serial.println("- Response timeout: 3 seconds");
        Serial.println("- Memory monitoring enabled");
        Serial.println("- Streaming HTML responses");
        Serial.printf("Final free heap: %u bytes\n", ESP.getFreeHeap());
        
        // Run initial memory stress test
        if (memoryManager) {
            Serial.println("Running initial memory stress test...");
            memoryManager->performMemoryStressTest();
        }
    #endif
    
    Serial.println("Webserver started successfully!");
    Serial.println("Test endpoints by accessing device IP in browser:");
    Serial.println("  / or /home - Home page");
    Serial.println("  /config - Configuration");
    Serial.println("  /info - System information");
    Serial.println("  /firmware - Firmware update");
    Serial.println("  /restart - Restart device");
}

void loop() {
    #ifdef ESP8266
        // ESP8266 memory monitoring
        if (memoryManager) {
            memoryManager->update();
        }
        
        // Print status every 60 seconds
        static unsigned long lastStatus = 0;
        if (millis() - lastStatus > 60000) {
            Serial.println("\n=== Status Update ===");
            if (memoryManager) {
                memoryManager->printMemoryStatus();
            }
            Serial.printf("Uptime: %lu seconds\n", millis() / 1000);
            lastStatus = millis();
        }
        
        // Handle critical memory situations
        if (ESP.getFreeHeap() < 3000) {
            Serial.println("CRITICAL: Memory extremely low - consider restarting");
        }
    #else
        // ESP32 - less restrictive monitoring
        static unsigned long lastStatus = 0;
        if (millis() - lastStatus > 300000) {  // Every 5 minutes
            Serial.printf("ESP32 Status - Free heap: %u bytes\n", ESP.getFreeHeap());
            lastStatus = millis();
        }
    #endif
    
    // Allow other tasks to run
    delay(100);
}
