#include "byzance.h"
#include "Logarex.h"
#include "Logarex_cosem_objects.h"

void disconnected(uint8_t index);
void cosemhex2ascii(cosem_obj* obj_in, char* obj_out);
void response2ascii(char* data_in, uint8_t type, uint32_t divisor, char* data_out);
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

struct device_request {
	cosem_obj	cosem;
	uint32_t	divisor;
};

device_request request[4];

hdlc_errors device_errors;

char		response[128];
uint32_t	len = 0;
uint8_t		type = 0;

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

	request[0].cosem = COSEM_1_0_01_08_00_255_METER_READING_PA;
	request[0].divisor = 10000;
	request[1].cosem = COSEM_1_0_31_07_00_255_CURRENT_L1;
	request[1].divisor = 1000;
	request[2].cosem = COSEM_1_0_51_07_00_255_CURRENT_L2;
	request[2].divisor = 1000;
	request[3].cosem = COSEM_1_0_71_07_00_255_CURRENT_L3;
	request[3].divisor = 1000;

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

			cosemhex2ascii(&request[l].cosem, cos_object);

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

				rc = electrometer.send_request(j, &request[l].cosem, response, &len, &type);
				if(rc){


					sprintf(value_str, "error");

					/*
					 * send error report to blocko
					 */

					uint32_t failcounter = 0;

					electrometer.get_errors(j, &device_errors);
					electrometer.get_failcounter(j, &failcounter);

					to_computer("ERROR: server_id=%s\n", server_id);
					to_computer("ERROR: device_errors.tx=%d\n", device_errors.tx);
					to_computer("ERROR: device_errors.rx=%d\n", device_errors.rx);
					to_computer("ERROR: device_errors.parse=%d\n", device_errors.parse);
					to_computer("ERROR: failcounter=%d\n", failcounter);

					error_output(server_id, device_errors.tx, device_errors.rx, device_errors.parse, failcounter);

				} else {



					//to_computer("request successful; type = %d, len = %d\n", type, len);



					//to_computer("errors=%d\n", device_list[j].request_error);

					response2ascii(response, type, request[l].divisor, value_str);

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

void response2ascii(char* data_in, uint8_t type, uint32_t divisor, char* data_out){

	uint16_t	tmpu16;
	uint32_t	tmpu32;
	float		tmpf;

	switch(type){
		case SML_VALUE_BOOLEAN:
			break;
		case SML_VALUE_STRING:
			break;
		case SML_VALUE_UINT8:
			break;
		case SML_VALUE_UINT16:
			memcpy(&tmpu16, data_in, 2);
			//to_computer("result = %d\n", tmpu16);
			break;
		case SML_VALUE_UINT32:
			memcpy(&tmpu32, data_in, 4);

			/*
			to_computer("-------------------- RESULT --------------------\n");
			to_computer("result = %d\n", tmpu32);
			to_computer("-------------------- RESULT --------------------\n");
			*/
			break;

		case SML_VALUE_UINT64:

			tmpf = 0.0;

			// convert uint64 to float
			for(uint32_t i = 0; i<8; i++){
				tmpf+=(float)(data_in[i])*(pow(2,i*8));
			}


			tmpf /= (float)divisor;


			sprintf(data_out, "%.7f", tmpf);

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

