# htmlRenderer Usage Examples

## Basic Example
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

## Testbench Example
```cpp
#include <htmlRenderer/htmlRenderer.hpp>
#include <map>

std::map<String, std::map<String, String>> config = {
    {"wifi", { {"ssid", "TestSSID"}, {"password", "TestPass"}, {"channel", "6"} }},
    {"system", { {"mode", "test"}, {"version", "1.0"} }}
};

htmlRenderer renderer(&config);

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== htmlRenderer Testbench ===");

    Serial.println("\n[Config Form Page]");
    Serial.println(renderer.generateConfigFormPage(config, true));

    Serial.println("\n[Home Page]");
    Serial.println(renderer.generateHomePage());

    Serial.println("\n[Info Page]");
    Serial.println(renderer.generateInfoPage());

    Serial.println("\n[Restart Page]");
    Serial.println(renderer.generateRestartPage());

    Serial.println("\n[Download Page]");
    Serial.println(renderer.generateDownloadPage());

    Serial.println("\n[Upload Page]");
    Serial.println(renderer.generateUploadPage());

    Serial.println("\n[Firmware Update Page]");
    Serial.println(renderer.generateFirmwareUpdatePage());

    Serial.println("\n[All Sections Page]");
    Serial.println(renderer.generateAllSectionsPage());

    Serial.println("\n=== Testbench Complete ===");
}

void loop() {
    // Nothing needed for testbench
}
```

## Integration Example (Webserver)
```cpp
#include <htmlRenderer/htmlRenderer.hpp>
#include <configManager2.hpp>
#include <configWebModule.hpp>

configManager2 config;
htmlRenderer renderer(&config.getConfig());
configWebModule configModule(&config, &renderer);
// Register configModule with your webserver adapter
```
