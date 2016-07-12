#include "ByzanceMessageInputRegistration.h"

#include "ByzanceCore.h"
#include "ByzanceParser.h"

ByzanceMessageInputRegistration::ByzanceMessageInputRegistration(const char* name, void (*fptr)(ByzanceParser*)) {
    _name = name;
    _function.attach(fptr);
    ByzanceCore::addMessageInputRegistration(this);
}

const char* ByzanceMessageInputRegistration::getName() {
    return _name;
}

void ByzanceMessageInputRegistration::call(ByzanceParser* value) {
    _function.call(value);
}
