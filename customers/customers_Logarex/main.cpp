#include "byzance.h"
#include "Logarex.h"
#include "Logarex_cosem_objects.h"

void disconnected(uint8_t index);
void cosemhex2ascii(cosem_obj* obj_in, char* obj_out);
void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 0

// addr, server id, cosem, value
MESSAGE_OUTPUT(logarex_output, STRING, STRING, STRING, STRING);

// server id, error_tx, error_rx, error_parse, failcounter
MESSAGE_OUTPUT(error_output, STRING, INTEGER, INTEGER, INTEGER, INTEGER);

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

Logarex electrometer(X06, X07, X05); // gateway pinset
//Logarex electrometer(X11, X09, X12); // devkit pinset

bool search_required = true;

int rc = 0;

uint32_t tmp32 = 0;

char buff8[8];

char buff[64];
uint8_t addr;

char dev_addr[8];
char server_id[32];
char cos_object[32];
char read_data[32];
char value_str[128];

cosem_obj request[4];

char		response[128];
uint32_t	len = 0;
uint8_t		type = 0;

uint16_t tmpu16;
uint32_t tmpu32;
float	tmpf;

uint8_t tmp8;

//hdlc_obj	device_list[8];
uint8_t	device_counter;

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

	// wait to settle
	ThisThread::sleep_for(1000);

	request[0] = COSEM_1_0_01_08_00_255_METER_READING_PA;
	request[1] = COSEM_1_0_31_07_00_255_CURRENT_L1;
	request[2] = COSEM_1_0_51_07_00_255_CURRENT_L2;
	request[3] = COSEM_1_0_71_07_00_255_CURRENT_L3;

	electrometer.attach_disconnected(disconnected);

}

void loop() {

	// no device(s) -> search
	if(search_required){

		to_computer("searching device(s)...\n");

		rc = electrometer.search_device();
		if(rc<0){
			to_computer("device search error\n");
		} else {

			electrometer.get_counter(&device_counter);

			to_computer("%d devices in list\n", device_counter);
			for(uint32_t i = 0; i<device_counter; i++){

				server_id[0] = 0x00;

				electrometer.get_lmn_subs(i, (uint8_t*)buff);

				// first 10 bytes is valid lmn_subs name; convert it from bin to ASCII
				for(uint32_t j = 0; j<10; j++){
					sprintf(buff8,"%02X", buff[j]);
					strcat(server_id, buff8);
				}

				electrometer.get_addr(i, &addr);

				// convert addr to ASCII
				sprintf(dev_addr, "%02X", addr);

				to_computer("- addr = 0x%02X; Server-ID = %s\n", addr, server_id);
			}
			search_required = false;
		}


	// device(s) present -> communicate
	} else {

		// query all COSEM objects
		for(uint32_t l = 0; l<4; l++){

			cosemhex2ascii(&request[l], cos_object);

			/*
			cos_object[0] = 0x00;

			//to_computer("*** REQUEST START ***\n");

			// convert COSEM object to ASCII (byte 0 to 5)
			for(uint32_t i = 0; i<5; i++){
				sprintf(buff8, "%d.", *((char *)&request[l] + i));
				strcat(cos_object, buff8);
			}
			sprintf(buff8, "%d;", *((char *)&request[l] + 5));
			strcat(cos_object, buff8);

			// class ID byte 6 and 7 (swapped because of endianity)
			sprintf(buff8, "%u;", (*((uint8_t *)&request[l] + 6)<<8) | *((uint8_t *)&request[l] + 7));
			strcat(cos_object, buff8);

			// class version last byte, usually 0
			sprintf(buff8, "%d", *((char *)&request[l] + 8));
			strcat(cos_object, buff8);
			*/

			to_computer("reading COSEM = %s\n", cos_object);

			/*
			 * query all connected devices
			 */
			for(uint32_t j = 0; j<device_counter; j++){

				server_id[0] = 0x00;

				electrometer.get_lmn_subs(j, (uint8_t*)buff);

				// first 10 bytes is valid lmn_subs name; convert it from bin to ASCII
				for(uint32_t k = 0; k<10; k++){
					sprintf(buff8,"%02X", buff[k]);
					strcat(server_id, buff8);
				}

				electrometer.get_addr(j, &addr);

				// convert addr to ASCII
				sprintf(dev_addr, "%02X", addr);

				rc = electrometer.send_request(j, &request[l], response, &len, &type);
				if(rc){

					/*
					to_computer("******************** ERROR ********************\n");
					to_computer("device request failed (error = %d)\n", rc);
					to_computer("******************** ERROR ********************\n");
					*/

					sprintf(value_str, "error");

					/*
					 * send error report to blocko
					 */
					uint32_t error_tx = 0;
					uint32_t error_rx = 0;
					uint32_t error_parse = 0;
					uint32_t error_failcounter = 0;

					electrometer.get_error_tx(j, &error_tx);
					electrometer.get_error_rx(j, &error_rx);
					electrometer.get_error_parse(j, &error_parse);
					electrometer.get_failcounter(j, &error_failcounter);

					error_output(server_id, error_tx, error_rx, error_parse, error_failcounter);

				} else {

					tmpf = 0.0;

					//to_computer("request successful; type = %d, len = %d\n", type, len);

					switch(type){
					case SML_VALUE_BOOLEAN:
						break;
					case SML_VALUE_STRING:
						break;
					case SML_VALUE_UINT8:
						break;
					case SML_VALUE_UINT16:
						memcpy(&tmpu16, response, 2);
						//to_computer("result = %d\n", tmpu16);
						break;
					case SML_VALUE_UINT32:
						memcpy(&tmpu32, response, 4);

						/*
						to_computer("-------------------- RESULT --------------------\n");
						to_computer("result = %d\n", tmpu32);
						to_computer("-------------------- RESULT --------------------\n");
						*/
						break;

					case SML_VALUE_UINT64:

						// recalc to float
						for(uint32_t i = 0; i<8; i++){

							//to_computer("response[%d] = 0x%02X\n", i, response[i]);

							tmpf+=(float)(response[i])*(pow(2,i*8));
						}

						//to_computer("l = %d\n", l);

						// the first field of request array = OBIS 1.0.1.8.0.255
						if(l == 0){
							//to_computer("1.0.1.8.0.255 detected -> divide result by 10 000 (convert to kWh)\n");
							tmpf /= 10000.0;
						// other three values are current in mA -> convert to amps
						} else {
							tmpf /= 1000.0;
						}

						/*
						to_computer("-------------------- RESULT --------------------\n");
						to_computer("result = %f\n", tmpf);
						to_computer("-------------------- RESULT --------------------\n");
						*/

						sprintf(value_str, "%.7f", tmpf);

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

					//to_computer("errors=%d\n", device_list[j].request_error);

					// send only if there is no error and the value was properly measured
					logarex_output(dev_addr, server_id, cos_object, value_str);

				}

				to_computer("addr=%s, server_id=%s, cos_object=%s, value_str=%s\n", dev_addr, server_id, cos_object, value_str);

				Console::info("addr=%s, server_id=%s, cos_object=%s, value_str=%s\n", dev_addr, server_id, cos_object, value_str);

				if(search_required){
					to_computer("breaking query process, going to search\n");
					break;
				}

				ThisThread::sleep_for(50);
			}

			// all COSEM'S
			ThisThread::sleep_for(50);


		}
	}

	rc = electrometer.clear();
	if(rc){
		to_computer("cleared %d unexpected incomming messages\n", rc);
	}

	ThisThread::sleep_for(1000);

	to_computer("IODA running...; ip = %s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("IODA running...; uptime = %d\n", tmp32);

	to_computer("IODA running...; full_id = %s\n", Byzance::get_full_id());


}

void disconnected(uint8_t index){

	to_computer("device %d has been disconnected. New search is required\n", index);

	search_required = true;
}

void cosemhex2ascii(cosem_obj* obj_in, char* obj_out){

	// clear output
	memset(obj_out, 0x00, 1);

	// convert COSEM object to ASCII (byte 0 to 5)
	for(uint32_t i = 0; i<5; i++){
		sprintf(buff8, "%d.", *((char *)obj_in + i));
		strcat(obj_out, buff8);
	}
	sprintf(buff8, "%d;", *((char *)obj_in + 5));
	strcat(obj_out, buff8);

	// class ID byte 6 and 7 (swapped because of endianity)
	sprintf(buff8, "%u;", (*((uint8_t *)obj_in + 6)<<8) | *((uint8_t *)obj_in + 7));
	strcat(obj_out, buff8);

	// class version last byte, usually 0
	sprintf(buff8, "%d", *((char *)obj_in + 8));
	strcat(obj_out, buff8);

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

