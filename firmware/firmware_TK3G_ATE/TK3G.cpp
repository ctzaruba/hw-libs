#include "TK3G.h"

DigitalIn btnUsr(USER_BUTTON);

REGISTER_DEBUG(TK3G);
                   
TK3G::TK3G() {
	_exp[0] = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);
	_exp[1] = new TCA6424A(TCA6424A_ADDRESS_ADDR_HIGH);

	// swapped from schematics
	_dip[0] = new DigitalIn(Y03);
	_dip[1] = new DigitalIn(Y04);
	_dip[2] = new DigitalIn(Y05);
	_dip[3] = new DigitalIn(Y06);
	_dip[4] = new DigitalIn(Y07);
	_dip[5] = new DigitalIn(Y08);

	_led[0] = new DigitalOut(X03);
	_led[1] = new DigitalOut(Y17);
	_led[2] = new DigitalOut(Y18);
	_led[3] = new DigitalOut(Y23);
	_led[4] = new DigitalOut(Y16);
	_led[5] = new DigitalOut(Y15);

	_dut_rst = new DigitalOut(X02);
	_dut_usr = new DigitalOut(X01);

	_piezo = new PwmOut(Y26);


	// set device under test reset pin to 1
	// its normal value for reset pin
    *_dut_rst = 1;


	_meas_vbus_ate = new AnalogIn(PF_4);
	_meas_vbus_dut = new AnalogIn(X04);

	_meas_3v3 = new AnalogIn(X05);

	//_meas_poe_act = new AnalogIn(X05);
	//_meas_poe_pas = new AnalogIn(X04);
	_meas_usb_pwr = new AnalogIn(X00);
	//_meas_ext_pwr = new AnalogIn(X01);

	_pwr_poe_act_en = new DigitalOut(Y14, 0);
	_pwr_poe_pas_en = new DigitalOut(X09, 0);
	_pwr_usb_pwr_en = new DigitalOut(X10, 0);
	_pwr_ext_pwr_en = new DigitalOut(X11, 0);
};

TK3G::~TK3G() {

	// todo: implement destructor

};

int TK3G::init() {
	__DEBUG("ATE: init: start\n");

	// input direction = 1
	uint8_t dirs[3];
	dirs[0] = 0xFF;
	dirs[1] = 0xFF;
	dirs[2] = 0xFF;



	// Short blink with all testerLEDS
	for(uint8_t i = 0; i < 6; i++){
		*_led[i] = 1;
	}
	ThisThread::sleep_for(200);

	for(uint8_t i = 0; i < 6; i++){
		*_led[i] = 0;
	}
	beep(50, PIEZO_PERIOD_OK);

	// Init I2C expander
	for(uint8_t i = 0; i<2; i++){
		_exp[i]->initialize(Y20, Y21);

		if(!_exp[i]->testConnection()){
			return -1;
		}
		_exp[i]->setAllDirection(dirs);
	}

	__DEBUG("ATE: init: expanders initialized, tested and set as input\n");


	// Turn on power for tested IODA (active poe first due hw overcurrent protection)
	cntrl_usb_pwr(true); // fixme jeste dole po konci testu napajeni se zapina toto napajeni, aby target dal bezel
	return 0;
}

void TK3G::measure_pins(char* resp){
	// z nejakeho duvodu nefunguje readAll a musi se to vycitat po bankach
	uint8_t valsY[3];
	uint8_t valsX[3];

	uint32_t pins_x 	= 0;
	uint32_t pins_y 	= 0;
	uint32_t pins_etc	= 0;

	unsigned char c;

	beep(50, PIEZO_PERIOD_OK);
  
	_exp[0]->readAll(valsY);
	_exp[1]->readAll(valsX);

	// X pins - see schematic of the tester for pins reference
	pins_x |= valsX[1] << 0;	// X00-X07
	pins_x |= valsX[2] << 8;	// X08-X15

	// Y pins - see schematic of the tester for pins reference
	pins_y  = 0b00;										// Y00-Y01 - UART communication
	pins_y += _reverse(valsY[1] & 0b11111) >> 1;		// Y02-Y06
	pins_y += _reverse(valsY[0]) << 7;					// Y07-Y14
	pins_y += ((valsX[0] & 0b1110) >> 1) << 15;			// Y15-Y17
	pins_y += ((valsY[1] & 0b10000000) >> 6) << 17;		// Y18
	pins_y +=  (valsY[2] << 19);						// Y19-Y26

	// clear response
	resp[0] = 0x00;

	// clear response
	strcat(resp, "X:");
    // print all enabled bytes
	for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_x, i)){
    		strcat(resp, "1");
    	} else{
    		strcat(resp, "0");
    	}
    }
    strcat(resp, ";");

    strcat(resp, "Y:");
    // print all enabled bytes
    for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_y, i)){
    		strcat(resp, "1");
		} else{
			strcat(resp, "0");
		}
    }
    strcat(resp, ";");

    strcat(resp, "Z:");
    // print all enabled bytes
    for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_etc, i)){
    		strcat(resp, "1");
		} else{
			strcat(resp, "0");
		}
    }
    strcat(resp, "\n");
}



void TK3G::measure_poe_act(char* resp){
	//debug_wait("\nATE: PWR waiting - POE active running\n");

	sprintf(resp, "poe_act_vbus=%3.3f;poe_act_3v3=%3.3f;poe_act_curr=%3.3f;",
			_meas_vbus_volt_dut(), _meas_3v3_volt(), 5.0);
}


void TK3G::measure_poe_pas(char* resp){
	//debug_wait("\nATE: PWR waiting - POE pasive running\n");

	sprintf(resp, "poe_pas_vbus=%3.3f;poe_pas_3v3=%3.3f;poe_pas_curr=%3.3f;",
			_meas_vbus_volt_dut(), _meas_3v3_volt(), 5.0);
}



void TK3G::measure_usb_pwr(char* resp){
	//debug_wait("\nATE: PWR waiting - USB power running\n");

	sprintf(resp, "usb_pwr_vbus=%3.3f;usb_pwr_3v3=%3.3f;usb_pwr_curr=%3.3f;",
			_meas_vbus_volt_dut(), _meas_3v3_volt(), _meas_usb_pwr_curr());
}



void TK3G::measure_ext_pwr(char* resp){
	//debug_wait("\nATE: PWR waiting - Extern power running\n");

	sprintf(resp, "ext_pwr_vbus=%3.3f;ext_pwr_3v3=%3.3f;ext_pwr_curr=%3.3f;",
			_meas_vbus_volt_dut(), _meas_3v3_volt(), 5.0);
}



/**
 * Proccess power measurement a nad return results in string.
 * First USB, then extern, then passive PoE and actvie PoE at the end (order required by garfield).
 */
void TK3G::measure_pwr(char* resp){
	char	tmp_buff[256];

	// Turn off all rails
	cntrl_usb_pwr(false);
	cntrl_poe_act(false);
	cntrl_poe_pas(false);
	cntrl_ext_pwr(false);

	// Zmerim si napeti na vbus ATE. jen orientacmne pro debug
	_meas_vbus_volt_ate();

	// Some acustic indication
	beep(50, PIEZO_PERIOD_OK);

	// USB power
	cntrl_usb_pwr(true);	// Switch on the power rail
	__DEBUG("ATE: USB PWR test\n");
	powerup_wait(2000);
	tmp_buff[0] = '\0';
	measure_usb_pwr(tmp_buff);
	strcpy(resp, tmp_buff);	// === STRCPY === === STRCPY === === STRCPY ===
	cntrl_usb_pwr(false);	// Switch off the power rail


	// PWR external
	cntrl_ext_pwr(true);	// Switch on the power rail
	__DEBUG("ATE: external PWR test\n");
	powerup_wait(2000);
	tmp_buff[0] = '\0';
	measure_ext_pwr(tmp_buff);
	strcat(resp, tmp_buff);
	cntrl_ext_pwr(false);	// Switch off the power rail


	// POE passive
	__DEBUG("ATE: POE pasive test\n");
	cntrl_poe_pas(true);	// Switch on the power rail
	powerup_wait(2000);
	tmp_buff[0] = '\0';
	measure_poe_pas(tmp_buff);
	strcat(resp, tmp_buff);
	cntrl_poe_pas(false);	// Switch off the power rail


	// POE active
	cntrl_poe_act(true);	// Switch on the power rail
	__DEBUG("ATE: POE active test\n");
	powerup_wait(2000);
	tmp_buff[0] = '\0';
	measure_poe_act(tmp_buff);
	strcat(resp, tmp_buff);
	cntrl_poe_act(false);	// Switch off the power rail


	// Leave some rail on
	cntrl_usb_pwr(true);

	__TRACE("ATE: measure_pwr finished\n");
}


void TK3G::cntrl_poe_act(bool enable){
	*_pwr_poe_act_en = enable;
}
void TK3G::cntrl_poe_pas(bool enable){
	*_pwr_poe_pas_en = enable;
}
void TK3G::cntrl_usb_pwr(bool enable){
	*_pwr_usb_pwr_en = enable;
}
void TK3G::cntrl_ext_pwr(bool enable){
	*_pwr_ext_pwr_en = enable;
}



void TK3G::read_dip(char* resp){
	resp[0] = 0x00;
	for(uint8_t i = 0; i<6; i++){
		if(_dip[i]->read()){
			strcat(resp, "1");
		} else {
			strcat(resp, "0");
		}
	}
}

void TK3G::set_leds(char* vals){
	if(strlen(vals)<6) return;

	for(uint8_t i = 0; i<6; i++){
		if(vals[i]=='0'){
			*_led[i] = 0;
		} else {
			*_led[i] = 1;
		}
	}
}

void TK3G::ioda_bootloader(){
	// DUT user button is pulled down automatically
	// setting logical 0 can cause short-circuit
	__DEBUG("ioda_bootloader - entered inside\n");

	// Some acustic indication
	beep(50, PIEZO_PERIOD_OK);

	// USER bnt connected directly to ATE
	*_dut_usr = 1;
	*_dut_rst = 0;
	ThisThread::sleep_for(20);
	*_dut_rst = 1;


	// depends on BOOTLOADER_MODE_COMMANDS_DELAY_MS
	ThisThread::sleep_for(3000);

	// USER bnt connected directly to ATE
	*_dut_usr = 0;

	__DEBUG("ioda_bootloader - exit\n");
}

void TK3G::ioda_restart(){

	// normal value of reset = 1
	// reset is performed with short connection to ground
	*_dut_rst = 0;
	ThisThread::sleep_for(10);
	*_dut_rst = 1;
}

//https://stackoverflow.com/questions/2602823/in-c-c-whats-the-simplest-way-to-reverse-the-order-of-bits-in-a-byte
unsigned char TK3G::_reverse(unsigned char b) {
   b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
   b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
   b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
   return b;
}

float TK3G::_meas_vbus_volt_dut(void){
	float tmp = 0;

	for(uint8_t i = 0; i < 32; i++){
		tmp += _meas_vbus_dut->read();
		ThisThread::sleep_for(5);
	}
	tmp /= 32.0;

	__DEBUG("VBUS voltage DUT: %4.2f (%4.2fV)\n", tmp, tmp * MADARSKA_KONSTANTA_VBUS_DUT);
	return tmp * MADARSKA_KONSTANTA_VBUS_DUT;
}

float TK3G::_meas_vbus_volt_ate(void){
	float tmp = 0;

	for(uint8_t i = 0; i < 32; i++){
		tmp += _meas_vbus_ate->read();
		ThisThread::sleep_for(5);
	}
	tmp /= 32.0;

	__DEBUG("VBUS voltage ATE: %4.2f (%4.2fV)\n", tmp, tmp * MADARSKA_KONSTANTA_VBUS_ATE);
	return tmp * MADARSKA_KONSTANTA_VBUS_DUT;
}

float TK3G::_meas_3v3_volt(void){
	float tmp = 0;

	for(uint8_t i = 0; i < 32; i++){
		tmp += _meas_3v3->read();
		ThisThread::sleep_for(5);
	}
	tmp /= 32.0;

	__DEBUG("3V3 voltage: %4.2f (%4.2fV)\n", tmp, tmp * MADARSKA_KONSTANTA_3V3);
	return tmp * MADARSKA_KONSTANTA_3V3;
}


float TK3G::_meas_usb_pwr_curr(){
	float tmp = 0;

	for(uint8_t i = 0; i < 32; i++){
		tmp += _meas_usb_pwr->read();
		ThisThread::sleep_for(5);
	}
	tmp /= 32.0;

	__DEBUG("Current: %4.2f (%4.2fmA)\n", tmp, tmp * MADARSKA_KONSTANTA_CURR_USB_PWR);
	return tmp * MADARSKA_KONSTANTA_CURR_USB_PWR;
}


void TK3G::debug_wait(const char * txt){
	//__DEBUG(txt);
	while(!btnUsr){
		ThisThread::sleep_for(25);
		*_led[0] = !(*_led[0]);
	}
	//ThisThread::sleep_for(200);
}

void TK3G::powerup_wait(uint32_t ms){
	Timer t;

	 t.start();
	 while(t.read_ms() < ms){
		ThisThread::sleep_for(15);
		*_led[1] = !(*_led[1]);
	}
}

void TK3G::beep(uint32_t ms, uint32_t period){
	char tmp[12];

	// If first dip switch is OFF, no beep allowed
	read_dip(tmp);
	if(tmp[0] == '1'){
		_piezo->period_us(period);
		_piezo->write(0.5); // Zapnout zvuk
		ThisThread::sleep_for(ms);
		_piezo->write(0.0); // Vypnout zvuk
	}
}
