#ifndef BYZANCEDIGITALINPUTREGISTRATION_H
#define BYZANCEDIGITALINPUTREGISTRATION_H

#include "mbed.h"

class ByzanceDigitalInputRegistration {
public:
    ByzanceDigitalInputRegistration(const char* number, void (*fptr)(bool));
    const char* getName();
    void call(bool value);
    bool getLastValue();
protected:
    const char* _name;
    bool _lastValue = false;
    FunctionPointerArg1<void, bool> _function;
};


#endif
