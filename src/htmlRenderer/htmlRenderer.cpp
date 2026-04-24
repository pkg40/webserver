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

#include "style.h"
#include <LittleFS.h>
#include <htmlRenderer/htmlRenderer.hpp>
#include <interface/iConfigProvider.hpp>
#include <configManager.hpp>  // For static domain methods

#if defined(ESP32)
#    include <WiFi.h>
#elif defined(ESP8266)
#    include <ESP8266WiFi.h>
#endif
#include <algorithm>
#include <map>
#include <set>
#include <vector>

// Helper: get ordered fields from a format section
std::vector<std::pair<String, String>>
getFormatFields(const std::map<String, String>& formatSection) {
    std::vector<std::pair<String, String>> fields;
    for (const auto& kv : formatSection)
        fields.push_back(kv);
    return fields;
}

// Helper: compare field lists for grouping
bool fieldsMatch(const std::vector<std::pair<String, String>>& a,
                 const std::vector<std::pair<String, String>>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        String aBase = a[i].first;
        String bBase = b[i].first;
        int adot = aBase.indexOf('.');
        if (adot != -1) aBase = aBase.substring(0, adot);
        int bdot = bBase.indexOf('.');
        if (bdot != -1) bBase = bBase.substring(0, bdot);
        if (aBase != bBase) return false;
    }
    return true;
}

htmlRenderer::htmlRenderer(const iConfigProvider* cfg) : config(cfg) {}

htmlRenderer::~htmlRenderer() {}

// Memory-efficient streaming helpers
void htmlRenderer::streamCommonCSS(AsyncResponseStream* response) const {
    response->print("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>");
}

void htmlRenderer::streamPageHeader(AsyncResponseStream* response, const char* title,
                                    bool includeCSS) const {
    response->print("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>");
    response->print(title);
    response->print("</title>");

    if (includeCSS) {
        response->print(embeddedStyle);
    }

    // Add favicon
    response->print(getFaviconLink());

    response->print("</head><body>");
}

void htmlRenderer::streamPageFooter(AsyncResponseStream* response) const {
    response->print("</body></html>");
}

void htmlRenderer::streamNavigationMenu(AsyncResponseStream* response) const {
    response->print("<ul>");
    response->print("<h2>\t\tℹ️\t\t<a href='/info'>Device Info</a></h2>");
    response->print("<hr>");
    response->print("<h2>\t\t🛠\t\t<a href='/config'>Configuration Form</a></h2>");
    response->print("<h2>\t\t📃\t\t<a href='/all'>All Sections</a></h2>");
    response->print("<hr>");
    response->print("<h2>\t\t🗂\t\t<a href='/files'>View LittleFS</a></h2>");
    response->print(
        "<h2>\t\t📥\t\t<a href='/downloadPage'>Download from LittleFS</a></h2>");
    response->print("<h2>\t\t📤\t\t<a href='/upload'>Upload to LittleFS</a></h2>");
    response->print("<hr>");
    response->print("<h2>\t\t📤\t\t<a href='/firmware'>Update Firmware</a></h2>");
    response->print("<hr>");
    response->print("<h2>\t\t🔄\t\t<a href='/restart'>Restart Device</a></h2>");
    response->print("</ul>");
}

// Memory-efficient streaming versions of main methods
void htmlRenderer::streamHomePage(AsyncResponseStream* response) const {
    if (!canAllocateMemory(HTML_BUFFER_SIZE)) {
        response->print("Error: Insufficient memory");
        return;
    }

    streamPageHeader(response, "Home");
    response->print("<h1>Main Dashboard</h1>");
    streamNavigationMenu(response);
    streamPageFooter(response);
}

void htmlRenderer::streamConfigFormPage(AsyncResponseStream* response,
                                        bool editable) const {
    if (!config) {
        response->print("<html><body><h1>No Config Loaded</h1></body></html>");
        return;
    }

    if (!canAllocateMemory(HTML_BUFFER_SIZE * 2)) { // Need more memory for config forms
        response->print("Error: Insufficient memory for config form");
        return;
    }

    streamPageHeader(response, "Edit Config");
    response->print("<h1>🛠 Edit Configuration</h1>");
    response->print("<form method='POST' action='/submit-section'>");

    auto orderedFormats = getOrderedFormats(*config);
    auto formatGroups = groupFormats(orderedFormats);

    int maxCheckboxes = 0;
    // Determine max leading checkboxes across all groups
    for (const auto& group : formatGroups) {
        auto fmtIt = std::find_if(
            orderedFormats.begin(), orderedFormats.end(),
            [&](const std::pair<String, std::vector<std::pair<String, String>>>& p) {
                return p.first == group[0];
            });
        if (fmtIt == orderedFormats.end()) {
            continue;
        }
        const auto& fields = fmtIt->second;
        maxCheckboxes =
            max(getMaxLeadingCheckboxes(*config, group, fields), maxCheckboxes);

        // Stream the config table instead of building large strings
        String tableHtml = renderConfigTable(group, *config, fields, 2, editable);
        response->print(tableHtml);
    }

    response->print("<div class='form-actions-row'>");
    response->print(
        "<input class='submit-button' type='submit' value='Save Configuration'>");
    response->print(
        "<a href=\"/schema_manual\" target=\"_blank\" class='schema-manual-link'>");
    response->print("📘 Open Config Schema Manual</a>");
    response->print("</div></form>");
    streamPageFooter(response);
}

void htmlRenderer::streamAllSectionsPage(AsyncResponseStream* response, const String& domainName, bool showSavedMessage) const {
    if (!config) {
        response->print("<html><body><h1>No Config Loaded</h1></body></html>");
        return;
    }

    if (!canAllocateMemory(HTML_BUFFER_SIZE * 2)) {
        response->print("Error: Insufficient memory for all sections page");
        return;
    }

    streamPageHeader(response, "Edit All");
    response->print("<div class='form-box'>");
    
    // Show success message if save was successful
    if (showSavedMessage) {
        response->print("<div style='background:#4CAF50;color:white;padding:10px;margin:10px 0;border-radius:5px;text-align:center;'>✓ Configuration saved successfully!</div>");
    }
    
    response->print("<h1>Edit All Configuration</h1>");
    response->print("<form method='POST' action='/config/update'>");
    
    // Add hidden domain field if domain is specified
    if (domainName.length() > 0) {
        response->print("<input type='hidden' name='domain' value='");
        response->print(domainName.c_str());
        response->print("'>");
    }

    auto sectionNames = config->getSectionNames();
    for (const auto& sectionName : sectionNames) {
        // Skip format sections in the all page
        if (sectionName.endsWith(".format")) {
            continue;
        }
        
        response->print("<h2>[");
        response->print(sectionName.c_str());
        response->print("]</h2>");
        response->print("<input type='hidden' name='section' value='");
        response->print(sectionName.c_str());
        response->print("'>");
        response->print("<table class='config-table'><tr><th>Key</th><th>Value</th></tr>");
        
        const auto& section = config->getSection(sectionName);
        for (const auto& kv : section) {
            // Skip format fields
            if (kv.first.startsWith("format.")) {
                continue;
            }
            
            response->print("<tr><td>");
            response->print(kv.first.c_str());
            response->print("</td><td>");
            response->print("<input type='text' name='");
            response->print(kv.first.c_str());
            response->print("' value='");
            // Escape HTML special characters in value
            String escapedValue = kv.second;
            escapedValue.replace("&", "&amp;");
            escapedValue.replace("<", "&lt;");
            escapedValue.replace(">", "&gt;");
            escapedValue.replace("'", "&#39;");
            escapedValue.replace("\"", "&quot;");
            response->print(escapedValue.c_str());
            response->print("'></td></tr>");
        }
        response->print("</table><br>");
    }

    response->print("<input type='submit' value='Save All Changes'>");
    response->print("</form><br><a href='/home'>Back to Home</a>");
    response->print("</div>");
    streamPageFooter(response);
}

void htmlRenderer::streamSectionPage(AsyncResponseStream* response,
                                     const String& section) const {
    if (!config) {
        response->print("<html><body><h1>No Config Loaded</h1></body></html>");
        return;
    }

    if (!canAllocateMemory(HTML_BUFFER_SIZE)) {
        response->print("Error: Insufficient memory");
        return;
    }

    streamPageHeader(response, ("Section: " + section).c_str());
    response->print("<h1>Section: ");
    response->print(section);
    response->print("</h1>");

    // Stream section content (simplified for memory efficiency)
    const auto& sectionData = config->getSection(section);
    if (sectionData.empty()) {
        response->print("<p>Section not found or empty</p>");
    } else {
        response->print("<table class='config-table'>");
        for (const auto& kv : sectionData) {
            response->print("<tr><td>");
            response->print(kv.first);
            response->print("</td><td>");
            response->print(kv.second);
            response->print("</td></tr>");
        }
        response->print("</table>");
    }

    response->print("<p><a href='/config'>← Back to Configuration</a></p>");
    streamPageFooter(response);
}

String htmlRenderer::generateHomePage() const {
    String html =
        String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>") + 
        formatPageTitle("Home") + "</title>" +
        embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div class=standard-box> ";
    html += "<h1 style='text-align: center;'>Main Dashboard</h1><hr>";
    html += "<ul>";
    html += "<h2>\t\tℹ️\t\t<a href='/info'>Device Info</a></h2>";
    html += "<hr>";
    
    // Show config domains with links to formatted form and all form
    auto domainNames = configManager::getDomainNames();
    if (domainNames.size() > 0) {
        html += "<h2>\t\t🛠\t\tConfiguration:</h2>";
        for (const auto& domainName : domainNames) {
            configManager* domainConfig = configManager::getDomain(domainName);
            if (domainConfig) {
                html += "<h2>\t\t";
                html += domainName;
                if (domainConfig->isDefaultDomain()) {
                    html += " <small>(default)</small>";
                }
                html += "\t\t";
                html += "<a href='/config/" + domainName + "'>Form</a> | ";
                html += "<a href='/config/" + domainName + "/all'>All</a>";
                html += "</h2>";
            }
        }
    } else {
        // Fallback to old links if no domains registered
        html += "<h2>\t\t🛠\t\t<a href='/config'>Configuration Form</a></h2>";
        html += "<h2>\t\t📃\t\t<a href='/all'>All Sections</a></h2>";
    }
    
    html += "<hr>";
    html += "<h2>\t\t🗂\t\t<a href='/files'>View LittleFS</a></h2>";
    html += "<h2>\t\t📥\t\t<a href='/downloadPage'>Download from LittleFS</a></h2>";
    html += "<h2>\t\t📤\t\t<a href='/upload'>Upload to LittleFS</a></h2>";
    html += "<hr>";
    html += "<h2>\t\t📤\t\t<a href='/firmware'>Update Firmware</a></h2>";
    html += "<hr>";
    html += "<h2>\t\t🔄\t\t<a href='/restart'>Restart Device</a></h2>";
    html += "</ul>";
    html += "</div>";
    html += "</body>";
    html += "</html>";
    return html;
}

String htmlRenderer::generateEspNowQrPage(const String& mac, const String& lmkHex) const {
    String payload = "MAC=" + mac + ";LMK=" + lmkHex;

    String html = String("<!DOCTYPE html><html><head><meta "
                         "charset='UTF-8'><title>") + 
                  formatPageTitle("ESP-NOW QR Code") + "</title>" +
                  embeddedStyle + getFaviconLink() + "</head><body>";

    html += "<div class='info-box' style='max-width:600px;margin:0 auto;'>";
    html += "<h1>📱 ESP-NOW Pairing Information</h1>";
    html +=
        "<div style='background:#f8f9fa;padding:20px;border-radius:8px;margin:20px 0;'>";
    html += "<h3>Device MAC Address:</h3>";
    html +=
        "<p style='font-family:monospace;font-size:1.2em;font-weight:bold;color:#333;'>" +
        mac + "</p>";
    html += "<h3>Local Master Key (LMK):</h3>";
    html += "<p "
            "style='font-family:monospace;font-size:1.1em;color:#666;word-break:break-"
            "all;'>" +
            lmkHex + "</p>";
    html += "</div>";

    html += "<div class='standard-box'>";
    html += "<h3>📋 Pairing Payload:</h3>";
    html += "<textarea readonly "
            "style='width:100%;height:60px;font-family:monospace;font-size:0.9em;resize:"
            "none;'>" +
            payload + "</textarea>";
    html += "<p style='font-size:0.9em;color:#666;margin-top:10px;'>Copy this payload to "
            "pair with another ESP-NOW device</p>";
    html += "</div>";

    html += "<p style='margin-top:2em;'><a href='/home'>← Back to Home</a></p>";
    html += "</div>";
    html += "</body></html>";

    return html;
}

void htmlRenderer::printSectionData(const String& sectionName,
                                    const std::map<String, String>& sectionData) const {
    Serial.println("🔍 Dumping config for section: " + sectionName);

    if (sectionData.empty()) {
        Serial.println("  (empty)");
        return;
    }

    for (const auto& kv : sectionData) {
        Serial.printf("  • %s = %s\n", kv.first.c_str(), kv.second.c_str());
    }
}

/*!SECTION

String htmlRenderer::generateConfigFormPage(const std::map<String, std::map<String,
String>>& config, bool editable) const { String html = String("<!DOCTYPE
html><html><head><meta charset='UTF-8'><title>" + formatPageTitle("Edit Config") + "</title>") + embeddedStyle +
"</head><body>"; html += "<h1>🛠 Edit Configuration</h1><form method='POST'
action='/submit-section'>";

    // 1. Collect formats in order
    std::vector<std::pair<String, std::vector<std::pair<String, String>>>> orderedFormats;
    for (const auto& section : config) {
        if (section.first.endsWith(".format")) {
            orderedFormats.emplace_back(section.first, getFormatFields(section.second));
        }
    }

    // 2. Group formats with identical field lists (ignoring postfixes)
    std::vector<std::vector<String>> formatGroups;
    std::vector<bool> grouped(orderedFormats.size(), false);
    for (size_t i = 0; i < orderedFormats.size(); ++i) {
        if (grouped[i]) continue;
        std::vector<String> group = {orderedFormats[i].first};
        grouped[i] = true;
        for (size_t j = i + 1; j < orderedFormats.size(); ++j) {
            if (!grouped[j] && fieldsMatch(orderedFormats[i].second,
orderedFormats[j].second)) { group.push_back(orderedFormats[j].first); grouped[j] = true;
            }
        }
        formatGroups.push_back(group);
    }

    // 3. For each group, print a table
    for (const auto& group : formatGroups) {
        auto fmtIt = std::find_if(orderedFormats.begin(), orderedFormats.end(),
            [&](const std::pair<String, std::vector<std::pair<String, String>>>& p){
return p.first == group[0]; });
        // Pointer guard for fmtIt
        if (fmtIt == orderedFormats.end()) {
            continue;
        }
        const auto& fields = fmtIt->second;

        // Determine max number of leading checkboxes for this group
        int maxCheckboxes = 0;
        for (const auto& section : config) {
            if (section.first.endsWith(".format")) continue;
            if (!section.second.count("format.use")) continue;
            String formatRef = section.second.at("format.use");
            // Guard: Check if format reference exists in group
            if (std::find(group.begin(), group.end(), formatRef) == group.end()) {
                // Format reference not in current group - skip this section
                continue;
            }

            int count = 0;
            for (const auto& f : fields) {
                if (f.second == "checkbox") count++;
                else break;
            }
            if (count > maxCheckboxes) maxCheckboxes = count;
        }

        // Table header: section name + field headers (optional, can be removed)
        html += "<table class='config-table'><tr>";
        html += "<th style='text-align:center; background:#dff0d8;'></th>"; // blank
top-left header for (const auto& f : fields) { String headerLabel = f.first; int uscore =
headerLabel.indexOf('_'); if (uscore != -1 && uscore < 3) headerLabel =
headerLabel.substring(uscore + 1); int dot = headerLabel.indexOf('.'); if (dot != -1)
headerLabel = headerLabel.substring(0, dot);
            // Uncomment if you want column headers:
            // html += "<th style='text-align:center;'>" + headerLabel + "</th>";
        }
        html += "</tr>";

        // Table rows: section name, then field values in format order
        for (const auto& section : config) {
            if (section.first.endsWith(".format")) continue;
            if (!section.second.count("format.use")) continue;
            if (std::find(group.begin(), group.end(), section.second.at("format.use")) ==
group.end()) continue;

            html += "<tr>";
            html += "<td style='font-size:1.2em; font-weight:bold; text-align:center;'>" +
section.first + "</td>";

            // Count actual leading checkboxes in this row
            int actualCheckboxes = 0;
            for (const auto& f : fields) {
                if (f.second == "checkbox") actualCheckboxes++;
                else break;
            }

            // Insert dummy cells before the first non-checkbox field
            for (int i = 0; i < maxCheckboxes - actualCheckboxes; ++i) {
                html += "<td class='dummy-checkbox-cell'>&nbsp;</td>";
            }

            // Render fields
            bool pastCheckboxes = false;
            for (size_t i = 0; i < fields.size(); ++i) {
                const auto& f = fields[i];
                String inputType = "text";
                String readonly = "";
                if (f.first.endsWith(".format") && f.second == "password") inputType =
"password"; else if (f.second == "checkbox") inputType = "checkbox"; else if (f.second ==
"password") inputType = "password"; else if (f.second == "integer") inputType = "number";
                else if (f.second == "integer.readonly") { inputType = "number"; readonly
= " readonly"; } else if (f.second == "string" || f.second == "ipaddress" || f.second ==
"macaddress" || f.second == "String") inputType = "text";

                // Clean label for display and for data lookup
                String label = f.first;
                while (label.length() > 0 && (isdigit(label[0]) || label[0] == '_')) label
= label.substring(1); int dot = label.indexOf('.'); if (dot != -1) label =
label.substring(0, dot); String value = section.second.count(label) ?
section.second.at(label) : "";

                html += "<td style='vertical-align:top;'>";
                html += "<span class='field-label'>" + label + "</span>";
                if (editable) {
                    if (inputType == "checkbox") {
                        bool checked = (value == "true" || value == "1");
                        html += "<input type='checkbox' name='" + section.first + "." +
f.first + "' value='1'" + (checked ? " checked" : "") + ">"; } else { html += "<input
type='" + inputType + "' name='" + section.first + "." + f.first + "' value='" + value +
"'" + readonly + ">";
                    }
                } else {
                    html += value;
                }
                html += "</td>";
            }
            html += "</tr>";
        }
        html += "</table>";
    }

    html += "<div class='form-actions-row'>";
    html += "<input type='submit' value='Save Configuration'>";
    html += "<a href=\"/schema_manual\" target=\"_blank\" class='schema-manual-link'>"
            "📘 Open Config Schema Manual</a>";
    html += "</div></form>";
    html += "</body></html>";
    return html;
}

*/

// Helper: Get ordered format definitions using iConfigProvider
std::vector<std::pair<String, std::vector<std::pair<String, String>>>>
htmlRenderer::getOrderedFormats(const iConfigProvider& cfg) const {
    std::vector<std::pair<String, std::vector<std::pair<String, String>>>> orderedFormats;
    auto sectionNames = cfg.getSectionNames();
    
    // Format sections are identified by ending with ".format"
    // Note: getFormatSections() returns all sections, not just format sections, so we ignore it
    for (const auto& sectionName : sectionNames) {
        if (sectionName.endsWith(".format")) {
            const auto& formatSection = cfg.getSection(sectionName);
            orderedFormats.emplace_back(sectionName, getFormatFields(formatSection));
        }
    }
    return orderedFormats;
}

// Helper: Group formats with identical field lists (ignoring postfixes)
std::vector<std::vector<String>> htmlRenderer::groupFormats(
    const std::vector<std::pair<String, std::vector<std::pair<String, String>>>>&
        orderedFormats) const {
    std::vector<std::vector<String>> formatGroups;
    std::vector<bool> grouped(orderedFormats.size(), false);
    for (size_t i = 0; i < orderedFormats.size(); ++i) {
        if (grouped[i]) continue;
        std::vector<String> group = {orderedFormats[i].first};
        grouped[i] = true;
        for (size_t j = i + 1; j < orderedFormats.size(); ++j) {
            if (!grouped[j] &&
                fieldsMatch(orderedFormats[i].second, orderedFormats[j].second)) {
                group.push_back(orderedFormats[j].first);
                grouped[j] = true;
            }
        }
        formatGroups.push_back(group);
    }
    return formatGroups;
}

// Helper: Get max leading checkboxes for a group
int htmlRenderer::getMaxLeadingCheckboxes(
    const iConfigProvider& config, const std::vector<String>& group,
    const std::vector<std::pair<String, String>>& fields) const {
    int maxCheckboxes = 0;
    auto sectionNames = config.getSectionNames();
    for (const auto& sectionName : sectionNames) {
        if (sectionName.endsWith(".format")) continue;
        auto section = config.getSection(sectionName);
        if (!section.count("format.use")) continue;
        String formatRef = section.at("format.use");
        // Guard: Check if format reference exists
        if (std::find(group.begin(), group.end(), formatRef) == group.end()) {
            // Format reference not in current group - skip this section
            continue;
        }
        int count = 0;
        for (const auto& f : fields) {
            if (f.second == "checkbox")
                count++;
            else
                break;
        }
        if (count > maxCheckboxes) maxCheckboxes = count;
        Serial.printf("macCheckboxes = %d, section = %s\n", maxCheckboxes,
                      sectionName.c_str());
    }
    return maxCheckboxes;
}

// Helper: Render a config table for a section
String
htmlRenderer::renderConfigTable(const std::vector<String>& group,
                                const iConfigProvider& config,
                                const std::vector<std::pair<String, String>>& fields,
                                int maxCheckboxes, bool editable) const {
    String html;
    html += "<table class='config-table'><tr>";
    html += "<th style='text-align:center; background:#dff0d8;'></th>";
    for (const auto& f : fields) {
        String headerLabel = f.first;
        int uscore = headerLabel.indexOf('_');
        if (uscore != -1 && uscore < 3) headerLabel = headerLabel.substring(uscore + 1);
        int dot = headerLabel.indexOf('.');
        if (dot != -1) headerLabel = headerLabel.substring(0, dot);
        // Uncomment if you want column headers:
        // html += "<th style='text-align:center;'>" + headerLabel + "</th>";
    }
    html += "</tr>";

    auto sectionNames = config.getSectionNames();
    for (const auto& sectionName : sectionNames) {
        if (sectionName.endsWith(".format")) continue;
        const auto& section = config.getSection(sectionName);
        if (!section.count("format.use")) continue;
        String formatRef = section.at("format.use");
        // Guard: Check if format reference exists
        if (std::find(group.begin(), group.end(), formatRef) == group.end()) {
            // Format reference not in current group - skip this section
            continue;
        }
        html +=
            renderConfigTableRow(sectionName, section, fields, maxCheckboxes, editable);
    }
    html += "</table>";
    return html;
}

// Helper: Render a single table row
String
htmlRenderer::renderConfigTableRow(const String& sectionName,
                                   const std::map<String, String>& sectionData,
                                   const std::vector<std::pair<String, String>>& fields,
                                   int maxCheckboxes, bool editable) const {
    String html;
    html += "<tr>";
    html += "<td style='font-size:1.2em; font-weight:bold; text-align:center;'>" +
            sectionName + "</td>";

    // Count actual leading checkboxes in this row
    int actualCheckboxes = 0;
    for (const auto& f : fields) {
        if (f.second == "checkbox")
            actualCheckboxes++;
        else
            break;
    }
    // Insert dummy cells before the first non-checkbox field
    for (int i = 0; i < maxCheckboxes - actualCheckboxes; ++i) {
        Serial.printf("Adding dummy cell for leading checkbox %d\n", i);
        // This is a dummy cell, it can be empty or contain a placeholder
        html += "<td class='dummy-checkbox-cell'>&nbsp;</td>";
    }

    // Render fields
    for (const auto& f : fields) {
        String inputType = "text";
        bool isReadonly = false;
        
        // Parse format type - check for .readonly suffix
        String formatType = f.second;
        if (formatType.endsWith(".readonly")) {
            isReadonly = true;
            formatType = formatType.substring(0, formatType.length() - 9); // Remove ".readonly"
        }
        
        // Determine input type based on base format
        if (f.first.endsWith(".format") && formatType == "password")
            inputType = "password";
        else if (formatType == "checkbox")
            inputType = "checkbox";
        else if (formatType == "password")
            inputType = "password";
        else if (formatType == "integer")
            inputType = "number";
        else if (formatType == "string" || formatType == "ipaddress" ||
                   formatType == "macaddress" || formatType == "String")
            inputType = "text";

        // Clean label for display and for data lookup
        String label = f.first;
        while (label.length() > 0 && (isdigit(label[0]) || label[0] == '_'))
            label = label.substring(1);
        int dot = label.indexOf('.');
        if (dot != -1) label = label.substring(0, dot);
        // Guard: Check if field exists in section data, use empty string if missing
        String value = "";
        if (sectionData.count(label)) {
            value = sectionData.at(label);
        } else {
            // Field missing from section - log warning but continue
            Serial.printf("[htmlRenderer] Warning: Section '%s' missing field '%s' (expected from format)\n", 
                          sectionName.c_str(), label.c_str());
        }

        html += "<td style='vertical-align:top;'>";
        html += "<span class='field-label'>" + label + "</span>";
        if (editable) {
            if (inputType == "checkbox") {
                bool checked = (value == "true" || value == "1");
                if (isReadonly) {
                    // Readonly checkbox: show disabled checkbox + hidden field to preserve value
                    html += "<input type='checkbox' name='" + sectionName + "." + f.first +
                            "' value='1'" + (checked ? " checked" : "") + " disabled style='opacity:0.6;'>";
                    html += "<input type='hidden' name='" + sectionName + "." + f.first +
                            "' value='" + (checked ? "1" : "0") + "'>";
                } else {
                    html += "<input type='checkbox' name='" + sectionName + "." + f.first +
                            "' value='1'" + (checked ? " checked" : "") + ">";
                }
            } else {
                // Build readonly attributes if needed
                String readonlyAttr = isReadonly ? " readonly style='background:#e9e9e9; color:#666;'" : "";
                
                if (label == "channel" && !isReadonly) {
                    html += "<input type='number' name='" + sectionName + "." + f.first +
                            "' value='" + value +
                            "' min='1' max='13' class='channel-input'>";
                } else if ((label == "lmk" || label == "secret") && !isReadonly) {
                    html += "<input type='" + inputType + "' name='" + sectionName + "." +
                            f.first + "' value='" + value + "' class='encrypt-input'>";
                } else {
                    html += "<input type='" + inputType + "' name='" + sectionName + "." +
                            f.first + "' value='" + value + "'" + readonlyAttr + ">";
                }
            }
        } else {
            html += value;
        }
        html += "</td>";
    }
    html += "</tr>";
    return html;
}

// Helper: Get fields from a format section
std::vector<std::pair<String, String>>
htmlRenderer::getFormatFields(const std::map<String, String>& formatSection) {
    std::vector<std::pair<String, String>> fields;
    for (const auto& kv : formatSection)
        fields.push_back(kv);
    return fields;
}

// Helper: Compare field lists for grouping
bool htmlRenderer::fieldsMatch(const std::vector<std::pair<String, String>>& a,
                               const std::vector<std::pair<String, String>>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        String aBase = a[i].first;
        String bBase = b[i].first;
        int adot = aBase.indexOf('.');
        if (adot != -1) aBase = aBase.substring(0, adot);
        int bdot = bBase.indexOf('.');
        if (bdot != -1) bBase = bBase.substring(0, bdot);
        if (aBase != bBase) return false;
    }
    return true;
}

// Main method
String htmlRenderer::generateConfigFormPage(bool editable) const {
    if (!config) return "<html><body><h1>No Config Loaded</h1></body></html>";
    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>") +
                  formatPageTitle("Edit Config") + "</title>" +
                  embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div class='form-box'>";
    html += "<h1>🛠 Edit Configuration</h1><form method='POST' action='/config/update'>";
    // Note: Domain field will be injected by configWebModule handler if needed

    auto orderedFormats = getOrderedFormats(*config);
    auto formatGroups = groupFormats(orderedFormats);

    // If no format sections found, fall back to showing all sections (like /all page)
    if (formatGroups.empty()) {
        html += "<p><em>No format sections found. Showing all configuration sections:</em></p>";
        auto sectionNames = config->getSectionNames();
        for (const auto& sectionName : sectionNames) {
            html += "<h2>[" + sectionName + "]</h2>";
            html += "<input type='hidden' name='section' value='" + sectionName + "'>";
            html += "<table class='config-table'><tr><th>Key</th><th>Value</th></tr>";
            const auto& section = config->getSection(sectionName);
            for (const auto& kv : section) {
                html += "\n<tr>\n<td>" + kv.first + "\n</td>\n<td>";
                html += "<input type='text' name='" + kv.first + "' value='" + kv.second + "'></td></tr>";
            }
            html += "</table><br>";
        }
    } else {
        int maxCheckboxes = 0;
        // Determine max leading checkboxes across all groups
        for (const auto& group : formatGroups) {
            auto fmtIt = std::find_if(
                orderedFormats.begin(), orderedFormats.end(),
                [&](const std::pair<String, std::vector<std::pair<String, String>>>& p) {
                    return p.first == group[0];
                });
            // Pointer guard for fmtIt
            if (fmtIt == orderedFormats.end()) {
                continue;
            }
            const auto& fields = fmtIt->second;
            maxCheckboxes =
                max(getMaxLeadingCheckboxes(*config, group, fields), maxCheckboxes);
            html += renderConfigTable(group, *config, fields, 2, editable);
        }
    }

    html += "<div class='form-actions-row'>";
    html += "<input type='submit' value='Save Configuration'>";
    html += "<a href=\"/schema_manual\" target=\"_blank\" class='schema-manual-link'>"
            "📘 Open Config Schema Manual</a>";
    html += "</div></form>";
    html += "<br><a href='/home'>Back to Home</a>";
    html += "</div>";
    html += "</body></html>";
    return html;
}

String htmlRenderer::renderInputField(const String& fullKey, const String& value,
                                      const String& type,
                                      const std::map<String, String>& formatMap) const {
    String baseType = type;
    bool isReadOnly = false;
    bool isPassword = false;

    int dotPos = type.indexOf('.');
    if (dotPos != -1) {
        baseType = type.substring(0, dotPos);
        String suffix = type.substring(dotPos + 1);
        isReadOnly = (suffix == "readonly");
        isPassword = (suffix == "password");
    }

    // Extract base key (strip section.)
    String baseKey = fullKey;
    int dot = fullKey.indexOf('.');
    if (dot != -1) baseKey = fullKey.substring(dot + 1);

    // Tooltip support
    String tooltip = "";
    auto tooltipKey = baseKey + ".tooltip";
    if (formatMap.count(tooltipKey)) {
        tooltip = " title='" + formatMap.at(tooltipKey) + "'";
    }

    // Handle checkbox
    if (baseType == "checkbox") {
        bool checked = (value == "true" || value == "1");
        String html =
            "<input type='checkbox' name='" + fullKey + "'" + (checked ? " checked" : "");
        if (isReadOnly) html += " disabled";
        html += tooltip + ">";
        if (isReadOnly)
            html += "<input type='hidden' name='" + fullKey + "' value='" + value + "'>";
        return html;
    }

    // Text or password input
    String html = "<input type='";
    html += isPassword ? "password" : "text";
    html += "' name='" + fullKey + "' value='" + value + "'";
    if (isReadOnly) html += " readonly style='background:#f5f5f5; color:#555'";
    html += tooltip + ">";
    return html;
}

String
htmlRenderer::renderConfigSubmitSummaryPage(const std::map<String, String>& updatedFields,
                                            bool verbose) const {
    Serial.printf("📬 Rendering submission summary (%zu fields updated)\n",
                  updatedFields.size());

    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
                         formatPageTitle("Config Updated") + "</title>") +
                  embeddedStyle + "</head><body>";
    html += "<h1>✅ Configuration Updated</h1>";
    html += "<table class='config-table'><tr><th>Field</th><th>New Value</th></tr>";

    for (const auto& kv : updatedFields) {
        html +=
            "<tr>\n<td>\n" + kv.first + "\n</td>\n<td>" + kv.second + "\n</td>\n</tr>";
    }

    html += "</table><br><a href='/all'>Edit More</a> | <a "
            "href='/home'>Home</a></body></html>";
    return html;
}

String htmlRenderer::renderConfigSection(const String& sectionName,
                                         const std::map<String, String>& fields,
                                         const std::map<String, String>& formatMap,
                                         bool rowFormat, bool verbose) const {
    String html;

    if (rowFormat) {
        html += "\n<tr>\n<th>" + sectionName + "\n</th>\n<td>";

        for (const auto& kv : fields) {
            const String& key = kv.first;
            const String& value = kv.second;
            if (key.startsWith("format.")) continue;

            String type = formatMap.count(key) ? formatMap.at(key) : "string";
            String fullKey = sectionName + "." + key;

            html += "<label style='margin-right:1.5em'>" + key + ": ";
            html += renderInputField(fullKey, value, type, formatMap);
            html += "</label>";
        }

        html += "</td></tr>\n";
    } else {
        html += "<tr><th colspan='2'>" + sectionName + "</th></tr>\n";

        for (const auto& kv : fields) {
            const String& key = kv.first;
            const String& value = kv.second;
            if (key.startsWith("format.")) continue;

            String type = formatMap.count(key) ? formatMap.at(key) : "string";
            String fullKey = sectionName + "." + key;

            html += "\n<tr>\n<td>" + key + "\n</td>\n<td>";
            html += renderInputField(fullKey, value, type, formatMap);
            html += "</td></tr>\n";
        }
    }

    return html;
}

String htmlRenderer::generateSPIFFSFileListPage(iFileSystemProvider* fsProvider) const {
    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
                         formatPageTitle("Filesystem Files") + "</title>") +
                  embeddedStyle + "</head><body>";
    html += "<h1>🗂 File Browser</h1>";
    html += "<table class='config-table'><tr><th>Filename</th><th>Size "
            "(bytes)</th><th>Actions</th></tr>";

    if (!fsProvider) {
        html += "<tr><td colspan='3'>Filesystem provider not available.</td></tr>";
        html += "</table></body></html>";
        return html;
    }

    // Ensure filesystem is mounted before accessing files
    if (!fsProvider->begin()) {
        html += "<tr><td colspan='3'>Failed to mount filesystem.</td></tr>";
        html += "</table></body></html>";
        return html;
    }

    fs::File root = fsProvider->open("/", "r");
    if (!root || !root.isDirectory()) {
        html += "<tr><td colspan='3'>Filesystem not mounted or directory error.</td></tr>";
    } else {
        fs::File file = root.openNextFile();
        bool any = false;
        while (file) {
            String name = file.name();
            size_t size = file.size();
            html += "\n<tr>\n<td>" + name + "\n</td>\n<td>" + String(size) + "\n</td>";
            html +=
                "\n<td>\n<a href='/files/view?name=" + name + "'>View</a>\n</td>\n</tr>";
            file = root.openNextFile();
            any = true;
        }
        if (!any) {
            html += "<tr><td colspan='3'>No files found.</td></tr>";
        }
        root.close();
    }

    html += "</table><br><a href='/home'>Back to Home</a></body></html>";
    return html;
}

String htmlRenderer::generateFileContentPage(const String& filename,
                                             const String& content,
                                             bool fileFound) const {
    Serial.printf("🧾 Rendering file viewer for: %s (found: %s)\n", filename.c_str(),
                  fileFound ? "yes" : "no");

    String html =
        String(
            "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
            formatPageTitle("View File") + "</title>") +
        embeddedStyle + "</head><body>";
    html += "<h1>📂 Viewing: " + filename + "</h1>";

    if (fileFound) {
        String lower = filename;
        lower.toLowerCase();
        if (lower.endsWith(".png") || lower.endsWith(".jpg") || lower.endsWith(".jpeg") ||
            lower.endsWith(".ico")) {
            // Use absolute path for image src to ensure proper routing
            String imagePath = filename.startsWith("/") ? filename : "/" + filename;
            html +=
                "<div style='margin:1em 0;'><img src='" + imagePath +
                "' alt='Image preview' "
                "style='max-width:128px;max-height:128px;border:1px solid #ccc;'></div>";
            html +=
                "<p style='color:#666;font-size:0.95em;'>Image preview above. <a href='" +
                imagePath + "' target='_blank'>Open raw file</a></p>";
        } else {
            html +=
                "<pre style='border:1px solid #ccc; padding:1em; background:#fdfdfd'>" +
                content + "</pre>";
        }
    } else {
        html +=
            "<p style='color:red;'>❌ File not found: <code>" + filename + "</code></p>";
    }

    html +=
        "<br><a href='/files'>Back to Files</a> | <a href='/home'>Home</a></body></html>";
    return html;
}

String htmlRenderer::generateInfoPage() const {
    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
                         formatPageTitle("Device Info") + "</title>") +
                  embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div class='info-box'>";
    html += "<h2 style='text-align: center;'><strong>📟 Device Information "
            "</strong></h2><br><br>";
    html += "<table class='config-table'>";
    html += "<tr><th>Field</th><th>Value</th></tr>";

    html += "<tr><td>Chip Model</td><td>" + String(ESP.getChipModel()) + "</td></tr>\n";
    html +=
        "<tr><td>Chip Revision</td><td>" + String(ESP.getChipRevision()) + "</td></tr>\n";
    html +=
        "<tr><td>CPU Frequency</td><td>" + String(ESP.getCpuFreqMHz()) + " MHz</td></tr>";
    html += "<tr><td>Flash Size</td><td>" +
            String(ESP.getFlashChipSize() / (1024 * 1024)) + " MB</td></tr>\n";
    html += "<tr><td>Sketch Size</td><td>" + String(ESP.getSketchSize()) +
            " bytes</td></tr>\n";
    html +=
        "<tr><td>Free Heap</td><td>" + String(ESP.getFreeHeap()) + " bytes</td></tr>\n";
    html += "<tr><td>MAC Address</td><td>" + WiFi.macAddress() + "</td></tr>\n";
    html += "<tr><td>Local IP</td><td>" + WiFi.localIP().toString() + "</td></tr>\n";
    html += "<tr><td>Channel</td><td>" + String(WiFi.channel()) + "</td></tr>\n";
    html += "<tr><td>SSID</td><td>" + WiFi.SSID() + "</td></tr>\n";
    html += "<tr><td>Signal Strength</td><td>" + String(WiFi.RSSI()) + " dBm</td></tr>\n";
    html += "</table>";
    html += "<br><a style='text-align: center;' href='/home'>Back to Home</a>";
    html += "</div>";
    html += "</body></html>";
    return html;
}

String htmlRenderer::generateAllSectionsPage() const {
    if (!config) return "<html><body><h1>No Config Loaded</h1></body></html>";

    String html =
        String(
            "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
            formatPageTitle("Edit All") + "</title>") +
        embeddedStyle + "</head><body>";
    html += "<div class='form-box'>";
    html += "<h1>Edit All Configuration</h1>";
    html += "<form method='POST' action='/config/update'>";

    auto sectionNames = config->getSectionNames();
    for (const auto& sectionName : sectionNames) {
        html += "<h2>[" + sectionName + "]</h2>";
        html += "<input type='hidden' name='section' value='" + sectionName + "'>";
        html += "<table class == 'config-table'><tr><th>Key</th><th>Value</th></tr>";
        const auto& section = config->getSection(sectionName);
        for (const auto& kv : section) {
            html += "\n<tr>\n<td>" + kv.first + "\n</td>\n<td>";
            html += "<input type='text' name='" + kv.first + "' value='" + kv.second +
                    "'></td></tr>";
        }
        html += "</table><br>";
    }

    html += "<input type='submit' value='Save All Changes'>";
    html += "</form><br><a href='/home'>Back to Home</a>";
    html += "</div>";
    return html;
}

String htmlRenderer::generateUploadPage() const {
    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Upload "
                         "to LittleFS</title>") +
                  embeddedStyle + "</head><body>";
    html += "<h1>Upload File to LittleFS</h1>";
    html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
    html +=
        "<input type='file' name='upload'><br><br><input type='submit' value='Upload'>";
    html += "</form><br><a href='/home'>Back to Home</a></body></html>";
    return html;
}

String htmlRenderer::generateFirmwareUpdatePage() const {
    String html = String("<!DOCTYPE html><html><head><meta "
                         "charset='UTF-8'><title>" + formatPageTitle("Firmware Update") + "</title>") +
                  embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div style='max-width:500px;margin:0 auto;padding:20px;'>";
    html += "<h1>🔧 Firmware Update</h1>";

    html += "<div class='warning-box'>";
    html += "<h3>⚠️ Important Update Information:</h3><ul>";
#ifdef ESP8266
    html += "<li><strong>Maximum file size:</strong> 64 KB</li>";
#else
    html += "<li><strong>Maximum file size:</strong> 1024 KB</li>";
#endif
    html += "<li><strong>Supported format:</strong> .bin files only</li>";
    html += "<li><strong>Power requirement:</strong> Stable power supply essential</li>";
    html += "<li><strong>Restart:</strong> Device will restart automatically after "
            "update</li>";
    html += "<li><strong>Safety:</strong> Do not power off during update process</li>";
    html += "</ul></div>";

    html += "<div class='info-box'>";
#if defined(ESP8266) || defined(ESP32)
    html += "<p><strong>Current Platform:</strong> ";
#    ifdef ESP8266
    html += "ESP8266";
#    else
    html += "ESP32";
#    endif
    html += "</p>";
    html +=
        "<p><strong>Free Memory:</strong> " + String(ESP.getFreeHeap()) + " bytes</p>";
#endif
#ifdef ESP8266
    html += "<p><strong>Max Upload Size:</strong> 64 KB</p>";
#else
    html += "<p><strong>Max Upload Size:</strong> 1024 KB</p>";
#endif

    html += "<p><strong>Current Firmware Build:</strong>";
    html += "Compiled on <code>" + String(__DATE__) + " at " + String(__TIME__) +
            "</code></p>";
    html += "</div>";

    //    html += "<div
    //    style='background:#f8f9fa;padding:20px;border-radius:5px;margin:20px 0;'>";
    html += "<div class='standard-box'>";
    html += "<h3>📁 Select Firmware File</h3>";
    html += "<form method='POST' action='/update' enctype='multipart/form-data'>";
    html += "<label for='firmware'>Choose firmware file (.bin):</label><br>";
    html += "<input type='file' name='firmware' id='firmware' accept='.bin' required "
            "style='margin:10px 0;padding:10px;width:100%;box-sizing:border-box;'><br>";
    html += "<input type='submit' value='🚀 Upload Firmware' "
            "onclick='this.disabled=true;this.value=\"Uploading...\";this.form.submit();'"
            " class='submit-button'>";
    html += "</form></div>";

    html += "<br><a href='/home'>Back to Home</a>";
    html += "</div>";
    html += "</body></html>";
    return html;
}

String htmlRenderer::generateDownloadPage() const {
    String html = String("<!DOCTYPE html><html><head><meta "
                         "charset='UTF-8'><title>" + formatPageTitle("Download LittleFS File") + "</title>") +
                  embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div class='standard-box'>";
    html += "<h1>📥 Download a File from LittleFS</h1><br>";

    html += "<form method='GET' action='/download'>";
    html += "<label for='filename'>Select file:</label> ";
    html += "<select name='filename'>";

    File root = LittleFS.open("/");
    if (!root || !root.isDirectory()) {
        html += "<option value=''>LittleFS not mounted</option>";
    } else {
        File file = root.openNextFile();
        bool any = false;
        while (file) {
            String name = file.name();
            html += "<option value='" + name + "'>" + name + "</option>";
            file = root.openNextFile();
            any = true;
        }
        if (!any) {
            html += "<option value=''>No files found</option>";
        }
    }

    html += "</select> <input class='submit-button' type='submit' value='Download'>";
    html += "</form><br><a href='/home'>Back to Home</a></body></html>";
    return html;
}

// Helper method to get favicon link tag
String htmlRenderer::getFaviconLink() const {
    // Check if favicon.ico exists in LittleFS
    if (LittleFS.exists("/favicon.ico")) {
        return "<link rel=\"shortcut icon\" rel=\"icon\" type=\"image/x-icon\" "
               "href=\"/favicon.ico\">";
    }
    // Check for PNG favicon
    else if (LittleFS.exists("/favicon.png")) {
        return "<link rel=\"shortcut icon\" rel=\"icon\" type=\"image/png\" "
               "href=\"/favicon.png\">";
    }
    // Check for JPG favicon
    else if (LittleFS.exists("/favicon.jpg")) {
        return "<link rel=\"shortcut icon\" rel=\"icon\" type=\"image/jpeg\" "
               "href=\"/favicon.jpg\">";
    }
    // Fallback to emoji SVG
    else {
        return "<link rel=\"icon\" href=\"data:image/svg+xml,<svg "
               "xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><text y='.9em' "
               "font-size='90'>🛜</text></svg>\">";
    }
}

// Helper method to format page title with application name and version
String htmlRenderer::formatPageTitle(const String& pageTitle) const {
    if (!config) return pageTitle + " - No Config Loaded";
    
    auto systemSection = config->getSection("system");
    String appName = systemSection.count("application_name") ? systemSection.at("application_name") : "ESP Device";
    String version = systemSection.count("version") ? systemSection.at("version") : "1.0.0";
    
    return appName + " v" + version + " - " + pageTitle;
}

String htmlRenderer::generateRestartPage() const {
    String html = String("<!DOCTYPE html><html><head><meta "
                         "charset='UTF-8'><title>" + formatPageTitle("Restart Device") + "</title>") +
                  embeddedStyle + getFaviconLink() + "</head><body>";
    html += "<div style='max-width:600px;margin:0 auto;padding:20px;'>";
    html += "<h1 style='text-align:center;'>🔄 Restart Device</h1>";

    //    html += "<div style='background:#fff3cd;border:1px solid
    //    #ffeaa7;padding:20px;margin:20px auto;border-radius:10px;border-left:5px solid
    //    #ffc107;max-width:500px;text-align:left;'>";
    html += "<div class='warning-box'>";
    html += "<h3 style='color:#856404;margin-top:0;text-align:left;'>⚠️ Warning</h3>";
    html += "<p style='text-align:left;'>Restarting the device will:</p>";
    html += "<ul style='text-align:left;margin:10px 0;'>";
    html += "<li>Terminate all active connections</li>";
    html += "<li>Clear temporary data from memory</li>";
    html += "<li>Reset all runtime statistics</li>";
    html += "<li>Reload configuration from flash storage</li>";
    html += "<li>Reinitialize all system components</li>";
    html += "</ul>";
    html += "<p style='text-align:left;'><strong>The restart process typically takes "
            "10-15 seconds.</strong></p>";
    html += "</div>";

    //    html += "<div
    //    style='background:#d1ecf1;padding:15px;border-radius:8px;margin:20px
    //    auto;max-width:500px;text-align:left;'>";
    html += "<div class='info-box'>";
#if defined(ESP8266) || defined(ESP32)
    html += "<p style='text-align:left;'><strong>Platform:</strong> ";
#    ifdef ESP8266
    html += "ESP8266";
#    else
    html += "ESP32";
#    endif
    html += "</p>";
    html += "<p style='text-align:left;'><strong>Current uptime:</strong> " +
            String(millis() / 1000) + " seconds</p>";
    html += "<p style='text-align:left;'><strong>Free memory:</strong> " +
            String(ESP.getFreeHeap()) + " bytes</p>";
#else
    html += "<p style='text-align:left;'><strong>Current uptime:</strong> " +
            String(millis() / 1000) + " seconds</p>";
#endif
    html += "</div>";

    html += "<div style='margin:30px 0;text-align:center;'>";
    html += "<form method='POST' action='/restart/confirm' style='display:inline;'>";
    html += "<input type='submit' value='🔄 Confirm Restart' "
            "style='background:#dc3545;color:white;padding:15px "
            "30px;margin:10px;border:none;border-radius:8px;font-weight:bold;cursor:"
            "pointer;font-size:16px;'>";
    html += "</form>";
    html += "<a href='/' style='display:inline-block;padding:15px "
            "30px;margin:10px;text-decoration:none;border-radius:8px;font-weight:bold;"
            "background:#6c757d;color:white;font-size:16px;'>❌ Cancel</a>";
    html += "</div>";

    html += "<p style='margin-top:30px;color:#666;font-size:14px;text-align:center;'>";
    html += "💡 <strong>Tip:</strong> The device will be accessible again shortly after "
            "restart.";
    html += "</p>";
    html += "</div>";

    html += "</body></html>";
    return html;
}

String htmlRenderer::generateSectionEditForm(
    const String& sectionName, const std::map<String, String>& section,
    const std::map<String, std::map<String, String>>& configMap) const {
    String html;

    html += "<form method='post' action='/submit-section'>\n";
    html += "<table class='config-table'>\n";
    html += "<tr><th colspan='2'>" + sectionName + "</th></tr>\n";

    // Fetch format map if available
    std::map<String, String> formatMap;
    if (section.count("format.use")) {
        const String& formatID = section.at("format.use");
        if (configMap.count(formatID)) {
            formatMap = configMap.at(formatID);
        }
    }

    for (const auto& kv : section) {
        const String& key = kv.first;
        const String& value = kv.second;

        if (key.startsWith("format.")) continue;

        String inputType = formatMap.count(key) ? formatMap.at(key) : "string";
        String fullKey = sectionName + "." + key;

        html += "\n<tr>\n<td>" + key + "\n</td><td>\n";
        html += renderInputField(fullKey, value, inputType, formatMap);
        html += "</td></tr>\n";
    }

    html += "</table>\n";
    html += "<input class='submit-button' type='submit' value='Save Section'>\n";
    html += "</form>\n";

    return html;
}

String htmlRenderer::generateConfigErrorPage(const String& errorMessage) const {
    Serial.println("🚨 Rendering configuration error page");

    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
                         formatPageTitle("Config Error") + "</title>") +
                  embeddedStyle + "</head><body>";
    html += "<h1 style='color:red;'>Configuration Error</h1>";
    html += "<p>" + errorMessage + "</p>";
    html += "<br><a href='/config'>Back to Config Editor</a> | <a "
            "href='/home'>Home</a></body></html>";
    return html;
}

String htmlRenderer::generateConfigSubmitSummaryPage(
    const std::map<String, String>& updatedFields) const {
    Serial.printf("📬 Rendering submission summary (%zu fields updated)\n",
                  updatedFields.size());

    String html = String("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" +
                         formatPageTitle("Config Updated") + "</title>") +
                  embeddedStyle + "</head><body>";
    html += "<h1>✅ Configuration Updated</h1>";
    html += "<table class='config-table'><tr><th>Field</th><th>New Value</th></tr>";

    for (const auto& kv : updatedFields) {
        html +=
            "\n<tr>\n<td>" + kv.first + "\n</td>\n<td>" + kv.second + "\n</td>\n</tr>";
    }

    html += "</table><br><a href='/all'>Edit More</a> | <a "
            "href='/home'>Home</a></body></html>";
    return html;
}

String
htmlRenderer::getInputTypeForField(const String& key,
                                   const std::map<String, String>& formatMap) const {
    auto it = formatMap.find(key + ".format");
    if (it != formatMap.end()) {
        // Pointer guard for it
        if (it == formatMap.end()) {
            return "text";
        }
        const String& fmt = it->second;
        if (fmt == "password") return "password";
        if (fmt == "integer") return "number";
        if (fmt == "checkbox") return "checkbox";
        if (fmt == "macaddress") return "text"; // optional custom validator
        if (fmt == "ipaddress") return "text";  // same
    }

    if (key.endsWith("password") || key == "password") return "password";
    if (key.startsWith("use") || key.endsWith("active")) return "checkbox";
    return "text";
}

/*!SECTION
const String htmlRenderer::embeddedStyle =
    "<style>"
    "body { font-family: sans-serif; margin: 20px; background-color: #f6fff6; color:
#2c3e50; }" "h1, h2 { color: #3c763d; }" "table { border-collapse: collapse; width: 100%;
background-color: #ffffff; }" "th, td { border: 1px solid #b2d8b2; padding: 8px; }" "th {
background-color: #dff0d8; text-align: left; }" "td:first-child { text-align: right;
font-weight: bold; white-space: nowrap; width: 20%; }" "td:last-child { text-align: left;
}" "input[type='text'], input[type='password'] { width: 100%; box-sizing: border-box;
background-color: #fafff7; border: 1px solid #c2e0c6; padding: 6px; font-size: 1rem; }"
    "input[type='checkbox'] { transform: scale(1.1); margin-right: 0.5em; }"
    "input[readonly] { background: #f3f3f3; color: #666; border: 1px solid #ccc; }"
    "input[type='submit'], input[type='button'] { background-color: #4CAF50; color: white;
border: none; padding: 10px 20px; cursor: pointer; }" "input[type='submit']:hover,
input[type='button']:hover { background-color: #45a049; }"
    ".readonly-field { display: inline-block; padding: 6px 8px; background: #f3f3f3;
color: #444; font-family: monospace; }" "table.config-table { width: 100%;
border-collapse: collapse; table-layout: auto; margin-bottom: 1.5em; }"
    "table.config-table th, table.config-table td { border: 1px solid #b2d8b2; padding:
8px; }" "table.config-table input[type='text'], table.config-table input[type='password']
{ width: 100%; }" "table.config-table label { margin-right: 1.5em; display: inline-block;
}" "pre { background: #f0f0f0; padding: 1em; overflow-x: auto; }" "a { color: #3c763d; }"
    "</style>";
*/