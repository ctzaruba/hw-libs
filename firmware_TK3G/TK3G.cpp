#include "TK3G.h"
                   
TK3G::TK3G() {

	_exp[0] = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);
	_exp[1] = new TCA6424A(TCA6424A_ADDRESS_ADDR_HIGH);

	// swapped from schematics
	_dip[0] = new DigitalIn(Y08);
	_dip[1] = new DigitalIn(Y07);
	_dip[2] = new DigitalIn(Y06);
	_dip[3] = new DigitalIn(Y05);
	_dip[4] = new DigitalIn(Y04);
	_dip[5] = new DigitalIn(Y03);

	_led[0] = new DigitalOut(X03);
	_led[1] = new DigitalOut(Y17);
	_led[2] = new DigitalOut(Y18);
	_led[3] = new DigitalOut(Y23);
	_led[4] = new DigitalOut(Y16);
	_led[5] = new DigitalOut(Y15);

	_dut_rst = new DigitalInOut(X02);

	// set device under test reset pin to 1
	// its normal value for reset pin
	_dut_rst->input();
    //*_dut_rst = 1;

	_meas_vbus = new AnalogIn(Y19);

	_meas_3v3 = new AnalogIn(Y22);

	_meas_poe_act = new AnalogIn(X05);
	_meas_poe_pas = new AnalogIn(X04);
	_meas_usb_pwr = new AnalogIn(X00);
	_meas_ext_pwr = new AnalogIn(X01);

	_pwr_poe_act_en = new DigitalOut(X08);
	_pwr_poe_pas_en = new DigitalOut(X09);
	_pwr_usb_pwr_en = new DigitalOut(X10);
	_pwr_ext_pwr_en = new DigitalOut(X11);
};

TK3G::~TK3G() {

	// todo: implement destructor

};

int TK3G::init() {

	TK3G_DEBUG("TK3G: init: start\n");

	// input direction = 1
	uint8_t dirs[3];
	dirs[0] = 0xFF;
	dirs[1] = 0xFF;
	dirs[2] = 0xFF;

	for(uint8_t i = 0; i<2; i++){

		_exp[i]->initialize(Y20, Y21);

		if(!_exp[i]->testConnection()){
			return -1;
		}

		_exp[i]->setAllDirection(dirs);
	}

	TK3G_DEBUG("TK3G: init: expanders initialized, tested and set as input\n");
	
	return 0;

}

void TK3G::measure_pins(char* resp){

	// z nejakeho duvodu nefunguje readAll a musi se to vycitat po bankach

	uint8_t vals1[3];
	uint8_t vals2[3];

	uint32_t pins_x 	= 0;
	uint32_t pins_y 	= 0;
	uint32_t pins_etc	= 0;

	unsigned char c;
  
	_exp[0]->readAll(vals1);
	_exp[1]->readAll(vals2);

	/*
	* X pins
	*/
	// X00-X07
	pins_x |= vals2[1]<<0;
	// X08-X15
	pins_x |= vals2[2]<<8;

	/*
	* Y pins
	*/
	// Y18,Y00-Y06 -> Y06-Y00,Y18
	c = _reverse(vals1[1]);
	// remove Y18
	c >>= 1;
	// Y06-Y00
	pins_y |= c<<0;

	// Y07-Y14 -> Y14-Y07
	c = _reverse(vals1[0]);
	// 7, not 8, because previously printed bytes weren't 0-7, but only 0-6
	pins_y |= c<<7;

	// now there are Y14-Y00 in y_pins

	// X, X, X, X, Y17-Y15, USR
	c = vals2[0];
	// remove USR
	c >>= 1;
	// shift by 15, not 16, because previously printed bytes was not 0-15, but only 0-14
	pins_y |= c<<15;

	// now there are Y17-Y00 in y_pins

	// grab highest bit (Y18) and push it to lowest position
	c = vals1[1]>>7;
	// print it to the y_pins its position
	pins_y |= c<<18;

	// now there are Y18-Y00 in y_pins

	// Y26-Y19
	c = vals1[2];
	// print it to the y_pins its position
	pins_y |= c<<19;

	// now there are Y26-Y00 in y_pins

	/*
	* REST OF PINS
	*/
	// grab lowest bit = USR
	c = vals2[0]&(1<<0);
	// print it to pins_etc
	pins_etc |= c;

	// clear response
	resp[0] = 0x00;

	/*
	 * clear response
	 */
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

void TK3G::measure_pwr(char* resp){
	float	tmp;
	char	tmp_buff[32];
	//char	response[512];

	resp[0] = 0x00;

	// POE active
	*_pwr_poe_act_en = 1;
	Thread::wait(100);
	tmp = _meas_vbus_volt();
	sprintf(tmp_buff, "poe_act_vbus=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_3v3_volt();
	sprintf(tmp_buff, "poe_act_3v3=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_poe_act_curr();
	sprintf(tmp_buff, "poe_act_curr=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	*_pwr_poe_act_en = 0;

	// POE passive
	*_pwr_poe_pas_en = 1;
	Thread::wait(100);
	tmp = _meas_vbus_volt();
	sprintf(tmp_buff, "poe_pas_vbus=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_3v3_volt();
	sprintf(tmp_buff, "poe_pas_3v3=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_poe_pas_curr();
	sprintf(tmp_buff, "poe_pas_curr=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	*_pwr_poe_pas_en = 0;

	// PWR external
	*_pwr_ext_pwr_en = 1;
	Thread::wait(100);
	tmp = _meas_vbus_volt();
	sprintf(tmp_buff, "ext_pwr_vbus=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_3v3_volt();
	sprintf(tmp_buff, "ext_pwr_3v3=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_ext_pwr_curr();
	sprintf(tmp_buff, "ext_pwr_curr=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	*_pwr_ext_pwr_en = 0;

	// PWR usb
	*_pwr_usb_pwr_en = 1;
	Thread::wait(100);
	tmp = _meas_vbus_volt();
	sprintf(tmp_buff, "usb_pwr_vbus=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_3v3_volt();
	sprintf(tmp_buff, "usb_pwr_3v3=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	tmp = _meas_usb_pwr_curr();
	sprintf(tmp_buff, "usb_pwr_curr=%3.3f;", tmp);
	strcat(resp, tmp_buff);
	*_pwr_usb_pwr_en = 0;

}

void TK3G::read_dip(char* resp){

	resp[0] = 0x00;

	//strcat(resp, "DIP:");

	// note: inverted logic!!!

	for(uint8_t i = 0; i<6; i++){
		if(_dip[i]->read()){
			strcat(resp, "0");
		} else {
			strcat(resp, "1");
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

void TK3G::yoda_bootloader(){

	// DUT user button is pulled down automatically
	// setting logical 0 can cause short-circuit

	// assing DUT user button as output
	_exp[1]->setPinDirection(TCA6424A_P00, TCA6424A_OUTPUT);

	// set usr to high
	_exp[1]->writePin(TCA6424A_P00, TCA6424A_HIGH);

	_dut_rst->output();
	*_dut_rst = 0;


	Thread::wait(10);

	*_dut_rst = 1;
	_dut_rst->input();

	// depends on BOOTLOADER_MODE_COMMANDS_DELAY_MS
	Thread::wait(2000);

	// setting as input automatically pulls down that button
	_exp[1]->setPinDirection(TCA6424A_P00, TCA6424A_INPUT);

}

void TK3G::yoda_restart(){

	// normal value of reset = 1
	// reset is performed with short connection to ground
	_dut_rst->output();
	*_dut_rst = 0;

	Thread::wait(10);
	*_dut_rst = 1;
	_dut_rst->input();

}

//https://stackoverflow.com/questions/2602823/in-c-c-whats-the-simplest-way-to-reverse-the-order-of-bits-in-a-byte
unsigned char TK3G::_reverse(unsigned char b) {
   b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
   b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
   b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
   return b;
}

float TK3G::_meas_vbus_volt(void){
	return _meas_vbus->read()*MADARSKA_KONSTANTA_VOLT;
}

float TK3G::_meas_3v3_volt(void){
	return _meas_3v3->read()*MADARSKA_KONSTANTA_VOLT;
}

float TK3G::_meas_poe_act_curr(){
	TK3G_DEBUG("meas_poe_act_raw=%f\n", _meas_poe_act->read());
	return _meas_poe_act->read()*MADARSKA_KONSTANTA_CURR_POE_ACT;
}

float TK3G::_meas_poe_pas_curr(){
	TK3G_DEBUG("meas_poe_pas_raw=%f\n", _meas_poe_pas->read());
	return _meas_poe_pas->read()*MADARSKA_KONSTANTA_CURR_POE_PAS;
}

float TK3G::_meas_usb_pwr_curr(){
	TK3G_DEBUG("meas_usb_pwr_raw=%f\n", _meas_usb_pwr->read());
	return _meas_usb_pwr->read()*MADARSKA_KONSTANTA_CURR_USB_PWR;
}

float TK3G::_meas_ext_pwr_curr(){
	TK3G_DEBUG("meas_ext_pwr_raw=%f\n", _meas_ext_pwr->read());
	return _meas_ext_pwr->read()*MADARSKA_KONSTANTA_CURR_EXT_PWR;
}
