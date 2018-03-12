#include "Watchdog.h"

Watchdog* Watchdog::_inst = NULL;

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

    // capture the cause of the previous reset
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) {
    	_reset_source |= RESET_SOURCE_IWD;
    	__TRACE("RCC_FLAG_IWDGRST\n");
    }

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST)) {
    	_reset_source |= RESET_SOURCE_PIN;
    	__TRACE("RCC_FLAG_PINRST\n");

    }

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST)) {
    	_reset_source |= RESET_SOURCE_POR;
    	__TRACE("RCC_FLAG_PORRST\n");
    }

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST)) {
    	_reset_source |= RESET_SOURCE_SW;
    	__TRACE("RCC_FLAG_SFTRST\n");
    }

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST)) {
    	_reset_source |= RESET_SOURCE_WWD;
    	__TRACE("RCC_FLAG_WWDGRST\n");
    }

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST)) {
    	_reset_source |= RESET_SOURCE_LOW_POWER;
    	__TRACE("RCC_FLAG_LPWRRST\n");
    }

    /*
     * uncomment if necessarry
	__HAL_RCC_CLEAR_RESET_FLAGS();
	__TRACE("flags cleared (cleared)\n");
	*/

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

#if defined(TARGET_BYZANCE_IODAG3E)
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
uint8_t Watchdog::caused_reset() {

	__TRACE("caused_reset\n");

    return _reset_source;
}

uint8_t Watchdog::caused_reset(char * txt) {

	__TRACE("caused_reset\n");

	switch (_reset_source) {
		case RESET_SOURCE_PIN:
			strcpy(txt, "PIN");
			break;
		case RESET_SOURCE_POR:
			strcpy(txt, "POR");
			break;
		case RESET_SOURCE_SW:
			strcpy(txt, "SW");
			break;
		case RESET_SOURCE_IWD:
			strcpy(txt, "IWD");
			break;
		case RESET_SOURCE_WWD:
			strcpy(txt, "WWD");
			break;
		case RESET_SOURCE_LOW_POWER:
			strcpy(txt, "LOW_POWER");
			break;
		default:
			strcpy(txt, "unknown");
			break;
	}

    return _reset_source;
}


