#pragma once
#include <Arduino.h>
class iWebServer;
class iWebModule {
public:
    virtual void registerEndpoints(iWebServer* server, bool verbose = false) = 0;
//    virtual ~iWebModule() {}
    virtual ~iWebModule() = default;
};
