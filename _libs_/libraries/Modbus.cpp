#include "Modbus.h"

REGISTER_DEBUG(Modbus);

Modbus::Modbus(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

}
