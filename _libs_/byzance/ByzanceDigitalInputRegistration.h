#ifndef BYZANCEDIGITALINPUTREGISTRATION_H
#define BYZANCEDIGITALINPUTREGISTRATION_H

#include "mbed.h"

class ByzanceDigitalInputRegistration {
public:
    ByzanceDigitalInputRegistration(const char* number, void (*fptr)(bool));
    const char* get_name();
    void call(bool value);
    bool get_last_value();
protected:
    const char* _name;
    bool _lastValue = false;
    Callback<void(bool)> _function;
};


#endif /* BYZANCEDIGITALINPUTREGISTRATION_H */
