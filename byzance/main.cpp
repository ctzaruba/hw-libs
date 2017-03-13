#include "mbed.h"
#include "byzance.h"
#include "base64.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Serial		pc2(X11, X09); // tx, rx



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
*  Callback, který bude vyvolán po stisku externího tlačítka DOWN.
* Tento callback si registruju v uživatelském kódu.
*/
void button_down_fall_callback(){
	pc.printf((const char*)"Button DOWN clicked.\n");
}





int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argc); BYZANCE_UNUSED_ARG(argv);

	user_init();
    Byzance::init();
    Byzance::connect();
    print_reset();

string pom;
pom = "dd";

    pc2.baud(921600);
    uint32_t i = 0;

    // Main loop
	while(true){
		unsigned char input_buffer[128];
		unsigned char encoded_buffer[256];
		size_t encoded_size = 0;
		uint32_t input_buffer_len = 0;

		sprintf((char *)input_buffer, "Novinka %d.\n", i++);
		input_buffer_len = strlen((char *)input_buffer);

		if(mbedtls_base64_encode(encoded_buffer, 256, &encoded_size, input_buffer, input_buffer_len) == 0){
			pc2.printf((char *)input_buffer);
		}


		//message_out_counter((STRING)encoded_buffer);
		Thread::wait(1000);
    }
}

