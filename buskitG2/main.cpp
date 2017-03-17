/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */
#include "mbed.h"
#include "byzance.h"
#include "base64.h"
#include "em_functions.h"


Serial 				pc(SERIAL_TX, SERIAL_RX); // tx, rx



void print_reset(void){
	char reset[20];
    Byzance::_wd->caused_reset(reset);
    pc.printf("Reset caused by: %s\n", reset);
}


void print_stack(void){
	pc.printf("********************************************\n");
	pc.printf("stack size = %d\n", Byzance::get_stack_size());
	pc.printf("free stack = %d\n", Byzance::get_free_stack());
	pc.printf("used stack = %d\n", Byzance::get_used_stack());
	pc.printf("max stack  = %d\n", Byzance::get_max_stack());
	pc.printf("********************************************\n");
}


void user_init(void){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

    pc.baud(115200);

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", get_byzance_build_id());
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    // verze specifické knihovny podle typu targetu
    //pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());
}



/*
 * Zaregistruju si message výstupy.
 * (to, co mi přijde z Blocka Z desky)
 * Budou vidět v Blocku.
 */
MESSAGE_OUTPUT(message_out_counter, STRING);




int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);

	user_init();
    Byzance::init();
    Byzance::connect();
    print_reset();


    em_init();

    // Main loop
	while(true){
		// ######################################################
		// ###### Vezmu data z elektromeru a poslu je na Yodu
		// ######################################################
		if(em_main_loop() == 1){
			em_send_to_sender();
		}
		Thread::wait(1);
    }
}

