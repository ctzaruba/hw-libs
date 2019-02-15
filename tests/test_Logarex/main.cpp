#include "byzance.h"
#include "Logarex.h"
#include "Logarex_cosem_objects.h"

void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

//Logarex electrometer(X06, X07, X05); // gateway pinset
Logarex electrometer(X11, X09, X12); // devkit pinset

bool search_required = true;

int rc = 0;

uint32_t tmp32 = 0;

cosem_obj request;

char		response[128];
uint32_t	len = 0;
uint8_t		type = 0;

int request_ok	= 0;
int request_err	= 0;

const cosem_obj cosem_obj_array[]{
	COSEM_1_0_00_02_00_000_DEVICE_FIRMWARE_VER,
	COSEM_1_0_94_49_00_001_POWER_ON_TIME,
	COSEM_1_0_94_49_00_002_PUBLIC_KEY,
	COSEM_1_0_94_49_00_009_MAXIMUM_FRAGMENT_SIZE_FOR_TLS,
	COSEM_1_0_94_49_01_005_DEVICE_CLASS,
	COSEM_1_0_96_01_00_255_SERVER_ID,
	COSEM_1_0_96_02_00_000_DEVICE_FIRMWARE_VERSION,
	COSEM_1_0_96_49_01_001_SENSOR_ID,
	COSEM_1_0_96_50_01_001_MANUFACTURER_IDENTIFICATION,
	COSEM_1_0_96_50_01_003_CRC_BAB_FW_PARAM,
	COSEM_1_0_96_90_02_001_CRC_BAB_FW,
	COSEM_1_0_96_90_02_002_CRC_MME_FW,
	COSEM_1_0_01_08_00_096_HISTORIC_CONSUMPTION_PA_001D,
	COSEM_1_0_01_08_00_097_HISTORIC_CONSUMPTION_PA_007D,
	COSEM_1_0_01_08_00_098_HISTORIC_CONSUMPTION_PA_030D,
	COSEM_1_0_01_08_00_099_HISTORIC_CONSUMPTION_PA_365D,
	COSEM_1_0_01_08_00_100_HISTORIC_VALUE_PA_SINCE_LAST_ZEROING,
	COSEM_1_0_14_07_00_255_FREQUENCY,
	COSEM_1_0_16_07_00_255_INSTANTANEOUS_ACTIVE_POWER,
	COSEM_1_0_31_07_00_255_CURRENT_L1,
	COSEM_1_0_32_07_00_255_VOLTAGE_L1,
	COSEM_1_0_51_07_00_255_CURRENT_L2,
	COSEM_1_0_52_07_00_255_VOLTAGE_L2,
	COSEM_1_0_71_07_00_255_CURRENT_L3,
	COSEM_1_0_72_07_00_255_VOLTAGE_L3,
	COSEM_1_0_81_07_01_255_PHASE_ANGLE_U2U1,
	COSEM_1_0_81_07_02_255_PHASE_ANGLE_U3U1,
	COSEM_1_0_81_07_04_255_PHASE_ANGLE_I1U1,
	COSEM_1_0_81_07_15_255_PHASE_ANGLE_I2U2,
	COSEM_1_0_81_07_26_255_PHASE_ANGLE_I3U3,
	COSEM_1_0_01_08_00_255_ORDER_TO_RETRIEVE_LAST_PA,
	COSEM_1_0_02_08_00_255_ORDER_TO_RETRIEVE_LAST_MA,
	COSEM_1_0_01_08_00_255_METER_READING_PA,
	COSEM_1_0_02_08_00_255_METER_READING_MA
};

const int cosem_obj_size = sizeof(cosem_obj_array) / sizeof(cosem_obj);

hdlc_obj	device_list[8];
uint32_t	device_counter;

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
	if(search_required){

		to_computer("searching device(s)...\n");

		rc = electrometer.search_device();
		if(rc<0){
			to_computer("device search error\n");
		} else {
			to_computer("device(s) found\n");
			search_required = false;

			Thread::wait(1000);
		}


	// device(s) present -> communicate
	} else {

		uint16_t tmpu16 = 0;
		uint32_t tmpu32 = 0;
		float	tmpf = 0.0;

		to_computer("Number of cosem objects = %d\n", cosem_obj_size);

		for(uint32_t j = 0; j<cosem_obj_size; j++){

			to_computer("**************************************************\n");
			to_computer("iteration = %d\n", j);
			to_computer("**************************************************\n");

			request = cosem_obj_array[j];
			rc = electrometer.send_request(0, &request, response, &len, &type);
			if(rc){
				to_computer("device request failed (error = %d)\n", rc);
				request_err++;
			} else {
				request_ok++;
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
					for(uint32_t i = 0; i<8; i++){
						to_computer("data[%d] = 0x%02X\n", i, response[i]);
						tmpf+=(float)(response[i])*(pow(2,i*8));
					}

					//tmpf /= 10000.0;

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

			ThisThread::sleep_for(100);
		}

		to_computer("request_ok = %d\n", request_ok);
		to_computer("request_err = %d\n", request_err);

		while(1){
			ThisThread::sleep_for(1);
		}

	}

	ThisThread::sleep_for(100);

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

