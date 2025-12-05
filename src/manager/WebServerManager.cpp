#include "manager/WebServerManager.hpp"
#include "htmlRenderer/htmlRenderer.hpp"
#include <configManager.hpp>
#include <interface/iFileSystemProvider.hpp>
#include <Arduino.h>

WebServerManager::WebServerManager(iConfigProvider* config, htmlRenderer* renderer, uint16_t port, bool verbose, configDomainRegistry* configRegistry)
    : _config(config), _renderer(renderer), _port(port), _verbose(verbose),
      _webServer(nullptr),
      _homeModule(nullptr), _configModule(nullptr), _infoModule(nullptr),
      _restartModule(nullptr), _firmwareModule(nullptr), _fileModule(nullptr),
      _schemaModule(nullptr), _imageModule(nullptr),
      _configRegistry(configRegistry),
      _initialized(false) {
}

WebServerManager::~WebServerManager() {
    // Clean up web modules
    delete _homeModule;
    delete _configModule;
    delete _infoModule;
    delete _restartModule;
    delete _firmwareModule;
    delete _fileModule;
    delete _schemaModule;
    delete _imageModule;
    
    // Clean up web server
    delete _webServer;
}

bool WebServerManager::initialize() {
    if (_verbose) Serial.println("🌐 WebServerManager: Initializing...");
    
    if (!_config || !_renderer) {
        Serial.println("❌ WebServerManager: Config and renderer are required!");
        return false;
    }
    
    if (!createWebServer()) return false;
    if (!createWebModules()) return false;
    if (!registerWebModules()) return false;
    
    _initialized = true;
    
    if (_verbose) Serial.println("✅ WebServerManager: Initialization complete");
    return true;
}

bool WebServerManager::createWebServer() {
    if (_verbose) Serial.println("🌐 WebServerManager: Creating web server adapter...");
    
    _webServer = new asyncWebServerAdapter(_port, _verbose);
    
    if (_verbose) Serial.println("✅ WebServerManager: Web server adapter created");
    return true;
}

bool WebServerManager::createWebModules() {
    if (_verbose) Serial.println("📋 WebServerManager: Creating web modules...");
    
    // Get filesystem provider from configManager if available
    iFileSystemProvider* fsProvider = nullptr;
    // Use static_cast since RTTI is disabled - we know configManager is the implementation
    configManager* cfgMgr = static_cast<configManager*>(_config);
    if (cfgMgr) {
        fsProvider = cfgMgr->getFileSystemProvider();
        if (_verbose) {
            if (fsProvider) {
                Serial.println("✅ WebServerManager: Filesystem provider obtained from configManager");
            } else {
                Serial.println("⚠️ WebServerManager: ConfigManager returned null filesystem provider");
            }
        }
    } else {
        if (_verbose) Serial.println("⚠️ WebServerManager: Config is not a configManager instance");
    }
    
    // Create all web modules
    _homeModule = new homeWebModule(_renderer);
    _configModule = new configWebModule(_config, _renderer, _configRegistry);
    _infoModule = new infoWebModule(_renderer);
    _restartModule = new restartWebModule(_renderer);
    _firmwareModule = new firmwareWebModule(_renderer);
    _fileModule = new fileWebModule(_renderer, fsProvider);
    _schemaModule = new schemaManualWebModule();
    _imageModule = new imageWebModule();
    
    if (_verbose) Serial.println("✅ WebServerManager: Web modules created");
    return true;
}

bool WebServerManager::registerWebModules() {
    if (_verbose) Serial.println("📝 WebServerManager: Registering web modules...");
    
    // Register all modules with the web server
    _webServer->addModule(_homeModule);
    _webServer->addModule(_configModule);
    _webServer->addModule(_infoModule);
    _webServer->addModule(_restartModule);
    _webServer->addModule(_firmwareModule);
    _webServer->addModule(_fileModule);
    _webServer->addModule(_schemaModule);
    _webServer->addModule(_imageModule);
    
    if (_verbose) Serial.println("✅ WebServerManager: Web modules registered");
    return true;
}

bool WebServerManager::start() {
    if (!_initialized) {
        Serial.println("❌ WebServerManager: Must initialize before starting!");
        return false;
    }
    
    if (_verbose) Serial.println("🚀 WebServerManager: Starting web server...");
    
    // Start the web server
    _webServer->begin();
    
    if (_verbose) {
        Serial.println("✅ WebServerManager: Web server started");
        printAvailableRoutes();
    }
    
    return true;
}

asyncWebServerAdapter& WebServerManager::getWebServer() {
    return *_webServer;
}

void WebServerManager::printAvailableRoutes() const {
    Serial.println("📋 WebServerManager: Available routes:");
    Serial.println("   /        - Home page");
    Serial.println("   /home    - Home page");  
    Serial.println("   /config  - Configuration form");
    Serial.println("   /info    - System information");
    Serial.println("   /restart - System restart");
    Serial.println("   /firmware - Firmware update page");
    Serial.println("   /update  - Firmware upload endpoint (POST)");
    Serial.println("   /files   - File listing");
    Serial.println("   /files/list - File listing (same as /files)");
    Serial.println("   /files/view?name=<file> - File viewer");
    Serial.println("   /files/view?name=<file>&as_html=1 - View file as HTML");
    Serial.println("   /download?filename=<file> - File download");
    Serial.println("   /downloadPage - File download selection page");
    Serial.println("   /files/download?filename=<file> - File download (alt)");
    Serial.println("   /upload  - File upload page");
    Serial.println("   /schema_manual - Configuration schema documentation");
    Serial.println("   /favicon.ico - Favicon (PNG/JPG/ICO)");
    Serial.println("   /favicon.png - PNG Favicon");
    Serial.println("   /favicon.jpg - JPEG Favicon");
    Serial.println("   [Images]  - Automatic MIME type serving for image files");
}
