# Config Domain Extension Scheme

## Overview

The config web module now supports multiple configManager instances through a domain registry system. This allows you to access different configuration files (e.g., `wifiConfig`, `stateConfig`, `smConfig`) via web routes.

## Usage

### 1. Register Config Domains

```cpp
#include <configDomainRegistry.hpp>
#include <configWebModule.hpp>

// Create registry
configDomainRegistry registry;

// Register domains (first one becomes default)
registry.registerDomain("wifi", wifiConfig_p, true);  // Default domain
registry.registerDomain("stateMachine", &stateConfig, false);
registry.registerDomain("savedState", &smConfig, false);

// Create config module with registry
configWebModule* configModule = new configWebModule(wifiConfig_p, renderer, &registry);
```

### 2. Access Routes

- `/config` - Formatted form for default domain (wifi)
- `/config/wifi` - Formatted form for wifi domain
- `/config/stateMachine` - Formatted form for stateMachine domain
- `/config/savedState` - Formatted form for savedState domain
- `/config/wifi/all` - All elements form for wifi domain
- `/config/stateMachine/all` - All elements form for stateMachine domain
- `/config/update` - Update endpoint (uses domain from form or default)

### 3. Form Submission

Forms automatically include a hidden `domain` field that identifies which config domain to update. The update handler will:
1. Extract the domain from the form (or use default)
2. Get the appropriate configProvider from the registry
3. Save changes to the correct config file

## Implementation Notes

- Each domain maintains its own configManager instance
- The registry maps domain names to iConfigProvider pointers
- htmlRenderer instances are created on-demand for each domain (memory-efficient)
- Backward compatible: existing `/config` route still works with default domain

## Example: Registering State Machine Config

```cpp
// In setup() or initialization code
configDomainRegistry* configRegistry = new configDomainRegistry();

// Register main WiFi config as default
configRegistry->registerDomain("wifi", wifiConfig_p, true);

// Register state machine configs
configRegistry->registerDomain("stateMachine", &stateConfig, false);
configRegistry->registerDomain("savedState", &smConfig, false);

// Pass registry to configWebModule constructor
configWebModule* cfgModule = new configWebModule(wifiConfig_p, renderer, configRegistry);
```

