#ifdef pepa

#include "mbed.h"

DigitalOut led1(LED_GRN);
DigitalOut led2(LED_SYS);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void callback() {
    // Note: you need to actually read from the serial to clear the RX interrupt
	printf("%c", pc.getc());
    led2 = !led2;
}

int main() {
	pc.baud(115200);
    pc.attach(&callback, Serial::RxIrq);

    pc.printf("hello\n");

    while (1) {
        led1 = !led1;
        wait(0.5);
    }
}


#else
/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */
#include "mbed.h"
#include "byzance.h"
#include "base64.h"


Serial 		pc(SERIAL_TX, SERIAL_RX); // tx, rx

unsigned char 	isr_buffer[128];
int32_t			isr_time;
uint32_t		isr_cntr;
Timer			isr_timer;
char		pom_char;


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
	/*ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);*/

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



void em_public_data(unsigned char * data, uint32_t data_len){
	unsigned char encoded_buffer[256];
	size_t encoded_size = 0;

	if(mbedtls_base64_encode(encoded_buffer, 256, &encoded_size, data, (size_t) data_len) == 0){
		pc.printf((char *)data);
		message_out_counter((STRING)encoded_buffer);
	}else{
		pc.printf("Error: mbedtls_base64_encode failed\n");
	}
}

void em_isr(void){

	//pc.printf("Q");
	isr_time = 0;
	//pom_char = pc.getc();
	isr_buffer[isr_cntr] = pc.getc();
	isr_cntr++;
}



int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);

	user_init();
    Byzance::init();
    Byzance::connect();
    print_reset();

    uint32_t i = 0;
    unsigned char input_buffer[128];

    isr_cntr = 0;
    isr_timer.start();

    pc.attach(&em_isr, Serial::RxIrq);
    char znak;


    // Main loop
	while(true){
		if((i % 100) == 99){
			//sprintf((char *)input_buffer, "Novinka %d (%d).\n", i, (uint32_t) isr_cntr);

			if(isr_time > 50){
				//pc.printf("Pokusim se vytzvednout data.\n");

				if(isr_cntr > 0) {
					pc.printf("volam em_public_data (%s, %d)\n", isr_buffer, isr_cntr);

					//em_public_data(input_buffer,  strlen((char *)input_buffer));
					em_public_data(isr_buffer,  isr_cntr);
					isr_cntr = 0;
				}
			}
		}

		i++;


		isr_time = isr_timer.read_ms();
		Thread::wait(1);
    }
}
#endif





