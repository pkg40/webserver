#pragma once
#include "interface/iWebModule.hpp"
#include <modules/AsyncWebServerAdapter.hpp>
#include <configManager.hpp>
#include <htmlRenderer/htmlRenderer.hpp>
#include "configDomainRegistry.hpp"
#include <set>

// Define CONFIG_ALLOW_DYNAMIC_SECTIONS to allow creating new sections and modifying format sections
// via web forms. By default, these protections are enabled to prevent config corruption.
// Add -DCONFIG_ALLOW_DYNAMIC_SECTIONS to build_flags in platformio.ini to enable.
#ifndef CONFIG_ALLOW_DYNAMIC_SECTIONS
    #define CONFIG_PROTECT_SECTIONS 1
#else
    #define CONFIG_PROTECT_SECTIONS 0
#endif

class configWebModule : public iWebModule {
    iConfigProvider* _configProvider;
    htmlRenderer* _rendererPtr;
    configDomainRegistry* _registry;  // Optional registry for multiple domains
    
public:
    // Constructor with optional registry for multi-domain support
    configWebModule(iConfigProvider* provider, htmlRenderer* rend, configDomainRegistry* registry = nullptr)
        : _configProvider(provider), _rendererPtr(rend), _registry(registry) {
        // If registry provided and default domain not set, register the provider as default
        if (_registry && _registry->getDefaultDomainName().length() == 0) {
            _registry->registerDomain("default", provider, true);
        }
    }
    
    void registerEndpoints(iWebServer* serverIface, bool verbose = false) override {
        auto* adapter = static_cast<asyncWebServerAdapter*>(serverIface);
        auto& server = adapter->getServer();
        
        // Helper lambda to get config provider for a domain
        auto getDomainProvider = [this](const String& domainName) -> iConfigProvider* {
            // First try static configManager registry (simpler approach)
            configManager* domainConfig = configManager::getDomain(domainName);
            if (domainConfig) {
                return domainConfig;
            }
            // Fall back to registry if provided (backward compatibility)
            if (_registry) {
                iConfigProvider* provider = _registry->getDomain(domainName);
                if (provider) return provider;
            }
            // Fall back to default provider
            return _configProvider;
        };
        
        // Helper lambda to create renderer for a domain (on-demand, memory-efficient)
        auto createDomainRenderer = [this](iConfigProvider* provider) -> htmlRenderer* {
            // Create a temporary renderer for this domain
            // Note: This is a simple approach - in production you might want to cache renderers
            return new htmlRenderer(provider);
        };
        
        // Route: /config (default domain) or /config/<domain>
        server.on("^/config(?:/([^/]+))?$", HTTP_GET, [this, adapter, getDomainProvider, createDomainRenderer](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            // Check if we can handle the request
            if (!adapter->canAcceptRequest()) {
                adapter->decrementActiveRequests();
                request->send(503, "text/plain", "Service temporarily busy - configuration not available");
                return;
            }
            
            #if defined(ESP8266) || defined(ESP32)
                uint32_t minHeap = 
                    #ifdef ESP8266
                        8000
                    #else
                        16000
                    #endif
                    ;
                    
                if (ESP.getFreeHeap() < minHeap) {
                    adapter->decrementActiveRequests();
                    request->send(503, "text/plain", "Low memory - configuration temporarily unavailable");
                    return;
                }
            #endif
            
            // Extract domain from URL path
            String domainName = "";
            if (request->pathArg(0).length() > 0) {
                domainName = request->pathArg(0);
            }
            
            // Get the appropriate config provider
            iConfigProvider* domainProvider = getDomainProvider(domainName);
            if (!domainProvider) {
                adapter->decrementActiveRequests();
                String html = _rendererPtr->generateConfigErrorPage("Config domain not found: " + domainName);
                request->send(404, "text/html", html);
                return;
            }
            
            // Create renderer for this domain
            htmlRenderer* domainRenderer = createDomainRenderer(domainProvider);
            if (!domainRenderer) {
                adapter->decrementActiveRequests();
                request->send(500, "text/plain", "Failed to create renderer");
                return;
            }
            
            // Generate form page
            String html = domainRenderer->generateConfigFormPage(true);
            
            // Check for saved=1 query parameter and inject success message
            if (request->hasParam("saved")) {
                String successMsg = "<div style='background:#4CAF50;color:white;padding:10px;margin:10px 0;border-radius:5px;text-align:center;'>✓ Configuration saved successfully!</div>";
                // Inject after the form-box div opening
                html.replace("<div class='form-box'>", "<div class='form-box'>" + successMsg);
            }
            
            // Inject hidden domain field into form if domain is specified
            if (domainName.length() > 0) {
                html.replace("<form method='POST' action='/config/update'>", 
                            "<form method='POST' action='/config/update'>\n<input type='hidden' name='domain' value='" + domainName + "'>");
            }
            
            delete domainRenderer;  // Clean up temporary renderer
            
            request->send(200, "text/html", html);
            adapter->decrementActiveRequests();
        });
        
        // Route: /all (default domain) or /config/<domain>/all
        server.on("^/(?:config/([^/]+)/)?all$", HTTP_GET, [this, adapter, getDomainProvider, createDomainRenderer](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            if (!adapter->canAcceptRequest()) {
                adapter->decrementActiveRequests();
                request->send(503, "text/plain", "Service temporarily busy");
                return;
            }
            
            #if defined(ESP8266) || defined(ESP32)
                uint32_t minHeap = 
                    #ifdef ESP8266
                        6000
                    #else
                        12000
                    #endif
                    ;
                    
                if (ESP.getFreeHeap() < minHeap) {
                    adapter->decrementActiveRequests();
                    request->send(503, "text/plain", "Low memory - try again later");
                    return;
                }
            #endif
            
            // Extract domain from URL path
            String domainName = "";
            if (request->pathArg(0).length() > 0) {
                domainName = request->pathArg(0);
            }
            
            // Get the appropriate config provider
            iConfigProvider* domainProvider = getDomainProvider(domainName);
            if (!domainProvider) {
                adapter->decrementActiveRequests();
                String html = _rendererPtr->generateConfigErrorPage("Config domain not found: " + domainName);
                request->send(404, "text/html", html);
                return;
            }
            
            // Create renderer for this domain
            htmlRenderer* domainRenderer = createDomainRenderer(domainProvider);
            if (!domainRenderer) {
                adapter->decrementActiveRequests();
                request->send(500, "text/plain", "Failed to create renderer");
                return;
            }
            
            // Use streaming to avoid memory issues with large configs
            AsyncResponseStream* response = request->beginResponseStream("text/html");
            
            // Check for saved=1 query parameter and show success message
            bool showSaved = request->hasParam("saved");
            domainRenderer->streamAllSectionsPage(response, domainName, showSaved);
            delete domainRenderer;  // Clean up temporary renderer
            request->send(response);
            
            adapter->decrementActiveRequests();
        });
        
        server.on("/config/update", HTTP_POST, [this, adapter, getDomainProvider, createDomainRenderer](AsyncWebServerRequest* request) {
            adapter->incrementActiveRequests();
            
            // Ensure we always send a response, even on error
            bool responseSent = false;
            auto sendResponse = [&](int code, const String& content) {
                if (!responseSent) {
                    responseSent = true;
                    adapter->decrementActiveRequests();
                    request->send(code, "text/html", content);
                }
            };
            
            if (!adapter->canAcceptRequest()) {
                sendResponse(503, "Service busy - configuration update not available");
                return;
            }
            
            // Get domain from form parameter or use default
            String domainName = "";
            AsyncWebParameter* domainParam = request->getParam("domain", true);
            if (domainParam) {
                domainName = domainParam->value();
            }
            
            // Get the appropriate config provider for this domain
            iConfigProvider* domainProvider = getDomainProvider(domainName);
            if (!domainProvider) {
                sendResponse(404, _rendererPtr->generateConfigErrorPage("Config domain not found: " + domainName));
                return;
            }
            
            // Process configuration updates
            // Two form formats are supported:
            // 1. /config form: field names like "sectionName.fieldName"
            // 2. /all form: field names like "fieldName" with hidden "section" fields
            int updatedCount = 0;
            size_t paramCount = request->params();
            
            // For /all form: build a map of section->fields by processing all section params first
            // Then process fields, looking up their section from the map
            std::map<size_t, String> paramIndexToSection;  // Map parameter index to section name
            String lastSection = "";
            
            // First pass: identify which section each parameter belongs to
            for (size_t i = 0; i < paramCount; ++i) {
                const AsyncWebParameter* p = request->getParam(i);
                if (!p) {
                    continue;
                }
                
                String paramName = p->name();
                if (paramName == "section") {
                    lastSection = p->value();
                } else if (lastSection.length() > 0) {
                    // This field belongs to the last section we saw
                    paramIndexToSection[i] = lastSection;
                }
            }
            
            // Second pass: process all field parameters
            for (size_t i = 0; i < paramCount; ++i) {
                const AsyncWebParameter* p = request->getParam(i);
                if (!p) {
                    continue;  // Skip null parameters
                }
                
                // Get parameter name once and validate
                String paramName = p->name();
                if (paramName.length() == 0 || paramName == "section" || paramName == "domain") {
                    continue;  // Skip empty names, section and domain parameters
                }
                
                // Extract section name from parameter name (format: "sectionName.fieldName")
                String section;
                String fieldName;
                int dotIndex = paramName.indexOf('.');
                
                if (dotIndex > 0) {
                    // Parameter name has format "sectionName.fieldName" (from /config form)
                    // But be careful: field names can contain dots (e.g., "02__password.format")
                    // Only treat as section.field if the section part looks like a valid section name
                    String potentialSection = paramName.substring(0, dotIndex);
                    
                    #if CONFIG_PROTECT_SECTIONS
                    // Check if this looks like a format prefix (digits followed by underscores)
                    // If so, this is NOT a section.field format, skip it
                    // Define CONFIG_ALLOW_DYNAMIC_SECTIONS to bypass this check
                    bool isFormatPrefix = true;
                    for (size_t j = 0; j < potentialSection.length(); j++) {
                        char c = potentialSection[j];
                        if (!isdigit(c) && c != '_') {
                            isFormatPrefix = false;
                            break;
                        }
                    }
                    
                    if (isFormatPrefix) {
                        // This looks like "02__password.format" - not a section.field
                        // Skip this parameter
                        continue;
                    }
                    #endif
                    
                    section = potentialSection;
                    fieldName = paramName.substring(dotIndex + 1);
                } else if (paramIndexToSection.find(i) != paramIndexToSection.end()) {
                    // No dot in name, look up section from our map (from /all form)
                    section = paramIndexToSection[i];
                    fieldName = paramName;
                } else {
                    // Can't determine section - skip this parameter
                    continue;
                }
                
                if (section.length() == 0 || fieldName.length() == 0) {
                    continue;  // Invalid section or field name
                }
                
                #if CONFIG_PROTECT_SECTIONS
                // CRITICAL: Validate that the section exists in the config
                // This prevents creating spurious sections from malformed parameters
                // Define CONFIG_ALLOW_DYNAMIC_SECTIONS to bypass this check
                auto sectionNames = domainProvider->getSectionNames();
                bool sectionExists = false;
                for (const auto& existingSection : sectionNames) {
                    if (existingSection == section) {
                        sectionExists = true;
                        break;
                    }
                }
                if (!sectionExists) {
                    // Section doesn't exist - skip this parameter to avoid corrupting config
                    Serial.printf("[configWebModule] Warning: Skipping parameter for non-existent section '%s'\n", section.c_str());
                    continue;
                }
                
                // Skip format sections entirely - they should not be modified via form
                // Define CONFIG_ALLOW_DYNAMIC_SECTIONS to bypass this check
                if (section.endsWith(".format")) {
                    continue;
                }
                #endif
                
                // Get value - can be empty for unchecked checkboxes
                String paramValue = p->value();
                
                // For checkboxes: HTML forms send "1" when checked, nothing when unchecked
                // Check the config format to determine if this is a checkbox field
                // Field names in formats have prefixes like "02__broadcast", so we need to match the full name
                // Use the original fieldName (with prefix) for format lookup
                // Use domainProvider instead of _configProvider
                String fieldFormat = "";
                String formatUse = domainProvider->getValue(section, "format.use");
                if (formatUse.length() > 0 && formatUse != CONFIG_VALUE_NOT_FOUND) {
                    // Look up format using the format.use reference (e.g., "espnow.format")
                    // Use original fieldName with prefix for format lookup
                    fieldFormat = domainProvider->getValue(formatUse, fieldName);
                }
                
                // If still not found, try section.format.fieldName directly
                if (fieldFormat.length() == 0 || fieldFormat == CONFIG_VALUE_NOT_FOUND) {
                    String formatSection = section + ".format";
                    fieldFormat = domainProvider->getValue(formatSection, fieldName);
                }
                
                // Strip prefix from field name (e.g., "02__broadcast" -> "broadcast")
                // This matches how the form generation strips prefixes when reading values
                // The actual config stores fields without the prefix
                String cleanFieldName = fieldName;
                while (cleanFieldName.length() > 0 && (isdigit(cleanFieldName[0]) || cleanFieldName[0] == '_')) {
                    cleanFieldName = cleanFieldName.substring(1);
                }
                // Also strip any ".format" suffix if present
                int formatDot = cleanFieldName.indexOf('.');
                if (formatDot != -1) {
                    cleanFieldName = cleanFieldName.substring(0, formatDot);
                }
                
                // Use the cleaned field name for saving to config
                fieldName = cleanFieldName;
                
                // Handle checkbox values based on format type
                if (fieldFormat == "checkbox") {
                    if (paramValue.length() == 0 || paramValue == "0" || paramValue == "false") {
                        // Checkbox is unchecked - no value sent in form
                        paramValue = "false";
                    } else {
                        // Checkbox is checked (value is "1" from form)
                        paramValue = "true";
                    }
                } else if (paramValue.length() == 0) {
                    // For non-checkbox fields, empty value might be valid
                    // Keep it empty - don't set to "false"
                }
                
                // Set the value in config (use domainProvider, not _configProvider)
                domainProvider->setValue(section, fieldName, paramValue);
                updatedCount++;
            }
            
            if (updatedCount == 0) {
                String html = _rendererPtr->generateConfigErrorPage("No valid parameters found in form submission. Received " + String(paramCount) + " parameters.");
                sendResponse(400, html);
                return;
            }
            
            // Save the config to file after all updates
            // Use static_cast since we know configManager is the implementation (RTTI may be disabled)
            configManager* cfgMgr = static_cast<configManager*>(domainProvider);
            if (cfgMgr) {
                if (!cfgMgr->saveConfig()) {
                    String html = _rendererPtr->generateConfigErrorPage("Failed to save configuration to file");
                    sendResponse(500, html);
                    return;
                }
            } else {
                // Not a configManager - can't save, but still send success response
                String html = _rendererPtr->generateConfigErrorPage("Config updated in memory but cannot save to file (not a configManager instance)");
                sendResponse(200, html);
                return;
            }
            
            // Redirect back to the form with a success message
            // Determine which form to redirect to based on referer or domain
            String redirectUrl = "/config";
            if (domainName.length() > 0) {
                redirectUrl = "/config/" + domainName;
            }
            
            // Check if this was from the /all form (look for multiple sections in params)
            bool fromAllForm = false;
            std::set<String> seenSections;
            for (size_t i = 0; i < paramCount; ++i) {
                const AsyncWebParameter* p = request->getParam(i);
                if (p && p->name() == "section") {
                    String sec = p->value();
                    if (seenSections.find(sec) != seenSections.end() || seenSections.size() > 0) {
                        fromAllForm = true;
                        break;
                    }
                    seenSections.insert(sec);
                }
            }
            if (fromAllForm) {
                if (domainName.length() > 0) {
                    redirectUrl = "/config/" + domainName + "/all";
                } else {
                    redirectUrl = "/all";
                }
            }
            
            // Send redirect response with success message
            AsyncWebServerResponse* response = request->beginResponse(302);
            response->addHeader("Location", redirectUrl + "?saved=1");
            request->send(response);
            adapter->decrementActiveRequests();
        });
        
        if (verbose) {
            Serial.println("[ConfigWebModule] Registered endpoints: /config, /all, /config/update");
            Serial.println("[ConfigWebModule] Using original HTML renderer");
        }
    }
};
