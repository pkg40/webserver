#pragma once
#include <Arduino.h>
class iWebModule;
class iWebServer {
public:
    virtual void addModule(iWebModule* module) = 0;
    virtual void begin() = 0;
    virtual ~iWebServer() {}
};
