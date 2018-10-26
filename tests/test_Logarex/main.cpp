#include "byzance.h"
#include "Logarex.h"
#include "cosem_objects.h"

void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

Logarex electrometer(X11, X09, X12);

bool device_present = false;

int rc = 0;

uint32_t tmp32 = 0;

cosem_obj request;

char		response[32];
uint32_t	len = 0;
uint8_t		type = 0;

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void init(){

}

void loop() {

	// no device(s) -> search
	if(!device_present){

		to_computer("searching device(s)...\n");

		rc = electrometer.search_device();
		if(rc){
			to_computer("device search error\n");
		} else {
			to_computer("device(s) found\n");
			device_present = true;
		}


	// device(s) present -> communicate
	} else {

		uint16_t tmpu16;
		uint32_t tmpu32;
		float	tmpf;

		request = COSEM_1_0_01_08_00_255_METER_READING_PA;
		rc = electrometer.send_request(&request, response, &len, &type);
		if(rc){
			to_computer("device request failed (error = %d)\n", rc);
		} else {
			to_computer("request successful; type = %d\n", type);

			to_computer("content len = %d\n", len);

			switch(type){
			case SML_VALUE_BOOLEAN:
				break;
			case SML_VALUE_STRING:
				break;
			case SML_VALUE_UINT8:
				break;
			case SML_VALUE_UINT16:
				memcpy(&tmpu16, response, 2);
				to_computer("result = %d\n", tmpu16);
				break;
			case SML_VALUE_UINT32:
				memcpy(&tmpu32, response, 4);

				to_computer("result = %d\n", tmpu32);
				break;

			case SML_VALUE_UINT64:

				// recalc to float
				for(uint32_t i = 0; i<4; i++){
					to_computer("data[%d] = 0x%02X\n", i, response[i]);
					tmpf+=(float)(response[i])*(pow(2,i*8));
				}

				tmpf /= 10000.0;

				to_computer("result = %f\n", tmpf);

				break;

			case SML_VALUE_INT8:
				break;

			case SML_VALUE_INT16:
				break;

			case SML_VALUE_INT32:
				break;

			case SML_VALUE_INT64:
				break;

			}

			for(uint32_t i = 0; i<len; i++){
				to_computer("content[%d] = 0x%02X\n", i, response[i]);
			}

		}

	}

	Thread::wait(100);

	to_computer("IODA running...; ip = %s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("IODA running...; uptime = %d\n", tmp32);


}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

