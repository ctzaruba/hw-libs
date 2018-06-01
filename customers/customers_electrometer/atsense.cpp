#include "atsense.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"


REGISTER_DEBUG(ATSENSE);

SPI * 			spi;
DigitalOut * 	cs;
InterruptIn * 	irq;

Thread *		thread;


Atsense::Atsense(void){

	thread = new Thread();
	cs = new DigitalOut(Y18, 1);
	irq = new InterruptIn(Y19);
	Thread::wait(50);



	// Init SPI module
	spi = new SPI(Y16, Y17, Y15); 	// mosi, miso, sclk
	//spi = new SPI(Y22, Y24, Y26); 	// mosi, miso, sclk


	spi -> format(8,2);		// SPI mode 2 (https://en.wikipedia.org/wiki/Serial_Peripheral_Interface_Bus#Mode_numbers)
	spi -> frequency(8000000);

	// Init clock from IODA
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct;
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_PLLI2S|RCC_PERIPHCLK_I2S;
	PeriphClkInitStruct.PLLI2S.PLLI2SN = 114;
	PeriphClkInitStruct.PLLI2S.PLLI2SR = 7;

	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK){
		__ERROR("Clock set failed.\n");
	}

	// I2S = (114MHz/7)/4 = 4.071429MHz
	HAL_RCC_MCOConfig(RCC_MCO2, RCC_MCO2SOURCE_PLLI2SCLK, RCC_MCODIV_4);
}

void Atsense::irq_function(void){
	thread->signal_set(0x01);

}

void Atsense::thread_function(void){
	while(1){

		thread->signal_wait(0x01, osWaitForever);
		status();
	}

}

void Atsense::init(void){
	thread->set_priority(osPriorityRealtime);
	thread->start(this, &Atsense::thread_function);

	irq->fall(this, &Atsense::irq_function);
	/*irq->mode(PullUp);
	irq->enable_irq();*/


	// Step 4
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SOFT_NRESET);
	spi->write(0x01);
	cs->write(1);
	__ERROR("Step 4 finished\n");
	Thread::wait(50);


	// Step 5
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ANA_CTRL);
	spi->write(0x04);
	cs->write(1);
	__ERROR("Step 5 finished\n");
	Thread::wait(50);



	// Step 6
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ANA_CTRL);
	spi->write(0x05);
	cs->write(1);
	__ERROR("Step 6 finished\n");
	Thread::wait(50);


	// Step 7
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ANA_CTRL);
	spi->write(0x07);
	cs->write(1);
	__ERROR("Step 7 finished\n");
	Thread::wait(200);	// minimum 100ms

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ATCFG);
	spi->write(0x03);
	cs->write(1);
	__ERROR("Step 7.5 finished\n");
	Thread::wait(50);


	// Step 8
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ITCR);
	spi->write(0x04);	//0x07);
	cs->write(1);
	__ERROR("Step 8 finished\n");
	Thread::wait(50);

	// Step 9
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_ITOUTCR);
	spi->write(0x04);	//0x07);
	cs->write(1);
	__ERROR("Step 9 finished\n");
	Thread::wait(50);

	// Step 10
	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDI0);
	spi->write(0x21);
	cs->write(1);
	__ERROR("Step 10 finished\n");
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDI1);
	spi->write(0x11);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV1);
	spi->write(0x01);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE +  ATSESE_SDI2);
	spi->write(0x11);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV2);
	spi->write(0x01);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDI3);
	spi->write( 0x11);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV3);
	spi->write( 0x01);
	cs->write(1);
	Thread::wait(10);

	status();
}


void Atsense::read_chip(uint32_t * current, uint32_t * voltage){

	/*int buff[8];

	cs->write(0);
	spi->write(ATSESE_READ + ATSESE_ADCI3_TAG);
	for (int i = 0; i < 4; i++) {
		buff[i] = spi->write(0);
	}
	cs->write(1);

	__ERROR("Values: ");
	for (int i = 0; i < 4; i++) {
		__ERROR("0x%02X, ", buff[i]);
	}

	uint32_t val = buff[3] + (buff[2] << 8) + (buff[1] << 16);
	__ERROR(":   %d/0x%08X\n ", val, buff[3] + (buff[2] << 8) + (buff[1] << 16));*/

#define ATSESE_READ_LEN 	((uint8_t) 24)

	int buff[ATSESE_READ_LEN];


	// Read out all voltage and current data (all channels)
	cs->write(0);
	spi->write(ATSESE_READ + ATSESE_ADCI1_TAG);
	for (int i = 0; i < ATSESE_READ_LEN; i++) {
		buff[i] = spi->write(0);
	}
	cs->write(1);

	__ERROR("Values: \n");
	for (int i = 0; i < ATSESE_READ_LEN; i++) {
		__ERROR("0x%02X, ", buff[i]);

		if((i % 8) == 7){
			__ERROR("\n");
		}
	}
	__ERROR("\n");

	// Recalculate current and voltage
	for (uint8_t i = 0; i < 3; i++) {
		current[i] = buff[8 * i + 3] + (buff[8 * i + 2] << 8) + (buff[8 * i + 1] << 16);
		voltage[i] = buff[8 * i + 7] + (buff[8 * i + 6] << 8) + (buff[8 * i + 5] << 16);

		__ERROR("Current 0x%08X, voltage 0x%08X\n", current[i], voltage[i]);
	}
	__ERROR("\n");
}


void Atsense::recalc(uint32_t * current_in, uint32_t * voltage_in, float * current_out, float * voltage_out){

	for (uint8_t i = 0; i < 3; i++) {

		current_out[i] = (double)16 - (((double)16)/((double)(256*256*256))) * ((double)current_in[i]);
		voltage_out[i] = (double)325 - (((double)325)/((double)(256*256*256))) * ((double)current_in[i]);

		__ERROR("Current %6.4f, voltage %6.2f\n", current_out[i], voltage_out[i]);
	}

}

void Atsense::status(void){
	static uint8_t ITOUTCR, ITCR, ITSR ;

	//cs->write(0);
	//spi->write(ATSESE_READ + ATSESE_ITOUTCR);
	//ITOUTCR = spi->write(0);
	//cs->write(1);
	//Thread::wait(1);

	//cs->write(0);
	//spi->write(ATSESE_READ + ATSESE_ITCR);
	//ITCR = spi->write(0);
	//cs->write(1);
	//Thread::wait(1);

	cs->write(0);
	spi->write(ATSESE_READ + ATSESE_ITSR);
	ITSR = spi->write(0);
	cs->write(1);

	//__ERROR("ITOUTCR: 0x%02X, ITCR: 0x%02X, Status ITSR: 0x%02X\n", ITOUTCR, ITCR, ITSR);

	//__ERROR("E\n");
}




