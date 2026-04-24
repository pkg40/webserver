#pragma once

/**
 * ESP8266 Webserver Optimization Configuration
 * 
 * This file defines ESP8266-specific optimization settings for the webserver library.
 * Include this file before other webserver headers to enable optimizations.
 */

#ifdef ESP8266

// Memory Management Settings
#define WEBSERVER_ESP8266_OPTIMIZED                    1
#define WEBSERVER_MAX_CONCURRENT_REQUESTS              2
#define WEBSERVER_REQUEST_TIMEOUT_MS                   5000
#define WEBSERVER_RESPONSE_TIMEOUT_MS                  3000
#define WEBSERVER_MIN_FREE_HEAP_THRESHOLD              8000
#define WEBSERVER_CRITICAL_HEAP_THRESHOLD              5000
#define WEBSERVER_MEMORY_CHECK_INTERVAL_MS             30000

// Feature Controls
#define WEBSERVER_USE_STREAMING_RESPONSES              1
#define WEBSERVER_USE_STATIC_BUFFERS                   1
#define WEBSERVER_ENABLE_MEMORY_MONITORING             1
#define WEBSERVER_ENABLE_EMERGENCY_MODE                1

// Buffer Sizes
#define WEBSERVER_CONFIG_BUFFER_SIZE                   1024
#define WEBSERVER_HTML_STREAM_CHUNK_SIZE               512
#define WEBSERVER_MAX_UPLOAD_SIZE                      (64 * 1024)  // 64KB

// Disable Memory-Intensive Features
#define WEBSERVER_DISABLE_LARGE_FILE_BROWSER           1
#define WEBSERVER_DISABLE_BULK_CONFIG_OPERATIONS       1
#define WEBSERVER_SIMPLE_ERROR_PAGES                   1

// Connection Management
#define WEBSERVER_CLOSE_CONNECTIONS_AGGRESSIVELY       1
#define WEBSERVER_DISABLE_KEEP_ALIVE                   1

// Debug Settings (disable in production)
#ifdef DEBUG
    #define WEBSERVER_DEBUG_MEMORY_USAGE               1
    #define WEBSERVER_LOG_REQUEST_MEMORY               1
#endif

#else // ESP32 or other platforms

// ESP32 settings - more generous
#define WEBSERVER_MAX_CONCURRENT_REQUESTS              8
#define WEBSERVER_CONFIG_BUFFER_SIZE                   4096
#define WEBSERVER_MAX_UPLOAD_SIZE                      (1024 * 1024)  // 1MB
#define WEBSERVER_USE_STREAMING_RESPONSES              0
#define WEBSERVER_ENABLE_MEMORY_MONITORING             0

#endif

/**
 * Compile-time feature selection macros
 */
#if WEBSERVER_ESP8266_OPTIMIZED

    // Memory-efficient string handling
    #define WEBSERVER_SAFE_STRING_ALLOC(size) \
        (ESP.getFreeHeap() > ((size) * 2 + WEBSERVER_MIN_FREE_HEAP_THRESHOLD))

    // Request acceptance check
    #define WEBSERVER_CAN_ACCEPT_REQUEST() \
        (ESP.getFreeHeap() > WEBSERVER_MIN_FREE_HEAP_THRESHOLD)

    // Emergency mode check
    #define WEBSERVER_IS_EMERGENCY_MODE() \
        (ESP.getFreeHeap() < WEBSERVER_CRITICAL_HEAP_THRESHOLD)

    // Memory monitoring
    #define WEBSERVER_LOG_MEMORY_USAGE() \
        do { \
            if (WEBSERVER_DEBUG_MEMORY_USAGE) { \
                Serial.printf("[Memory] Free: %u, Max block: %u\n", \
                             ESP.getFreeHeap(), ESP.getMaxFreeBlockSize()); \
            } \
        } while(0)

#else

    // Non-ESP8266 platforms - no restrictions
    #define WEBSERVER_SAFE_STRING_ALLOC(size) true
    #define WEBSERVER_CAN_ACCEPT_REQUEST() true
    #define WEBSERVER_IS_EMERGENCY_MODE() false
    #define WEBSERVER_LOG_MEMORY_USAGE() do {} while(0)

#endif

/**
 * Utility macros for ESP8266 optimization
 */
#define WEBSERVER_BEGIN_MEMORY_CRITICAL_SECTION() \
    do { \
        if (WEBSERVER_ESP8266_OPTIMIZED && WEBSERVER_IS_EMERGENCY_MODE()) { \
            return false; \
        } \
    } while(0)

#define WEBSERVER_STREAM_HTML_HEADER(response, title) \
    do { \
        response->print("<!DOCTYPE html><html><head><title>"); \
        response->print(title); \
        response->print("</title>"); \
        response->print("<meta name='viewport' content='width=device-width,initial-scale=1'>"); \
        response->print("<style>body{font-family:Arial,sans-serif;margin:20px;}</style>"); \
        response->print("</head><body>"); \
    } while(0)

#define WEBSERVER_STREAM_HTML_FOOTER(response) \
    do { \
        response->print("</body></html>"); \
    } while(0)

/**
 * ESP8266-specific HTML templates
 */
#ifdef ESP8266

const char WEBSERVER_MINIMAL_CSS[] PROGMEM = R"(
<style>
body{font-family:Arial;margin:15px;background:#f5f5f5;font-size:14px;}
.container{max-width:600px;margin:0 auto;background:white;padding:15px;border-radius:8px;}
.header{text-align:center;color:#333;margin-bottom:20px;}
.btn{display:inline-block;padding:8px 16px;margin:5px;background:#007bff;color:white;text-decoration:none;border-radius:4px;border:none;cursor:pointer;}
.btn:hover{background:#0056b3;}
.warning{background:#fff3cd;padding:10px;border-radius:4px;margin:10px 0;border-left:4px solid #ffc107;}
.error{background:#f8d7da;padding:10px;border-radius:4px;margin:10px 0;border-left:4px solid:#dc3545;}
.info{background:#d1ecf1;padding:10px;border-radius:4px;margin:10px 0;border-left:4px solid:#17a2b8;}
table{width:100%;border-collapse:collapse;margin:10px 0;}
th,td{border:1px solid #ddd;padding:8px;text-align:left;font-size:12px;}
th{background:#f2f2f2;}
@media (max-width:600px){.container{margin:5px;padding:10px;}.btn{display:block;margin:5px 0;text-align:center;}}
</style>
)";

#endif

/**
 * Performance monitoring macros
 */
#if WEBSERVER_DEBUG_MEMORY_USAGE

#define WEBSERVER_MEASURE_MEMORY(label) \
    uint32_t _heap_before_##label = ESP.getFreeHeap(); \
    Serial.printf("[Memory] Before %s: %u bytes\n", #label, _heap_before_##label);

#define WEBSERVER_MEASURE_MEMORY_END(label) \
    uint32_t _heap_after_##label = ESP.getFreeHeap(); \
    Serial.printf("[Memory] After %s: %u bytes (used: %d)\n", #label, \
                 _heap_after_##label, (int32_t)_heap_before_##label - (int32_t)_heap_after_##label);

#else

#define WEBSERVER_MEASURE_MEMORY(label) do {} while(0)
#define WEBSERVER_MEASURE_MEMORY_END(label) do {} while(0)

#endif
