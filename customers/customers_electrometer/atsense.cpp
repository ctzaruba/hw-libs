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

	/*
	 * MCU STM32F438IIH* runs on 168 MHz
	 * SPI6 is on APB2 bus, which runs on SYSCLK/2 -> 84 MHz
	 * Maximum for SPI6 is APB2/2 -> 42 MHz, other frequencies are divided by 2
	 * 21 MHz, 10.5 MHz, 5.25 Mhz etc.
	 * maximum for ATSENSE chip is 8MHz -> MCU should be set to 5 250 000 MHz
	 * setting to 8Mhz will round off frequency to 5.25 Mhz
	 */
	spi -> frequency(5250000);

	/*
	 * NOTE
	 * for ISR called on 16kHz, one period is 62.5us
	 * one write @5.25 MHz takes 9bytes * 8bits á 190ns = 14us
	 * so quarter of CPU time takes just communication with ATSENSE chip
	 * with overhead it can be almost one-third of CPU time
	 */

	/*
	 * generate converter sampling rate
	 */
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
	thread->set_priority(osPriorityNormal);
	thread->start(this, &Atsense::thread_function);

	irq->fall(this, &Atsense::irq_function);
	/*irq->mode(PullUp);
	irq->enable_irq();*/

	samples_cnt = 0;

	// Step 4 - Release the internal reset
	write_cmd(ATSESE_SOFT_NRESET, 0x01);
	__ERROR("Step 4 finished\n");
	Thread::wait(50);

	// Step 5 - If used, start the VDDA regulator
	write_cmd(ATSESE_ANA_CTRL, 0x04);
	__ERROR("Step 5 finished\n");
	Thread::wait(50);

	// Step 6 - Start the analog BIAS generator
	write_cmd(ATSESE_ANA_CTRL, 0x05);
	__ERROR("Step 6 finished\n");
	Thread::wait(50);


	// Step 7 - If used, start the voltage reference
	write_cmd(ATSESE_ANA_CTRL, 0x07);
	__ERROR("Step 7 finished\n");
	Thread::wait(200);	// minimum 100ms

	// step 7.5
	// MSB_MODE = 0 (32 bit mode)
	// OSR64 -> interrupt with frequency 16kHz
	write_cmd(ATSESE_ATCFG, 0x03);
	__ERROR("Step 7.5 finished\n");
	Thread::wait(50);

	// Step 8 - Enable the interrupts
	write_cmd(ATSESE_ITCR, 0x04);
	__ERROR("Step 8 finished\n");
	Thread::wait(50);

	// Step 9 - Enable the output interrupt line
	write_cmd(ATSESE_ITOUTCR, 0x04);
	__ERROR("Step 9 finished\n");
	Thread::wait(50);

	// Step 10

	/*
	// not used in this design
	// channel I0 ON with gain x8
	write_cmd(ATSESE_SDI0, 0x31); //
	Thread::wait(10);
	*/
	//channel I1 ON with gain x8
	write_cmd(ATSESE_SDI1, 0x31);
	Thread::wait(10);

	//channel V1 ON
	write_cmd(ATSESE_SDV1, 0x01);
	Thread::wait(10);

	// channel I2 ON with gain x8
	write_cmd(ATSESE_SDI2, 0x31);
	Thread::wait(10);

	// channel V2 ON
	write_cmd(ATSESE_SDV2, 0x01);
	Thread::wait(10);

	// channel I3 ON with gain x8
	write_cmd(ATSESE_SDI3, 0x31);
	Thread::wait(10);

	// channel V3 ON
	write_cmd(ATSESE_SDV3, 0x01);
	Thread::wait(10);

	__ERROR("Step 10 finished\n");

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

		//Thread::wait(10);
	}
}


void Atsense::read_chip(uint8_t * buff_rx){

	int buff32[6];
	int swapped = 0;

	*cs = 0;
	// write request
	spi->write(ATSESE_READ + ATSESE_ADCI1_TAG);
	// read data
	spi->write(NULL, 0, (char*)buff32, 6*4);
	*cs = 1;


	for (uint8_t i = 0; i < 6; i++) {

		// swap endianity
		swapped = ((buff32[i]>>24)&0x000000ff) | // move byte 3 to byte 0
		          ((buff32[i]<< 8)&0x00ff0000) | // move byte 1 to byte 2
		          ((buff32[i]>> 8)&0x0000ff00) | // move byte 2 to byte 1
		          ((buff32[i]<<24)&0xff000000);  // byte 0 to byte 3

		/*
		 * highest bit is TAG register
		 * remove it by padding:
		 * - positive numbers with 0x00
		 * - negative numbers with 0xFF (two's complement)
		 */
		if(swapped&(1<<23)){
			swapped |= 0xFF000000;
		} else {
			swapped &= 0x00FFFFFF;
		}

		// remove offset
		buff32[i] = swapped - _offsets[i];

		__ERROR("result[%d] = %d\n", i, buff32[i]);

	}

	/*
		__ERROR("val[%d] = 0x%08X\n", i, val);
		//__ERROR("val[%d] = 0x%08X\n", i, buff32[i]);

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
	*/

	//__ERROR("\n");
	//*cs = 1;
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

void Atsense::write_cmd(uint8_t reg, uint8_t val){

	cs->write(0);
	spi->write(ATSESE_WRITE + reg);
	spi->write(val);
	cs->write(1);

}

void Atsense::attach_results(void (*function)(float * power, uint8_t len)) {
	callback_results = callback(function);
}




