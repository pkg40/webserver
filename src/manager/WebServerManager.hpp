#pragma once

#include "interface/iWebServer.hpp"
#include "interface/iConfigProvider.hpp"
#include "modules/AsyncWebServerAdapter.hpp"

// Web modules
#include "modules/homeWebModule.hpp"
#include "modules/configWebModule.hpp"
#include "modules/infoWebModule.hpp"
#include "modules/restartWebModule.hpp"
#include "modules/firmwareWebModule.hpp"
#include "modules/fileWebModule.hpp"
#include "modules/schemaManualWebModule.hpp"
#include "modules/imageWebModule.hpp"

// Forward declarations
class htmlRenderer;

/**
 * @brief WebServerManager - Encapsulates complete web server setup with all modules
 * 
 * This class provides a clean interface for applications to get a fully configured
 * web server without needing to know about individual modules or their setup.
 * 
 * Usage:
 *   WebServerManager* webManager = new WebServerManager(config, renderer, 80, true);
 *   if (webManager->initialize()) {
 *       webManager->start();
 *       // Web server is fully operational with all modules
 *   }
 */
class WebServerManager {
private:
    // Core dependencies
    iConfigProvider* _config;
    htmlRenderer* _renderer;
    uint16_t _port;
    bool _verbose;
    
    // Web server
    asyncWebServerAdapter* _webServer;
    
    // Web modules - all encapsulated internally
    homeWebModule* _homeModule;
    configWebModule* _configModule;
    infoWebModule* _infoModule;
    restartWebModule* _restartModule;
    firmwareWebModule* _firmwareModule;
    fileWebModule* _fileModule;
    schemaManualWebModule* _schemaModule;
    imageWebModule* _imageModule;
    
    // Optional config domain registry for multi-config support
    configDomainRegistry* _configRegistry;
    
    bool _initialized;
    
    // Internal setup methods
    bool createWebServer();
    bool createWebModules();
    bool registerWebModules();
    
public:
    /**
     * @brief Constructor
     * @param config Configuration provider for web modules
     * @param renderer HTML renderer for generating pages
     * @param port Port number for web server (default: 80)
     * @param verbose Enable verbose debug output (default: false)
     * @param configRegistry Optional registry for multiple config domains
     */
    WebServerManager(iConfigProvider* config, htmlRenderer* renderer, uint16_t port = 80, bool verbose = false, configDomainRegistry* configRegistry = nullptr);
    
    /**
     * @brief Destructor - cleans up all modules and server
     */
    ~WebServerManager();
    
    /**
     * @brief Initialize the web server and all modules
     * @return true if successful, false on error
     */
    bool initialize();
    
    /**
     * @brief Start the web server
     * @return true if successful, false on error
     */
    bool start();
    
    /**
     * @brief Get access to the underlying web server for custom routes
     * @return Reference to the web server adapter
     */
    asyncWebServerAdapter& getWebServer();
    
    /**
     * @brief Check if the web server is initialized
     * @return true if initialized, false otherwise
     */
    bool isInitialized() const { return _initialized; }
    
    /**
     * @brief Print available routes (for debugging)
     */
    void printAvailableRoutes() const;
};
