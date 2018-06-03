#include "atsense.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"


REGISTER_DEBUG(ATSENSE);

SPI * 			spi;
DigitalOut * 	cs;
InterruptIn * 	irq;

Thread *		thread;

int32_t 		buff_rx_raw[ATSESE_BUFF_SIZE];
int32_t 		buff_rx_results[ATSESE_BUFF_SIZE];
float 			buff_rx_float[ATSESE_BUFF_SIZE];
uint32_t		samples_cnt;

float			power_cntr[ATSESE_PHASES], power_public[ATSESE_PHASES];

Callback<void(float * power, uint8_t len)>	callback_results;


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



void Atsense::init(void){
	thread->set_priority(osPriorityRealtime);
	thread->start(this, &Atsense::thread_function);

	irq->fall(this, &Atsense::irq_function);
	/*irq->mode(PullUp);
	irq->enable_irq();*/

	samples_cnt = 0;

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
	spi->write(0x31);
	cs->write(1);
	__ERROR("Step 10 finished\n");
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDI1);
	spi->write(0x31);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV1);
	spi->write(0x01);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE +  ATSESE_SDI2);
	spi->write(0x31);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV2);
	spi->write(0x01);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDI3);
	spi->write(0x31);
	cs->write(1);
	Thread::wait(10);

	cs->write(0);
	spi->write(ATSESE_WRITE + ATSESE_SDV3);
	spi->write( 0x01);
	cs->write(1);
	Thread::wait(10);

	status();
}


void Atsense::irq_function(void){
	thread->signal_set(0x01);

}

void Atsense::thread_function(void){
	uint8_t 	buff[ATSESE_READ_LEN + 1];	// +1 because first byte is command


	while(1){
		thread->signal_wait(0x01, osWaitForever);
		//status();
		read_chip(buff);
	}
}


void Atsense::read_chip(uint8_t * buff_rx){
	static const char buff_tx[1] = {ATSESE_READ + ATSESE_ADCI1_TAG + 8 * ATSENSE_PHASE_OFFSET};
	static int32_t val;

	cs->write(0);
	spi->write(buff_tx, 1, (char *)buff_rx, ATSESE_READ_LEN + 1);

	// Join all bytes together (3x 8b to 32b number)
	// + 1 because first byte contains command
	for (uint8_t i = 0; i < ATSESE_BUFF_SIZE; i++) {
		// Znamenko - zaporna cisla (novy)
		if((buff_rx[4 * i + 1 + 1] & 0b10000000) != 0){
			val = buff_rx[4 * i + 3 + 1] + (buff_rx[4 * i + 2 + 1] << 8) + (buff_rx[4 * i + 1 + 1] << 16) + (0xFF << 24);
		} else{
			val = buff_rx[4 * i + 3 + 1] + (buff_rx[4 * i + 2 + 1] << 8) + (buff_rx[4 * i + 1 + 1] << 16);
		}

		// Komepenzace offsetu
		switch(i){
			case 0:
				val = val + 19878;		// Current offset channel 1
				break;
			case 1:
				val = val + 36112;		// Volatage offset channel 1
				break;
			case 2:
				val = val + 12740;		// Current offset channel 2
				break;
			case 3:
				val = val + 0;		// Volatage offset channel 2
				break;
			case 4:
				val = val + 15800;		// Current offset channel 3
				break;
			case 5:
				val = val + 0;		// Volatage offset channel 3
				break;

			default:
				__ERROR("Missing offset calibration\n");
		}
        buff_rx_raw[i] = val;

        // Calculate current and voltage
		recalc(buff_rx_raw, buff_rx_float);

		// Calculate power
		calculate_power(buff_rx_float, power_public);

		//__ERROR("%02X%02X%02X-0x%08X: %6d    ", buff_rx[4 * i + 1 + 1] , buff_rx[4 * i + 2 + 1], buff_rx[4 * i + 3 + 1], val, val);
		//__ERROR("0x%06X: %6d   ", val, val);
		//	__ERROR("%6d   ", val);
		//Thread::wait(10);
	}
	//__ERROR("\n");
	cs->write(1);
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


/**
 * Amplitude 230V = 5653872 (decinal) value from the ADC
 */
void Atsense::recalc(int32_t * buffer_in, float * buffer_out){

	for (uint8_t i = 0; i < ATSESE_PHASES; i++) {
		// Current
		//buffer_out[i] = (((double)20)/((double)(256*256*128))) * ((double)buffer_in[i]);
		buffer_out[i] = ((double)buffer_in[i]/((double)(256*256*128))) * ((double)16);

		// Voltage
		buffer_out[i + 1] = (((double)buffer_in[i + 1])/((double)5653872)*((double) 325));


		//__ERROR("%6.4f   %6.2f\n", buffer_out[i], buffer_out[i + 1]);
	}


	/*for (uint8_t i = 0; i < 3; i++) {
		current_out[i] = (double)16 - (((double)16)/((double)(256*256*256))) * ((double)current_in[i]);
		voltage_out[i] = (double)325 - (((double)325)/((double)(256*256*256))) * ((double)current_in[i]);
		__ERROR("Current %6.4f, voltage %6.2f\n", current_out[i], voltage_out[i]);
	}*/
}



void Atsense::calculate_power(float * buffer_it, float * power_out){
	static uint32_t sample_cntr = 0;

	// Accumulate values
	for (uint8_t i = 0; i < ATSESE_PHASES; i++) {
		power_cntr[i] += abs((buffer_it[i] * buffer_it[i + 1]));	// current * voltage
	}
	sample_cntr++;

	// Publish values
	if(sample_cntr >= ATSENSE_PUBLISH_PERIOD){
		sample_cntr = 0;

		//__ERROR("Power: ");
		for (uint8_t i = 0; i < ATSESE_PHASES; i++) {
			power_out[i] = power_cntr[i]/ATSENSE_PUBLISH_PERIOD;
			power_cntr[i] = 0;

			// Hack na potlaceni offsetu
			if(power_out[i] < 5.0){
				power_out[i] = 0;
			}
			//__ERROR("%4.1fW,  ", power_out[i]);
		}
		//__ERROR("\n\n");

		if(callback_results){
			callback_results.call(power_out, ATSESE_PHASES);
		}
	}
}


void Atsense::read_chip_obsolete(uint32_t * current, uint32_t * voltage){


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
		//current[i] = buff[8 * i + 3] + (buff[8 * i + 2] << 8) + (buff[8 * i + 1] << 16);
		//voltage[i] = buff[8 * i + 7] + (buff[8 * i + 6] << 8) + (buff[8 * i + 5] << 16);

		__ERROR("Current 0x%08X, voltage 0x%08X\n", current[i], voltage[i]);
	}
	__ERROR("\n");
}



void Atsense::attach_results(void (*function)(float * power, uint8_t len)) {
	callback_results = callback(function);
}




