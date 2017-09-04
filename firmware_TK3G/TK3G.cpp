#include "TK3G.h"
                   
TK3G::TK3G() {
	i2c_exp1 = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);
	i2c_exp2 = new TCA6424A(TCA6424A_ADDRESS_ADDR_HIGH);
};

TK3G::~TK3G() {

	// todo: implement destructor

};

int TK3G::init() {

	i2c_exp1->initialize(Y20, Y21);
	i2c_exp2->initialize(Y20, Y21);

	if(!i2c_exp1->testConnection()){
		return -1;
	}

	if(!i2c_exp2->testConnection()){
		return -1;
	}

	TK3G_DEBUG("expanders test OK\n", rc);

	// input direction = 1
	uint8_t dirs[3];
	dirs[0] = 0xFF;
	dirs[1] = 0xFF;
	dirs[2] = 0xFF;

	// set all expanders as input
	i2c_exp1->setAllDirection(dirs);
	i2c_exp2->setAllDirection(dirs);

	TK3G_DEBUG("expanders set as input\n");
	
	return 0;

}

void TK3G::measure_pins(char* response){

	// z nejakeho duvodu nefunguje readAll a musi se to vycitat po bankach

	uint8_t vals1[3];
	uint8_t vals2[3];

	uint32_t pins_x 	= 0;
	uint32_t pins_y 	= 0;
	uint32_t pins_etc	= 0;

	unsigned char c;
  
	vals1[0] = i2c_exp1->readBank(0);
	vals1[1] = i2c_exp1->readBank(1);
	vals1[2] = i2c_exp1->readBank(2);

	vals2[0] = i2c_exp2->readBank(0);
	vals2[1] = i2c_exp2->readBank(1);
	vals2[2] = i2c_exp2->readBank(2);

	//pc.printf("vals1 = 0x%02X, 0x%02X, 0x%02X\n", vals1[0], vals1[1], vals1[2]);
	//pc.printf("vals2 = 0x%02X, 0x%02X, 0x%02X\n", vals2[0], vals2[1], vals2[2]);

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
	c = reverse(vals1[1]);
	// remove Y18
	c >>= 1;
	// Y06-Y00
	pins_y |= c<<0;

	// Y07-Y14 -> Y14-Y07
	c = reverse(vals1[0]);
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

    /*
     * clear buffers
     */
    /*
	memset(buff_x, 0x00, 64);
    memset(buff_y, 0x00, 64);
    memset(buff_z, 0x00, 64);
     */
	response[0] = 0x00;

    //pc.printf("pins_x = 0x%08X\n", pins_x);
	strcat(response, "X:");
    // print all enabled bytes
	for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_x, i)){
    		//pc.printf("%d ", i);
    		strcat(response, "1");
    	} else{
    		strcat(response, "0");
    	}
    }
    strcat(response, ";");

    //pc.printf("pins_y = 0x%08X\n", pins_y);
    strcat(response, "Y:");
    // print all enabled bytes
    for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_y, i)){
    		//pc.printf("%d ", i);
    		strcat(response, "1");
		} else{
			strcat(response, "0");
		}
    }
    strcat(response, ";");

    strcat(response, "Z:");
    // print all enabled bytes
    for(uint32_t i = 0; i<32; i++){
    	if(CHECK_BIT(pins_etc, i)){
    		//pc.printf("%d ", i);
    		strcat(response, "1");
		} else{
			strcat(response, "0");
		}
    }
    strcat(response, "\n");
  
}

//https://stackoverflow.com/questions/2602823/in-c-c-whats-the-simplest-way-to-reverse-the-order-of-bits-in-a-byte
unsigned char TK3G::reverse(unsigned char b) {
   b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
   b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
   b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
   return b;
}
