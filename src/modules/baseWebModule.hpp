/*
 * MIT License
 *
 * Copyright (c) 2025 Peter K Green (pkg40)
 * Email: pkg40@yahoo.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#pragma once
#include "interface/iWebServer.hpp"

/**
 * @brief Abstract base class for web modules
 * 
 * Provides common functionality for web modules while allowing
 * specific implementations to focus on their core logic.
 */
class baseWebModule : public iWebModule {
protected:
    String _name;
    String _version;
    String _description;
    bool _enabled;
    
public:
    baseWebModule(const String& name, const String& version = "1.0.0", const String& description = "")
        : _name(name), _version(version), _description(description), _enabled(true) {}
    
    virtual ~baseWebModule() = default;
    
    // iWebModule implementation
    String getName() const override { return _name; }
    String getVersion() const override { return _version; }
    String getDescription() const override { return _description; }
    
    bool isEnabled() const override { return _enabled; }
    void setEnabled(bool enabled) override { _enabled = enabled; }
    
    // Default implementations - can be overridden
    bool initialize() override { return true; }
    void cleanup() override { }
    
    // Pure virtual - must be implemented by derived classes
    void registerEndpoints(iWebServer* server) override = 0;
    
protected:
    // Helper methods for derived classes
    void logInfo(const String& message) const {
        Serial.printf("[%s] %s\n", _name.c_str(), message.c_str());
    }
    
    void logError(const String& message) const {
        Serial.printf("[%s] ERROR: %s\n", _name.c_str(), message.c_str());
    }
    
    void logDebug(const String& message) const {
        Serial.printf("[%s] DEBUG: %s\n", _name.c_str(), message.c_str());
    }
};
