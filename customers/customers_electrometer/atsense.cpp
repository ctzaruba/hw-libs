#include "atsense.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"

REGISTER_DEBUG(ATSENSE);

SPI * 			spi;
DigitalOut * 	cs;
InterruptIn * 	irq;
DigitalIn*		btn;

Thread *		_thread;

consumption_t Atsense::_tot_power;

const double pi = 3.14159265358979323846;

Atsense::Atsense(void){

	_spi_done_callback = callback(this, &Atsense::transfer_done);

	_buff32 = new int[ATSENSE_BUFF_SIZE];

	_thread = new Thread(osPriorityNormal, 1536, NULL, "ATSENSE");
	cs = new DigitalOut(Y18, 1);

	irq = new InterruptIn(Y19);

	// Init SPI module
	spi = new SPI(Y16, Y17, Y15); 	// mosi, miso, sclk

	spi -> format(8, 2);		// SPI mode 2 (https://en.wikipedia.org/wiki/Serial_Peripheral_Interface_Bus#Mode_numbers)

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

	_transaction_busy = 0;

}


void Atsense::init(float* offsets, uint8_t phases){

	// set initial values
	for(uint8_t i = 0; i<phases; i++) {
		_tot_power.phase[i] += offsets[i];
		__ERROR("offset[i] = %f\n", i, offsets[i]);
	}

	_thread->start(callback(this, &Atsense::thread_function));

	// Step 4 - Release the internal reset
	write_cmd(ATSENSE_SOFT_NRESET, ATSENSE_SOFT_NRESET_RELEASE);
	__ERROR("Step 4 finished\n");
	Thread::wait(50);

	// Step 5 - If used, start the VDDA regulator
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON);
	__ERROR("Step 5 finished\n");
	Thread::wait(50);

	// Step 6 - Start the analog BIAS generator
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON | ATSENSE_ANA_CTRL_ONBIAS_ON);
	__ERROR("Step 6 finished\n");
	Thread::wait(50);


	// Step 7 - If used, start the voltage reference
	write_cmd(ATSENSE_ANA_CTRL, ATSENSE_ANA_CTRL_ONLDO_ON | ATSENSE_ANA_CTRL_ONREF_ON | ATSENSE_ANA_CTRL_ONBIAS_ON);
	__ERROR("Step 7 finished\n");
	Thread::wait(200);	// minimum 100ms

	// step 7.5
	write_cmd(ATSENSE_ATCFG, ATSENSE_ATCFG_MSB_32 | ATSENSE_ATCFG_OSR_64);
	__ERROR("Step 7.5 finished\n");
	Thread::wait(50);

	// Step 8 - Enable the interrupts
	write_cmd(ATSENSE_ITCR, ATSENSE_ITCR_ADC_RDY_EN_ON);
	__ERROR("Step 8 finished\n");
	//Thread::wait(50);

	// Step 9 - Enable the output interrupt line
	write_cmd(ATSENSE_ITOUTCR, ATSENSE_ITOUTCR_ADC_RDY_OUT_ON);
	__ERROR("Step 9 finished\n");
	//Thread::wait(50);

	// Step 10

	/*
	// not used in this design
	// channel I0 ON with gain x8
	write_cmd(ATSENSE_SDI0, 0x31);
	Thread::wait(10);
	*/

	//channel I1 ON with gain x8
	write_cmd(ATSENSE_SDI1, ATSENSE_SDI1_ADC_GAINX8 | ATSENSE_SDI1_ONADC_ON);
	Thread::wait(10);

	//channel V1 ON
	write_cmd(ATSENSE_SDV1, ATSENSE_SDV1_ONADC_ON);
	Thread::wait(10);

#if !SINGLE_PHASE
	// channel I2 ON with gain x8
	write_cmd(ATSENSE_SDI2, ATSENSE_SDI2_ADC_GAINX8 | ATSENSE_SDI2_ONADC_ON);
	Thread::wait(10);

	// channel V2 ON
	write_cmd(ATSENSE_SDV2, ATSENSE_SDV2_ONADC_ON);
	Thread::wait(10);

	// channel I3 ON with gain x8
	write_cmd(ATSENSE_SDI3, ATSENSE_SDI3_ADC_GAINX8 | ATSENSE_SDI3_ONADC_ON);
	Thread::wait(10);

	// channel V3 ON
	write_cmd(ATSENSE_SDV3, ATSENSE_SDV3_ONADC_ON);
	Thread::wait(10);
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

}


void Atsense::irq_function(void){
	_thread->signal_set(0x01);
}

void Atsense::thread_function(void){

	uint32_t counter = 0;
	Timer t;


	t.start();

	sample_t rms;

	static consumption_t sec_power;

	static raw_sample_t filtered;
	static raw_sample_t previous;

	int tmp1_i = 0;
	int tmp2_i = 0;

	float tmp1_f = 0;
	float tmp2_f = 0;

	/*
	static uint32_t count_v = 0;
	static uint32_t count_i = 0;
	*/
	static raw_sample_t zero_cross_cnt;

	static int shift_val[3];

	Timer shift_tim[3];
	//Timer shift_i[3];

	for(uint8_t i = 0; i< ATSENSE_PHASES; i++){
		shift_tim[i].start();
	}

	bool _measuring = false;

	float _degrees = 0;
	float _radians = 0;
	float _cosphi = 0;

	while(1){

		startpoint:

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
        	raw_sample_t *results = (raw_sample_t*)evt.value.p;

        	for(uint32_t i = 0; i<ATSENSE_PHASES; i++){

        		/*
        		 * CALCULATE FILTERED VALUES
        		 */
#define FILTERING 1
#if FILTERING
        		// 1/16*new value + 15/16*previous value
        		filtered.phase[i].current = (results->phase[i].current + ((filtered.phase[i].current<<4) - filtered.phase[i].current))>>4;
        		filtered.phase[i].voltage = (results->phase[i].voltage + ((filtered.phase[i].voltage<<4) - filtered.phase[i].voltage))>>4;
#else

        		filtered.phase[i].current = results->phase[i].current;
        		filtered.phase[i].voltage = results->phase[i].voltage;
#endif
        		// new value of current is rising and just crossed zero
        		if(((filtered.phase[i].current)>=0)&&((previous.phase[i].current)<0)){
        			zero_cross_cnt.phase[i].current++;
        			shift_val[i] += shift_tim[i].read_us();
        			_measuring = true;
        		}

        		// new value of voltage is rising and just crossed zero
        		if(((filtered.phase[i].voltage)>=0)&&((previous.phase[i].voltage)<0)){
        			zero_cross_cnt.phase[i].voltage++;
        			shift_tim[i].reset();
        			_measuring = false;
        		}

        		previous.phase[i].current = filtered.phase[i].current;
        		previous.phase[i].voltage = filtered.phase[i].voltage;

        		// recalc from ACD output to voltage or current
        		tmp1_f = (float)abs(results->phase[i].current)/(float)CURRENT_DIVISOR;
        		tmp2_f = (float)abs(results->phase[i].voltage)/(float)VOLTAGE_DIVISOR;

        		// square root value
        		//
        		// pow(tmp1, 2) takes 9 microseconds for 3 iterations
        		// tmp1*tmp1 takes 1 microsecond for 3 iterations
        		// -> use this simple calculation instead
        		rms.phase[i].current += tmp1_f*tmp1_f;
        		rms.phase[i].voltage += tmp2_f*tmp2_f;

        		// TODO: add some hysteresis
        		sec_power.phase[i] += tmp1_f * tmp2_f;

        	}

        	_mail_box.free(results);

        	counter++;

        }
#endif

#define SHOW_STATS
#ifdef SHOW_STATS
        if(t.read_ms()>1000){

    		t.reset();

        	//__DEBUG("counter=%d\n", counter);

        	for(uint32_t i = 0; i<ATSENSE_PHASES; i++){

        		// divide by number of samples and sqrt
        		rms.phase[i].voltage = sqrt(rms.phase[i].voltage/counter);
        		rms.phase[i].current = sqrt(rms.phase[i].current/counter);

        		// recals power per second
        		sec_power.phase[i] /= (float)counter;

        		_tot_power.phase[i] += sec_power.phase[i]/3600.0;

        		/*
         		__DEBUG("pha[%d]: u=%.4f, i=%.5f\n", i, rms.phase[i].voltage, rms.phase[i].current);
        		__DEBUG("pwr[%d]: %f\n", i, sec_power.phase[i]);
        		__DEBUG("tot[%d]: %f\n", i, _tot_power.phase[i]);
        		*/



        	}

        	if(_callback_results){
        		_callback_results.call(_tot_power.phase, ATSENSE_PHASES);
        	}

        	// clear all values
    		memset(&rms,		0x00, ATSENSE_READ_LEN);
    		memset(&sec_power,	0x00, ATSENSE_PHASES*4);
    		//memset(&zero_cross_cnt,	0x00, ATSENSE_PHASES*4);
        	counter = 0;
        }

    	for(uint8_t j = 0; j<ATSENSE_PHASES; j++){

    		// both values has reached 50 zero crossings (approx each second)
			if((zero_cross_cnt.phase[j].voltage>=50)&&(zero_cross_cnt.phase[j].current>=50)){

				if(_measuring){
					goto startpoint;
				}

				//__DEBUG("cnt[%d]: j=%d, v=%d\n", j, zero_cross_cnt.phase[j].current, zero_cross_cnt.phase[j].voltage);

				// values are not the same
				if(abs(zero_cross_cnt.phase[j].voltage-zero_cross_cnt.phase[j].current)>0){
					//__DEBUG("pha[%d]: not AC\n", j);
				} else {

					shift_val[j]/=zero_cross_cnt.phase[j].current;

					_degrees = (float)shift_val[j]/20000.0;
					_degrees *= 360.0;

					_radians = (_degrees * pi ) / 180.0;

					_cosphi = cos(_radians);

					__DEBUG("pha[%d]: deg=%.1f, rad=%.1f, cosphi=%.3f\n", j, _degrees, _radians, _cosphi);

					__DEBUG("pha[%d]: AC, tim=%d\n", j, shift_val[j]);

				}

				shift_val[j] = 0;

				zero_cross_cnt.phase[j].current = 0;
				zero_cross_cnt.phase[j].voltage = 0;
			}
    	}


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


	rc = spi->transfer((char*)NULL, 0, (char*)_buff32, (int)ATSENSE_READ_LEN, _spi_done_callback, SPI_EVENT_ALL);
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
	rc = add_sample(_buff32);
	if(rc){
		chyba = 8888;
	}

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

void Atsense::attach_results(void (*function)(float * power, uint8_t len)) {
	_callback_results = callback(function);
}

void Atsense::transfer_done(int event) {

	//UNUSED(event);

	int rc = 0;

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

	rc = add_sample(_buff32);
	if(rc){
		chyba = 8888;
	}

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

int Atsense::add_sample(int* data){

	raw_sample_t *ptr;
	ptr = _mail_box.alloc(0);
	if(ptr==NULL){
		return -1;
	}

	memcpy(ptr, data, ATSENSE_READ_LEN);

	_mail_box.put(ptr);

	return 0;
}

