#include "mbed.h"
#include "byzance.h"
#include "em_functions.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx


/*unsigned char 		isr_buffer[256];
int32_t				isr_time;
uint32_t			isr_cntr;
Timer				isr_timer;*/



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
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

    pc.baud(921600);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Build ID = %s\n", get_byzance_build_id());
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());
}




/*
 * Zaregistruju si message výstupy.
 * (to, co mi přijde z Blocka Z desky)
 * Budou vidět v Blocku.
 */
MESSAGE_OUTPUT(message_out_counter, STRING);

/*
void em_device_send_to_sender(unsigned char * data, uint32_t data_len){
	unsigned char encoded_buffer[256];
	size_t encoded_size = 0;
	static message_struct temp_msg;

	if(mbedtls_base64_encode(encoded_buffer, 256, &encoded_size, data, (size_t) data_len) == 0){
		pc.printf((char *)data);
		message_out_counter((STRING)encoded_buffer);

		temp_msg.topic.assign("Z Yody na Device");
		temp_msg.payload.assign((char *) data, data_len);

		ByzanceCore::_sender->send_msg(&temp_msg);
	}else{
		pc.printf("Yoda: Error: mbedtls_base64_encode failed\n");
	}
}

/*void em_isr(void){
	isr_time = 0;
	isr_buffer[isr_cntr] = pc.getc();
	isr_cntr++;
}*/





int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argc); BYZANCE_UNUSED_ARG(argv);

	user_init();
    Byzance::init();
    Byzance::connect();
    print_reset();

    em_init();



    for (int var = 0; var < 10; ++var) {
    	em_rs485_send((uint8_t *) "Pokus z Yody.", strlen("Pokus z Yody."));
    	pc.printf("var=%d\n", var);
    	Thread::wait(100);
	}


	string pom;
	pom = "dd";


    // Main loop
	while(true){
		// ######################################################
		// ###### Vezmu data z ze vstupu Yody a poslu do Senderu
		// ######################################################
		if(em_main_loop() == 1){
			em_send_to_sender();
		}
		Thread::wait(1);
    }
}

