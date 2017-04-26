#ifndef BYZANCEANALOGINPUTREGISTRATION_H
#define BYZANCEANALOGINPUTREGISTRATION_H

#include "mbed.h"

class ByzanceAnalogInputRegistration {
public:
    ByzanceAnalogInputRegistration(const char* number, void (*fptr)(float));
    const char* getName();
    void call(float value);
    float getLastValue();
protected:
    const char* _name;
    float _lastValue = 0.0f;
    Callback<void(float)> _function;
};

#endif /* BYZANCEANALOGINPUTREGISTRATION_H */
