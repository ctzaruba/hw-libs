#include "atsense.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"

REGISTER_DEBUG(ATSENSE);

SPI * 			spi;
DigitalOut * 	cs;
InterruptIn * 	irq;
InterruptIn*	btn;

Thread *		_thread;

float	Atsense::_tot_power[3];

const double pi = 3.14159265358979323846;

DigitalOut * 	test1;

Atsense::Atsense(void){

	_spi_done_callback = callback(this, &Atsense::transfer_done);

	_buff32 = new int[ATSENSE_BUFF_SIZE];
	//_buff32 = (char*)malloc(ATSENSE_READ_LEN);

	_thread = new Thread(osPriorityNormal, 1536, NULL, "ATSENSE");
	cs = new DigitalOut(Y18, 1);

	irq = new InterruptIn(Y19);

	test1 = new DigitalOut(X01);

	//btn = new InterruptIn(USR);

	// Init SPI module
	spi = new SPI(Y16, Y17, Y15); 	// mosi, miso, sclk

	spi -> format(8, 2);		// SPI mode 2 (https://en.wikipedia.org/wiki/Serial_Peripheral_Interface_Bus#Mode_numbers)

	int rc = 0;

	/*
	 * MCU STM32F438IIH* runs on 168 MHz
	 * SPI6 is on APB2 bus, which runs on SYSCLK/2 -> 84 MHz
	 * Maximum for SPI6 is APB2/2 -> 42 MHz, other lower frequencies are always divided by 2
	 * 21 MHz, 10.5 MHz, 5.25 Mhz etc.
	 * recommended maximum for ATSENSE chip is 10MHz -> MCU should be set to 5 250 000 MHz
	 * setting to 8Mhz will round off frequency to 5.25 Mhz
	 */
	//spi -> frequency(5250000);
	spi -> frequency(10500000);

	/*
	 * NOTE
	 * for ISR called on 16kHz, one period is 62.5us
	 * read of one   phase  @5.25 MHz takes 1 +  8bytes * 8bits á 190ns = 14us + overhead
	 * read of three phases @5.25 MHz takes 1 + 24bytes * 8bits á 190ns = 38us + overhead
	 * so quarter of CPU time takes just communication with ATSENSE chip
	 * with overhead it can be almost one-third of CPU time
	 */

	/*
	 * Generate MCLK approx 4.096MHz from RCC_MCO2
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

	// 4.071429MHz/(64*4) = 15 904 Hz

	_transaction_busy = 0;

}


void Atsense::init(float* offsets, uint8_t phases){

	// set initial values
	for(uint8_t i = 0; i<phases; i++) {
		_tot_power[i] += offsets[i];
		__ERROR("offset[i] = %f\n", i, offsets[i]);
	}

	_thread->start(callback(this, &Atsense::thread_function));

	// Step 4 - Release the internal reset
	write_cmd(ATSENSE_SOFT_NRESET, ATSENSE_SOFT_NRESET_RELEASE);
	__ERROR("Step 4 finished\n");
	ThisThread::sleep_for(50);

	// Step 5 - If used, start the VDDA regulator
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON);
	__ERROR("Step 5 finished\n");
	ThisThread::sleep_for(50);

	// Step 6 - Start the analog BIAS generator
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON | ATSENSE_ANA_CTRL_ONBIAS_ON);
	__ERROR("Step 6 finished\n");
	ThisThread::sleep_for(50);


	// Step 7 - If used, start the voltage reference
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON | ATSENSE_ANA_CTRL_ONREF_ON | ATSENSE_ANA_CTRL_ONBIAS_ON);
	__ERROR("Step 7 finished\n");
	ThisThread::sleep_for(200);	// minimum 100ms

	// step 7.5
	write_cmd(ATSENSE_ATCFG, ATSENSE_ATCFG_MSB_32 | ATSENSE_ATCFG_OSR_64);
	__ERROR("Step 7.5 finished\n");
	ThisThread::sleep_for(50);

	// Step 8 - Enable the interrupts
	write_cmd(ATSENSE_ITCR, ATSENSE_ITCR_ADC_RDY_EN_ON);
	__ERROR("Step 8 finished\n");
	//ThisThread::sleep_for(50);

	// Step 9 - Enable the output interrupt line
	write_cmd(ATSENSE_ITOUTCR, ATSENSE_ITOUTCR_ADC_RDY_OUT_ON);
	__ERROR("Step 9 finished\n");
	//ThisThread::sleep_for(50);

	// Step 10

	/*
	// not used in this design
	// channel I0 ON with gain x8
	write_cmd(ATSENSE_SDI0, 0x31);
	ThisThread::sleep_for(10);
	*/

	//channel I1 ON with gain x8
	write_cmd(ATSENSE_SDI1, ATSENSE_SDI1_ADC_GAINX8 | ATSENSE_SDI1_ONADC_ON);
	ThisThread::sleep_for(10);

	//channel V1 ON
	write_cmd(ATSENSE_SDV1, ATSENSE_SDV1_ONADC_ON);
	ThisThread::sleep_for(10);

#if !SINGLE_PHASE
	// channel I2 ON with gain x8
	write_cmd(ATSENSE_SDI2, ATSENSE_SDI2_ADC_GAINX8 | ATSENSE_SDI2_ONADC_ON);
	ThisThread::sleep_for(10);

	// channel V2 ON
	write_cmd(ATSENSE_SDV2, ATSENSE_SDV2_ONADC_ON);
	ThisThread::sleep_for(10);

	// channel I3 ON with gain x8
	write_cmd(ATSENSE_SDI3, ATSENSE_SDI3_ADC_GAINX8 | ATSENSE_SDI3_ONADC_ON);
	ThisThread::sleep_for(10);

	// channel V3 ON
	write_cmd(ATSENSE_SDV3, ATSENSE_SDV3_ONADC_ON);
	ThisThread::sleep_for(10);
#endif

	__ERROR("Step 10 finished\n");

	// read status
	char reg;

	read_data(ATSENSE_ITSR, &reg, 1);
	__ERROR("ITSR = 0x%08X\n", reg);

	read_data(ATSENSE_ATSR, &reg, 1);
	__ERROR("ATSR = 0x%08X\n", reg);


	irq->fall(callback(this, &Atsense::read_chip));
	irq->mode(PullUp);

	// if ITOUT is low after initialisation
	// some data are not read yet
	if(irq->read() == 0){
		__ERROR("ITOUT DOWN, some data are not read yet\n");
		read_chip();
	} else {
		__ERROR("ITOUT HIGH, nothing to do\n");
	}

	//btn->fall(callback(this, &Atsense::read_chip));

}

void Atsense::get_results(results_t *results){

	if(_lock.lock()!=osOK){\
		__ERROR("mutex lock error\n");\
		return;
	}

	/*
	for(uint32_t i = 0; i<3; i++){
		results->current_power[i] = (float)i*10.0;
	}
	*/

	// copy internal results outside
	memcpy(results, &public_results, sizeof(results_t));

	_lock.unlock();

}

void Atsense::thread_function(void){
	Timer t;


	t.start();

	while(1){

		// some error occured -> stop all
		// todo: try to solve error
		if(chyba!=0){
			__ERROR("***********************************\n");
			__ERROR("Chyba = %d\n", chyba);
			__ERROR("***********************************\n");

			while(1);

		}

#define NECHCI 1
#if NECHCI
        osEvent evt = _mail_box.get();
        if (evt.status == osEventMail) {

        	// copy data from internal variable to ext. variable
    		if(_lock.lock()!=osOK){\
    			__ERROR("mutex lock error\n");\
    			continue;
    		}

        	partial_results_t *tmp = (partial_results_t*)evt.value.p;

        	phase_shift_t shift[3];

        	signal_type_t signal_type[3];

        	float frequency[3];

        	*test1 = 1;

        	/*
        	 * Once per second normalize and recalculate values
        	 */
        	for(uint8_t i = 0; i<ATSENSE_PHASES; i++){

				// divide by number of samples and sqrt
				tmp->rms[i].voltage = sqrt(tmp->rms[i].voltage/SAMPLE_FREQUENCY);
				tmp->rms[i].current = sqrt(tmp->rms[i].current/SAMPLE_FREQUENCY);

				// recalc power per second
				tmp->sec_power[i] /= (float)SAMPLE_FREQUENCY;

				_tot_power[i] += tmp->sec_power[i]/3600.0;

				/*
				 * Remove phase-shift offset
				 * Offset is created because zero-crossing is detected at the next sample
				 * There are about 318 samples in one period so 1 sample makes approx 1.13 degree phase-shift
				 */
				//shift_val[i] -= PHASE_SHIFT_PERIOD_OFFSET;

    			if((tmp->rms[i].current<CURRENT_THRESHOLD) && (tmp->rms[i].voltage<VOLTAGE_THRESHOLD)){

    				signal_type[i] = SIGNAL_TYPE_NONE;

    			// no zero crossings in signal -> DC current
    			} else if((tmp->zero_cross_cnt[i].voltage==0)&&(tmp->zero_cross_cnt[i].current==0)){

        			signal_type[i] = SIGNAL_TYPE_DC;

        		// current zero crossings are equal to voltage zero crossings (which is equal to frequency)
        		} else if(tmp->zero_cross_cnt[i].voltage==tmp->zero_cross_cnt[i].current){

            		signal_type[i] = SIGNAL_TYPE_AC;

    			// signal is probably some noise
        		} else {

            		signal_type[i] = SIGNAL_TYPE_NOISE;

        		}

    			if(signal_type[i] == SIGNAL_TYPE_AC){

					/*
					 * update frequency
					 */
            		frequency[i] = tmp->zero_cross_cnt[i].current;

            		/*
            		 * update phase-shift
            		 */
					shift[i].sec = (float)tmp->zero_cross_periods[i];

					// t = 1/f
					shift[i].sec /= 15904.0;

					// 50 Hz
					shift[i].sec /= 50.0;

					// 1 period = 0.02 seconds
					shift[i].deg = shift[i].sec/0.02;

					// 1 period = 360 degrees
					shift[i].deg *= 360.0;

					// convert from degrees to radians
					shift[i].rad= (shift[i].deg * pi ) / 180.0;

					// calculate cosinus phi
					shift[i].cosphi = cos(shift[i].rad);

    			} else {

    				/*
    				 * non-AC current -> set freq and phase-shift to 0
    				 */
    				shift[i].sec = 0;
					shift[i].deg = 0;
					shift[i].rad= 0;
					shift[i].cosphi = 0;

					frequency[i] = 0;

    			}

        		__DEBUG("pha[%d]: actual pwr = %.7f (W)\n", 			i,	tmp->sec_power[i]);
        		__DEBUG("pha[%d]: total integrated pwr = %.7f (Wh)\n", 	i,	_tot_power[i]);
    			__DEBUG("pha[%d]: rms i=%.5f (A), u=%.4f (V)\n",		i,	tmp->rms[i].current, tmp->rms[i].voltage);
    			__DEBUG("pha[%d]: frequency = %f Hz\n", 				i, frequency[i]);
    			__DEBUG("pha[%d]: phase shift deg = %.1f, rad = %.3f, cosphi = %.3f\n", i, shift[i].deg, shift[i].rad, shift[i].cosphi);
    			__DEBUG("pha[%d]: signal type = %d\n", 					i, signal_type[i]);

        		*test1 = 0;


        	}

    		memcpy(&public_results.rms, tmp->rms, sizeof(tmp->rms));
    		memcpy(&public_results.current_power, tmp->sec_power, sizeof(tmp->sec_power));
    		memcpy(&public_results.total_power, _tot_power, sizeof(_tot_power));
    		memcpy(&public_results.shift, shift, sizeof(shift));
    		memcpy(&public_results.type, signal_type, sizeof(signal_type));
    		memcpy(&public_results.frequency, frequency, sizeof(frequency));

    		_lock.unlock();

        	if(_callback_results){
        		_callback_results.call();
        	}

        	_mail_box.free(tmp);

        }


#else
	ThisThread::sleep_for(10);
#endif

	}

}

void Atsense::read_chip(){

	int rc = 0;

#define ASYNC_READ 0

#if ASYNC_READ

	//spi->abort_all_transfers();

	if(_transaction_busy){
		chyba = 5555;
		return;
	}

	*cs = 0;
	// write request
	spi->write(ATSENSE_READ + ATSENSE_ADCI1_TAG);

	/*
	 * #define SPI_EVENT_ERROR       (1 << 1)
	 * #define SPI_EVENT_COMPLETE    (1 << 2)
	 * #define SPI_EVENT_RX_OVERFLOW (1 << 3)
	 * #define SPI_EVENT_ALL         (SPI_EVENT_ERROR | SPI_EVENT_COMPLETE | SPI_EVENT_RX_OVERFLOW)
	 */
	char writebuff[ATSENSE_READ_LEN];

	rc = spi->transfer((char*)writebuff, 0, (char*)_buff32, (int)ATSENSE_READ_LEN, _spi_done_callback, SPI_EVENT_ALL);
	if(rc) {
		//error("transfer failed\n");
		chyba = 1234;
		*cs = 1;
	}

	_transaction_busy = 1;

#else

	read_data(ATSENSE_ADCI1_TAG, _buff32, ATSENSE_READ_LEN);

	fix_endianity(_buff32);
	remove_offsets(_buff32);
	process_sample((raw_phase_t*)_buff32);

#endif
}

void Atsense::write_cmd(uint8_t reg, uint8_t val){

	*cs = 0;
	spi->write(ATSENSE_WRITE + reg);
	spi->write(val);
	*cs = 1;

}

void Atsense::read_data(uint8_t addr, void* data, uint8_t size){

	*cs = 0;
	// write request
	spi->write(ATSENSE_READ + addr);

	// read data
	spi->write(NULL, 0, (char*)data, size);

	*cs = 1;

}

void Atsense::results_measured(void (*function)(void)) {
	_callback_results = callback(function);
}

void Atsense::transfer_done(int event) {

	// put CS back HIGH
	*cs = 1;

	if(event!=SPI_EVENT_COMPLETE){
		//error("shit happened\n");
		_transaction_busy = 0;
		chyba = event;
		return;
	}

	fix_endianity(_buff32);

	remove_offsets(_buff32);

	process_sample((raw_phase_t*)_buff32);

	_transaction_busy = 0;

}

void Atsense::fix_endianity(int* data){

	int swapped;

	// read I1, V1 .. I3, V3
	for (uint32_t i = 0; i < ATSENSE_BUFF_SIZE; i++) {

		// swap endianity
		swapped = ((data[i]>>24)&0x000000ff) | // move byte 3 to byte 0
				  ((data[i]<< 8)&0x00ff0000) | // move byte 1 to byte 2
				  ((data[i]>> 8)&0x0000ff00) | // move byte 2 to byte 1
				  ((data[i]<<24)&0xff000000);  // byte 0 to byte 3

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

		data[i] = swapped;
	}
}

void Atsense::remove_offsets(int* data){
	// remove offset
	for (uint32_t i = 0; i < ATSENSE_BUFF_SIZE; i++) {
		data[i] -= _offsets[i];
	}

}

/*
int Atsense::add_sample(int* data){



	partial_results_t *ptr = NULL;
	ptr = _mail_box.alloc(0);
	if(ptr==NULL){
		return -1;
	}

	memcpy(ptr, data, ATSENSE_READ_LEN);

	_mail_box.put(ptr);

	return 0;
}
*/

int Atsense::process_sample(raw_phase_t *sample){

	static raw_phase_t		filtered[3];
	static raw_phase_t		previous[3];

	static int 				shift_tim[3];

	static uint32_t counter = 0;

	static partial_results_t result;

	float tmp1_f = 0;
	float tmp2_f = 0;

	for(uint32_t i = 0; i<ATSENSE_PHASES; i++){

#if NEGATE_CURRENT
		sample[i].current*=-1;
#endif

#define FILTERING_STRENGTH 5

#define FILTERING 1
#if FILTERING
		// (1/n)*new value + ((n-1)/n)*previous value
		// n == 2^FILTERING_STRENGTH
		filtered[i].current = (sample[i].current + ((filtered[i].current<<FILTERING_STRENGTH) - filtered[i].current))>>FILTERING_STRENGTH;
		filtered[i].voltage = (sample[i].voltage + ((filtered[i].voltage<<FILTERING_STRENGTH) - filtered[i].voltage))>>FILTERING_STRENGTH;
#else

		filtered[i].current = sample[i].current;
		filtered[i].voltage = sample[i].voltage;
#endif

		// new value of current is rising and just crossed zero
		if(((filtered[i].current)>=0)&&((previous[i].current)<0)){
			result.zero_cross_cnt[i].current++;
			shift_tim[i] = 0;
		}

		// new value of voltage is rising and just crossed zero
		if(((filtered[i].voltage)>=0)&&((previous[i].voltage)<0)){
			result.zero_cross_cnt[i].voltage++;
			result.zero_cross_periods[i] += shift_tim[i];
		}

		previous[i].current = filtered[i].current;
		previous[i].voltage = filtered[i].voltage;

		// recalc from ACD output to voltage or current
		tmp1_f = (float)abs(sample[i].current)/(float)CURRENT_DIVISOR;
		tmp2_f = (float)abs(sample[i].voltage)/(float)VOLTAGE_DIVISOR;

		// square root value
		//
		// pow(tmp1, 2) takes 9 microseconds for 3 iterations
		// tmp1*tmp1 takes 1 microsecond for 3 iterations
		// -> use this simple calculation instead
		result.rms[i].current += tmp1_f*tmp1_f;
		result.rms[i].voltage += tmp2_f*tmp2_f;

		// TODO: add some hysteresis (ignore very low values)
		result.sec_power[i] += tmp1_f * tmp2_f;

		shift_tim[i]++;

	}

	counter++;

	// once per second calculate tmp result
	// this block takes approx 10us
	if(counter==SAMPLE_FREQUENCY){

		// allocate buffer for the new results
    	partial_results_t *ptr = NULL;
    	ptr = _mail_box.alloc(0);
    	if(ptr==NULL){
    		return -1;
    	}

    	// copy results to the newly allocated space
    	memcpy(ptr, &result, sizeof(result));

    	// put to the buffer
    	_mail_box.put(ptr);

    	// clear temporary results
    	memset(&result, 0x00, sizeof(result));

		counter = 0;
	}

	return 0;
}

