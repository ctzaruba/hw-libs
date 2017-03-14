/*
 * em_functions.cpp
 *
 *  Created on: 14. 3. 2017
 *      Author: Viktor
 */

#include "em_functions.h"
#include "ByzanceCore.h"
#include "Sender.h"



// ######################################################
// ###### Yoda
// ######################################################
#if defined(TARGET_BYZANCE_YODAG2)

DigitalOut 			*em_dir;
Serial				em_pc(X11, X09); 	// tx, rx

unsigned char 		isr_buffer[256];
int32_t				isr_time;
uint32_t			isr_cntr;
Timer				isr_timer;
uint32_t			main_cntr;


void em_init(void){
	em_dir = new DigitalOut(X13, RS485_RX);  	// Pin Rx/Tx pro rs485
	em_pc.baud(115200);
	em_pc.attach(&em_isr, Serial::RxIrq);

	main_cntr = 0;
	isr_cntr = 0;
	isr_timer.start();
}



uint8_t em_rs485_send(uint8_t * data, uint16_t data_len) {
	em_dir->write(RS485_TX);

	for (uint16_t i = 0; i < data_len; i++){
		em_pc.putc((int)data[i]);
		while(em_pc.writeable() == 0){};
	}
	wait_us(150);
	em_dir->write(RS485_RX);
	return 0;
}
#endif






// ######################################################
// ###### Device
// ######################################################
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
DigitalOut 			*em_dir;
Serial				em_pc(X11, X09); 	// tx, rx

unsigned char 		isr_buffer[256];
int32_t				isr_time;
uint32_t			isr_cntr;
Timer				isr_timer;
uint32_t			main_cntr;



void em_init(void){
	em_dir = new DigitalOut(X13, RS485_RX);  	// Pin Rx/Tx pro rs485
	em_pc.baud(115200);
	em_pc.attach(&em_isr, Serial::RxIrq);

	main_cntr = 0;
	isr_cntr = 0;
	isr_timer.start();
}



uint8_t em_rs485_send(uint8_t * data, uint16_t data_len) {
	em_dir->write(RS485_TX);

	for (uint16_t i = 0; i < data_len; i++){
		em_pc.putc((int)data[i]);
		while(em_pc.writeable() == 0){};
	}
	wait_us(150);
	em_dir->write(RS485_RX);
	return 0;
}
#endif



void em_prepare_to_rs485(message_struct * msg){
	/* BYZANCE_EM_INFO("Msg topic: %s\n", msg.topic.c_str());
	for(uint32_t i = 0; i < msg.topic.length(); i++){
		BYZANCE_EM_INFO("%02X ", msg.topic.c_str()[i]);
	}
	BYZANCE_EM_INFO("\n");

	BYZANCE_EM_INFO("Msg payload: %s\n", msg.payload.c_str());
	for(uint32_t i = 0; i < msg.payload.length(); i++){
		BYZANCE_EM_INFO("%02X ", msg.payload.c_str()[i]);
	}
	BYZANCE_EM_INFO("\n");

	BYZANCE_EM_INFO("Msg payload 2: %s\n", &(msg.payload.c_str()[5])); */

	unsigned char decoded_buffer[256];
	size_t decoded_size = 0;
	uint32_t output_buffer_len = 0;

	if(mbedtls_base64_decode(decoded_buffer, 256, &decoded_size, (const unsigned char *)&(msg->payload.c_str()[5]), msg->payload.length() - 6) == 0){
		/*BYZANCE_EM_INFO("Msg payload 3: %s\n", decoded_buffer);
		for(uint32_t i = 0; i < msg->payload.length(); i++){
			BYZANCE_EM_INFO("%02X ", decoded_buffer[i]);
		}
		BYZANCE_EM_INFO("\n");*/

		decoded_buffer[decoded_size] = 0;
		msg->topic.assign((char *) decoded_buffer, decoded_size);
		BYZANCE_EM_INFO("Decoded msg payload: %s (len=%d)\n", decoded_buffer, decoded_size);
	}
	BYZANCE_EM_INFO("decoded_size=%d\n", decoded_size);
}



void em_send_to_sender(unsigned char * data, uint32_t data_len){
	unsigned char encoded_buffer[256];
	size_t encoded_size = 0;
	static message_struct temp_msg;



	if(mbedtls_base64_encode(encoded_buffer, 256, &encoded_size, data, (size_t) data_len) == 0){
		BYZANCE_EM_INFO((char *)data);
		//message_out_counter((STRING)encoded_buffer);

		temp_msg.topic.assign("Z Yody na Device");
		temp_msg.payload.assign((char *) data, data_len);

		ByzanceCore::_sender->send_msg(&temp_msg);
	}else{
		BYZANCE_EM_ERROR("Yoda: Error: mbedtls_base64_encode failed\n");
	}
}

void em_send_to_sender(void){
	em_send_to_sender(isr_buffer, isr_cntr);
}




void em_isr(void){
	isr_time = 0;
	isr_buffer[isr_cntr] = em_pc.getc();
	isr_cntr++;
}


uint8_t em_main_loop(void){
	main_cntr++;
	isr_time = isr_timer.read_ms();


	if((main_cntr % 100) == 99){
		//sprintf((char *)input_buffer, "Novinka %d (%d).\n", i, (uint32_t) isr_cntr);

		// Po urcite doby klidu na seriovce, odeslu nabufferovana data.
		if(isr_time > 50){
			//pc.printf("Pokusim se vytzvednout data.\n");

			// Je tam co odesilat?
			if(isr_cntr > 0) {
				BYZANCE_EM_INFO("volam em_device_send_to_sender (%s, %d)\n", isr_buffer, isr_cntr);

				//em_device_send_to_sender(input_buffer,  strlen((char *)input_buffer));
				//em_device_send_to_sender(isr_buffer,  isr_cntr);

				isr_cntr = 0;
				return 1;	// todo
			}
		}
	}
	return 0;
}














