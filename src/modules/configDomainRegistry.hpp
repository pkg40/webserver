#pragma once
#include <configManager.hpp>
#include <map>
#include <String.h>

/**
 * @brief Registry for managing multiple configManager instances
 * 
 * Allows registering multiple config domains (e.g., "wifi", "stateMachine", "savedState")
 * and accessing them via web routes like /config/<domain> and /config/<domain>/all
 */
class configDomainRegistry {
private:
    std::map<String, iConfigProvider*> _domains;
    iConfigProvider* _defaultDomain;
    String _defaultDomainName;
    
public:
    configDomainRegistry() : _defaultDomain(nullptr), _defaultDomainName("") {}
    
    /**
     * @brief Register a config domain
     * @param domainName Name of the domain (e.g., "wifi", "stateMachine")
     * @param configProvider Pointer to the configManager instance
     * @param isDefault If true, this becomes the default domain for /config route
     */
    void registerDomain(const String& domainName, iConfigProvider* configProvider, bool isDefault = false) {
        _domains[domainName] = configProvider;
        if (isDefault || _defaultDomain == nullptr) {
            _defaultDomain = configProvider;
            _defaultDomainName = domainName;
        }
    }
    
    /**
     * @brief Get a config provider by domain name
     * @param domainName Name of the domain (empty string returns default)
     * @return Pointer to config provider, or nullptr if not found
     */
    iConfigProvider* getDomain(const String& domainName) const {
        if (domainName.length() == 0) {
            return _defaultDomain;
        }
        auto it = _domains.find(domainName);
        return (it != _domains.end()) ? it->second : nullptr;
    }
    
    /**
     * @brief Get the default domain name
     */
    String getDefaultDomainName() const {
        return _defaultDomainName;
    }
    
    /**
     * @brief Get all registered domain names
     */
    std::vector<String> getDomainNames() const {
        std::vector<String> names;
        names.reserve(_domains.size());
        for (const auto& pair : _domains) {
            names.push_back(pair.first);
        }
        return names;
    }
    
    /**
     * @brief Check if a domain exists
     */
    bool hasDomain(const String& domainName) const {
        if (domainName.length() == 0) {
            return _defaultDomain != nullptr;
        }
        return _domains.find(domainName) != _domains.end();
    }
};

