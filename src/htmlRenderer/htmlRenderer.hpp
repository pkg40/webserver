/*
 ************************************************************************************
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
 ************************************************************************************
 * TODO: Add webbuttons to delete or add new sections and fields
 ************************************************************************************
 */

#pragma once
#include <Arduino.h>
#include <map>
#include <vector>
#include <interface/iConfigProvider.hpp>

// Platform-specific includes
#if defined(ESP32)
#    include <WiFi.h>
#    include <LittleFS.h>
#elif defined(ESP8266)
#    include <ESP8266WiFi.h>
#    include <LittleFS.h>
#endif

// Filesystem provider interface
#include <interface/iFileSystemProvider.hpp>

// ESPAsyncWebServer includes for streaming
#include <ESPAsyncWebServer.h>

/**
 * @brief Cross-platform HTML renderer with ESP8266 memory optimizations
 * 
 * Provides both traditional String-based methods and streaming methods
 * for memory-efficient HTML generation on resource-constrained devices.
 */
class htmlRenderer {
  private:
    const iConfigProvider* config;
    
    // Memory optimization: Use smaller buffers for ESP8266
    #ifdef ESP8266
        static constexpr size_t HTML_BUFFER_SIZE = 1024;    // 1KB chunks
        static constexpr size_t MAX_CONTENT_SIZE = 4096;    // 4KB max content
    #else
        static constexpr size_t HTML_BUFFER_SIZE = 2048;    // 2KB chunks  
        static constexpr size_t MAX_CONTENT_SIZE = 16384;   // 16KB max content
    #endif
    
    // Helper: Get ordered format definitions
    std::vector<std::pair<String, std::vector<std::pair<String, String>>>>
    getOrderedFormats(const iConfigProvider& config) const;

    // Helper: Group formats with identical field lists (ignoring postfixes)
    std::vector<std::vector<String>> groupFormats(
        const std::vector<std::pair<String, std::vector<std::pair<String, String>>>>&
            orderedFormats) const;

    // Helper: Get max leading checkboxes for a group
    int getMaxLeadingCheckboxes(const iConfigProvider& config,
                            const std::vector<String>& group,
                            const std::vector<std::pair<String, String>>& fields) const;

    // Memory-efficient streaming helpers
    void streamCommonCSS(AsyncResponseStream* response) const;
    void streamPageHeader(AsyncResponseStream* response, const char* title, bool includeCSS = true) const;
    void streamPageFooter(AsyncResponseStream* response) const;
    void streamNavigationMenu(AsyncResponseStream* response) const;
    
    // Traditional string-based helpers (for backward compatibility)
    String renderConfigTable(const std::vector<String>& group,
                             const iConfigProvider& config,
                             const std::vector<std::pair<String, String>>& fields,
                             int maxCheckboxes, bool editable) const;

    String renderConfigTableRow(const String& sectionName,
                                const std::map<String, String>& sectionData,
                                const std::vector<std::pair<String, String>>& fields,
                                int maxCheckboxes, bool editable) const;

    // Helper: Get fields from a format section
    static std::vector<std::pair<String, String>>
    getFormatFields(const std::map<String, String>& formatSection);

    // Helper: Compare field lists for grouping
    static bool fieldsMatch(const std::vector<std::pair<String, String>>& a,
                            const std::vector<std::pair<String, String>>& b);

    // Platform-specific memory checking
    bool canAllocateMemory(size_t size) const {
        #if defined(ESP8266) || defined(ESP32)
            return ESP.getFreeHeap() > (size * 2 + 8000);  // 2x size + 8KB safety margin
        #else
            return true;  // Assume sufficient memory on other platforms
        #endif
    }

#include "style.h"

  public:
    htmlRenderer(const iConfigProvider* cfg);

    ~htmlRenderer();

    String generateConfigFormPage( bool editable = false) const;

    const char* getStyle() const { return embeddedStyle; }
    String generateHomePage() const;
    String generateEspNowQrPage(const String& mac, const String& lmkHex) const;
    String generateSPIFFSFileListPage(iFileSystemProvider* fsProvider = nullptr) const;
    String generateFileContentPage(const String& filename, const String& content,
                                   bool fileFound) const;
    String generateInfoPage() const;
    String generateAllSectionsPage() const;
    String renderInputField(const String& fullKey, const String& value,
                            const String& type,
                            const std::map<String, String>& formatMap) const;
    String renderConfigSubmitSummaryPage(const std::map<String, String>& updatedFields,
                                         bool = true) const;
    String generateUploadPage() const;
    String generateFirmwareUpdatePage() const;
    String generateDownloadPage() const;
    String generateRestartPage() const;
    String getFaviconLink() const;  // Helper method for favicon
    String formatPageTitle(const String& pageTitle) const;  // Helper method for titles with app name/version
    String generateSectionEditForm(
        const String& sectionName, const std::map<String, String>& sectionData,
        const std::map<String, std::map<String, String>>& allConfig) const;
    String generateConfigErrorPage(const String& errorMessage) const;
    String
    generateConfigSubmitSummaryPage(const std::map<String, String>& updatedFields) const;
    String renderConfigSection(const String& sectionName,
                               const std::map<String, String>& fields,
                               const std::map<String, String>& formatMap,
                               bool rowFormat = true, bool verbose = false) const;
    void printSectionData(const String& sectionName,
                          const std::map<String, String>& sectionData) const;
    String getInputTypeForField(const String& key,
                                const std::map<String, String>& formatMap) const;

    // Memory-efficient streaming methods (ESP8266 optimized)
    void streamHomePage(AsyncResponseStream* response) const;
    void streamConfigFormPage(AsyncResponseStream* response, bool editable = true) const;
    void streamAllSectionsPage(AsyncResponseStream* response, const String& domainName = "", bool showSavedMessage = false) const;
    void streamSectionPage(AsyncResponseStream* response, const String& section) const;

    //    static const String embeddedStyle;
};