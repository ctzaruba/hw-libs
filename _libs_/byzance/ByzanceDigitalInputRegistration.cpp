#include "ByzanceDigitalInputRegistration.h"

#include "ByzanceCore.h"

ByzanceDigitalInputRegistration::ByzanceDigitalInputRegistration(const char* name, void (*fptr)(bool)) {
    _name = name;
    _function.attach(fptr);
    ByzanceCore::addDigitalInputRegistration(this);
}

const char* ByzanceDigitalInputRegistration::getName() {
    return _name;
}

void ByzanceDigitalInputRegistration::call(bool value) {
    _lastValue = value;
    _function.call(value);
}

bool ByzanceDigitalInputRegistration::getLastValue() {
    return _lastValue;
}
