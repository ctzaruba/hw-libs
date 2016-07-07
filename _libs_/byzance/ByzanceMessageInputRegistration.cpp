#include "ByzanceMessageInputRegistration.h"

#include "byzance_tmp.h"
#include "ByzanceParser.h"

ByzanceMessageInputRegistration::ByzanceMessageInputRegistration(const char* name, void (*fptr)(ByzanceParser*)) {
    _name = name;
    _function.attach(fptr);
    Byzance::addMessageInputRegistration(this);
}

const char* ByzanceMessageInputRegistration::getName() {
    return _name;
}

void ByzanceMessageInputRegistration::call(ByzanceParser* value) {
    _function.call(value);
}
