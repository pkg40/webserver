# htmlRenderer Library Analysis

## Executive Summary
htmlRenderer provides a modular, extensible HTML generation engine for ESP32/ESP8266 projects. It supports dynamic config forms, file lists, QR code pages, and more, with embedded CSS and JS for modern UI.

## Core Features
- Dynamic config form generation from std::map structures
- Home/info/QR code/file list/upload/download/restart/firmware update pages
- Embedded CSS/JS for responsive, user-friendly UI
- Section/grouping logic for config fields
- Utility methods for rendering input fields, tables, and error pages
- Designed for integration with configManager2 and webserver modules

## API Overview
- `generateConfigFormPage(config, editable)`: Render config edit/view form
- `generateHomePage()`, `generateInfoPage()`, `generateRestartPage()`, etc.: Render system pages
- `renderInputField(...)`: Render HTML input for a config field
- `printSectionData(...)`: Debug print for config sections
- All methods return HTML as Arduino String

## Usage Example
```cpp
#include <htmlRenderer/htmlRenderer.hpp>
#include <map>

std::map<String, std::map<String, String>> config = {
    {"wifi", { {"ssid", "TestSSID"}, {"password", "TestPass"} }},
    {"system", { {"mode", "test"}, {"version", "1.0"} }}
};

htmlRenderer renderer(&config);
String html = renderer.generateConfigFormPage(config, true);
Serial.println(html);
```

## Integration
- Used by webserver modules to render config and system pages
- Accepts config data as std::map, compatible with configManager2
- Can be extended for custom pages or input types

## Recommendations
- Ensure all config field types are documented for input rendering
- Consider adding support for more HTML5 input types
- Document embedded CSS/JS for easy customization
- Add more examples for advanced UI scenarios

## License
MIT

## Author
Peter K Green (pkg40)
