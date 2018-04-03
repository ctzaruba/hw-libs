/*
 * GSMInterface.cpp
 *
 *  Created on: 28. 3. 2018
 *      Author: martin
 */

/* Copyright (c) 2017 ARM Limited
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "GSMInterface.h"

//#if NSAPI_PPP_AVAILABLE

GSMInterface::GSMInterface() : PPPCellularInterface(&_serial, debug),
							  _serial(MDMTXD, MDMRXD, 115200),
							  _rst(Y15,PIN_OUTPUT,OpenDrain,0)
{
	_rst = 0;
	wait_ms(50);
	_rst=1;
    _dcd_pin = MDMDCD;
    _active_high = MDM_PIN_POLARITY;
}

GSMInterface::~GSMInterface()
{
    //do nothing
}

void GSMInterface::modem_power_up()
{
	printf("modem power up\n");
	_rst = 0;
	wait_ms(50);
	_rst=1;
	Thread::wait(3000);
	_serial.set_baud(115200);
}

void GSMInterface::enable_hup(bool enable)
{
    _serial.set_data_carrier_detect(enable ? _dcd_pin : NC, _active_high);
}

//#endif // NSAPI_PPP_AVAILABLE



