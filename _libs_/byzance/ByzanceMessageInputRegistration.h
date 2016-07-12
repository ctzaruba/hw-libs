#ifndef BYZANCEMESSAGEINPUTREGISTRATION_H
#define BYZANCEMESSAGEINPUTREGISTRATION_H

#include "mbed.h"

class ByzanceParser;

class ByzanceMessageInputRegistration {
public:
    ByzanceMessageInputRegistration(const char* name, void (*fptr)(ByzanceParser*));
    const char* get_name();
    void call(ByzanceParser* value);
protected:
    const char* _name;
    FunctionPointerArg1<void, ByzanceParser*> _function;
};

#endif
