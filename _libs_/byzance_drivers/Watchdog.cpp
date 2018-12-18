#include "Watchdog.h"

Watchdog* Watchdog::_inst = NULL;

#define CHECK_BIT(var,pos) ((var) & (1<<(pos)))

REGISTER_DEBUG(Watchdog);

Watchdog* Watchdog::instance(){
	if(_inst == NULL){
		_inst = new Watchdog();
		if(_inst == NULL){
			__ERROR("unable to allocate watchdog instance\n");
		}
	}

	return _inst;
}

/**
 * Read source of the previous restart.
 */
Watchdog::Watchdog() {

	__TRACE("constructor\n");

	_reset_source = 0;

}

/**
 * Configure the timeout for the Watchdog.
 * This configures the Watchdog service and starts it. It must
 * be serviced before the timeout, or the system will be restarted.
 *
 * @param timeout  - in seconds, as a floating point number
 */
void Watchdog::configure(float timeout) {

	__TRACE("configure\n");

	if(timeout==0){
		__WARNING("disabled\n");
		return;
	}

#if defined(TARGET_BYZANCE_IODAG3E) || defined(TARGET_BYZANCE_IODAG3L)
    #define LSI_FREQ 		((uint32_t)32000)		// Zdrojova frekvence WD periferie.
#else
	#error "Neznamy target (Watchdog.cpp)"
#endif

    uint16_t prescaler_code;
    uint16_t prescaler;
    uint16_t reload_value;
    // float calculated_timeout;

    // 1 tick = 125us
    if ((timeout * (LSI_FREQ / 4)) < 0x7FF) {
        prescaler_code = IWDG_PRESCALER_4;
        prescaler = 4;
        __TRACE("prescaler = 4\n");

    // 1 tick = 250us
    } else if ((timeout * (LSI_FREQ / 8)) < 0xFF0) {
        prescaler_code = IWDG_PRESCALER_8;
        prescaler = 8;
        __TRACE("prescaler = 8\n");

    // 1 tick = 500us
    } else if ((timeout * (LSI_FREQ / 16)) < 0xFF0) {
        prescaler_code = IWDG_PRESCALER_16;
        prescaler = 16;
        __TRACE("prescaler = 16\n");

    // 1 tick = 1ms
    } else if ((timeout * (LSI_FREQ / 32)) < 0xFF0) {
        prescaler_code = IWDG_PRESCALER_32;
        prescaler = 32;
        __TRACE("prescaler = 32\n");

    // 1 tick = 2ms
    } else if ((timeout * (LSI_FREQ / 64)) < 0xFF0) {
        prescaler_code = IWDG_PRESCALER_64;
        prescaler = 64;
        __TRACE("prescaler = 64\n");

     // 1 tick = 4ms
    } else if ((timeout * (LSI_FREQ / 128)) < 0xFF0) {
        prescaler_code = IWDG_PRESCALER_128;
        prescaler = 128;
        __TRACE("prescaler = 128\n");

    // 1 tick = 8ms
    } else {
        prescaler_code = IWDG_PRESCALER_256;
        prescaler = 256;
        __TRACE("prescaler = 256\n");
    }

    // minimum configurable timeout
    // prescaler 4 (125us), reload 1 -> 125us
    // maximum configurable timeout
    // prescaler 256 (8ms), reload 4096 -> 32768ms

    // specifies the IWDG Reload value. This parameter must be a number between 0 and 0x0FFF (0-4095).
    reload_value = (uint32_t)(timeout * (LSI_FREQ / prescaler));

    __TRACE("reload_value = %d\n", reload_value);

    // calculated_timeout = ((float)(prescaler * reload_value)) / LSI_FREQ;
    // ByzanceLogger::info("WATCHDOG set with prescaler: %d reload value: 0x%X - timeout: %fs\n",prescaler, reload_value, calculated_timeout);

    IWDG->KR = 0x5555;			// Disable write protection of IWDG registers
    IWDG->PR = prescaler_code;   // Set PR value
    IWDG->RLR = reload_value;    // Set RLR value
    IWDG->KR = 0xAAAA;    		// Reload IWDG
    IWDG->KR = 0xCCCC;    		// Start IWDG - See more at: http://embedded-lab.com/blog/?p=9662#sthash.6VNxVSn0.dpuf

    service();
}


/**
 *  Feed the dog. Service the Watchdog so it does not cause a system reset
 */
void Watchdog::service() {

	__TRACE("HAF!, pr=%d, rlr=%d\n", IWDG->PR, IWDG->RLR);

    IWDG->KR = 0xAAAA;         //Reload IWDG - See more at: http://embedded-lab.com/blog/?p=9662#sthash.6VNxVSn0.dpuf
}

/**
 *  Get the flag to indicate if the watchdog causes the reset.
 */
uint32_t Watchdog::reset_source() {

	__TRACE("caused_reset\n");

	// https://www.st.com/content/ccc/resource/technical/document/reference_manual/3d/6d/5a/66/b4/99/40/d4/DM00031020.pdf/files/DM00031020.pdf/jcr:content/translations/en.DM00031020.pdf
	// 6.3.21 RCC clock control & status register (RCC_CSR)

	__DEBUG("reset_source = 0x%08X\n", _reset_source);

	// load 7 highest bits to RAM
	_reset_source |= (RCC->CSR & (0x7F<<25));

	__DEBUG("reset_source = 0x%08X\n", _reset_source);

	// clear RMVF bit (if some of the 7 highest bits are set)
	if(RCC->CSR & (0x7F<<25)){
		__HAL_RCC_CLEAR_RESET_FLAGS();
		__DEBUG("flags cleared, new RCC->CSR = 0x%08X\n", RCC->CSR);
	} else {
		__DEBUG("flags are already clear\n");
	}

	// print the cause of the previous reset
	if (_reset_source & RCC_CSR_LPWRRSTF) {
		__TRACE("RCC_FLAG_LPWRRST\n");
	}

	if (_reset_source & RCC_CSR_WWDGRSTF) {
		__TRACE("RCC_FLAG_WWDGRST\n");
	}

	if (_reset_source & RCC_CSR_IWDGRSTF) {
		__TRACE("RCC_FLAG_IWDGRST\n");
	}

	if (_reset_source & RCC_CSR_SFTRSTF) {
		__TRACE("RCC_FLAG_SFTRST\n");
	}

	if (_reset_source & RCC_CSR_PORRSTF) {
		__TRACE("RCC_FLAG_PORRST\n");
	}

	if (_reset_source & RCC_CSR_PINRSTF) {
		__TRACE("RCC_FLAG_PINRST\n");
	}

	if (_reset_source & RCC_CSR_BORRSTF) {
		__TRACE("RCC_FLAG_BOR\n");
	}

    return _reset_source;
}

uint32_t Watchdog::reset_source(char * txt) {

	__TRACE("caused_reset\n");

	// load to RAM using previous function
	reset_source();

	txt[0] = 0x00;

	// print the cause of the previous reset
	if (_reset_source & RCC_CSR_LPWRRSTF) {
		strcat(txt, "LPWR;");
	}

	if (_reset_source & RCC_CSR_WWDGRSTF) {
		strcat(txt, "WWDG;");
	}

	if (_reset_source & RCC_CSR_IWDGRSTF) {
		strcat(txt, "IWDG;");
	}

	if (_reset_source & RCC_CSR_SFTRSTF) {
		strcat(txt, "SFTR;");
	}

	if (_reset_source & RCC_CSR_PORRSTF) {
		strcat(txt, "POR;");
	}

	if (_reset_source & RCC_CSR_PINRSTF) {
		strcat(txt, "PIN;");
	}

	if (_reset_source & RCC_CSR_BORRSTF) {
		strcat(txt, "BOR;");
	}

    return _reset_source;
}


