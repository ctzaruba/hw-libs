/** MS5637 driver
 *
 *
 * 2017
 */

#include "mbed.h"
#include "ms5637.h"


float temperature;				// measured temperature
float pressure;					// measured pressure

uint32_t prom[7];  				// PROM calibration coefficients, prom[0] contains CRC-4 code
char cmd;						// current command


/** Constructor
 *
 *
 */
ms5637::ms5637(PinName sda, PinName scl)  : _i2c(sda, scl) {
        _i2c.frequency(400000);

}


/** Initializes MS5637 sensor and reads PROM data
 *
 *  @return none
 */
void ms5637::init(void) {

	char cmd = MS5637_CMD_RESET;

	// send RESET command
	_i2c.write(MS5637_ADDR_W, &cmd, 1);
	//pc.printf("MS5637 reset, %d\n\r");
	wait_ms(10);
	// load PROM coefficents
	loadPROM();
}


/** Reads MS5637 temperature
 *
 *  @param ADC TODO+++++++++++++++++++++++++++
 *  @return measured and calculated temperature in deg. C
 */
float ms5637::getTemperature(void){

	temperature = 0;

	// reads ADC
	uint32_t D2 = readADC(MS5637_CMD_ADC_D2);
	// calculates dT
	int64_t dT = D2 - ((int64_t) prom[5] << 8);
	// calculates temperature
	temperature = float((2000 + dT * (float)prom[6] / 8388608) / 100);

	// second order compensation
	float temperature2 = 0;
	if (temperature < 20) {
		temperature2 = (3*dT*dT)/8589934592;
	} else {
		temperature2 = (5 * dT * dT) / 274877906944;
	}
	temperature = temperature - temperature2;

	return temperature;

}


/** Reads MS5637 barometric pressure
 *
 *  @param ADC TODO+++++++++++++++++++++++++++
 *  @return measured, calculated and compensated barometric pressure in mbars
 */
float ms5637::getPressure(void){

	pressure = 0;

	// reads ADC temp and pressure
	uint32_t D1 = readADC(MS5637_CMD_ADC_D1);
	uint32_t D2 = readADC(MS5637_CMD_ADC_D2);
	// calculates dT
	int64_t dT = D2 - ((int64_t)prom[5] << 8);

	// calculates temperature in deg. C
	temperature = (2000 + dT *((float)prom[6]/8388608))/100;

	// calculates parameters
	int64_t p_off = (int64_t)((int64_t)prom[2]*131072) + (int64_t)((int64_t)(prom[4]*dT)/64);
	int64_t p_sens = (int64_t)((int64_t)prom[1]*65536) + (int64_t)(((int64_t)prom[3]*dT)/128);

	pressure = ((((((float)D1) * p_sens) / 2097152) - p_off) / 32768) / 100;

	/*
	// second order compensation
	float temperature2 = 0;
	if (temperature < 20) {
		temperature2 = (3 * dT * dT) / 8589934592;
	} else {
		temperature2 = (5 * dT * dT) / 274877906944;
	}
	temperature = temperature - temperature2;
    */


	return pressure;

}


//DEBUG
uint32_t ms5637::getCislo(void) {

	uint32_t D1 = 0;
	char adc_buf[3];
	adc_buf[0] = 0;
	adc_buf[1] = 0;
	adc_buf[2] = 0;

	cmd = 0x4A;
	_i2c.write(MS5637_ADDR_W, &cmd, 1);
	wait_ms(1000);

	cmd = 0x00;
	_i2c.write(MS5637_ADDR_W, &cmd, 1);
	wait_ms(2);
	_i2c.read(MS5637_ADDR_R, adc_buf, 3);

	D1 = (adc_buf[0] << 16) + (adc_buf[1] << 8) + (adc_buf[2]);

	return D1;

}






/** Reads calibration coefficients and CRC-4
 *
 *  @return none
 */
void ms5637::loadPROM(void) {

	cmd = MS5637_CMD_PROM_RD;
	char read_buf[2];

	for (int i = 0; i < 7; i++) {
		char address = cmd + i * 2;
		_i2c.write(MS5637_ADDR_W, &address, 1);
		_i2c.read(MS5637_ADDR_R, read_buf, 2);

		prom[i] = 256 * read_buf[0] + read_buf[1];

	}
}


/** Performs ADC conversion
 *
 *  @param mode
 *  @return 24bit result
 */
uint32_t ms5637::readADC(char mode) {

	cmd = MS5637_CMD_ADC_CONV;
	char adc_buf[3];
	uint32_t adc_data = 0;

	cmd += mode;
	_i2c.write(MS5637_ADDR_W, &cmd, 1);

	switch (mode & 0x0f) {
	case MS5637_CMD_ADC_256:
		wait_us(900);
		break;
	case MS5637_CMD_ADC_512:
		wait_ms(3);
		break;
	case MS5637_CMD_ADC_1024:
		wait_ms(4);
		break;
	case MS5637_CMD_ADC_2048:
		wait_ms(6);
		break;
	case MS5637_CMD_ADC_4096:
		wait_ms(10);
		break;
	}

	cmd = MS5637_CMD_ADC_READ;
	_i2c.write(MS5637_ADDR_W, &cmd, 1);
	_i2c.read(MS5637_ADDR_R, adc_buf, 3);

	adc_data = (adc_buf[0] << 16) + (adc_buf[1] << 8) + (adc_buf[2]);
	return adc_data;
}


/** Calculates CRC-4
 *
 *
 *  @return CRC-4 code
 */
unsigned char ms5637::crc4(unsigned int n_prom[]) {
    unsigned int n_rem;
    unsigned int crc_read;
    unsigned char n_bit;
    n_rem = 0x00;
    crc_read = n_prom[7];
    n_prom[7]=(0xFF00 & (n_prom[7]));
    for (int cnt = 0; cnt < 16; cnt++) {
            if (cnt%2 == 1) {
                n_rem ^= (unsigned short) ((n_prom[cnt>>1]) & 0x00FF);
            } else {
                n_rem ^= (unsigned short) (n_prom[cnt>>1]>>8);
            }
            for (n_bit = 8; n_bit > 0; n_bit--) {
                if (n_rem & (0x8000)) {
                    n_rem = (n_rem << 1) ^ 0x3000;
                } else {
                    n_rem = (n_rem << 1);
                }
            }
        }
    n_rem= (0x000F & (n_rem >> 12));
    n_prom[7]=crc_read;
    return (n_rem ^ 0x0);
}


/*
The CRC code is calculated and written in factory with the LSB byte in the prom n_prom[7] set to 0x00 (see
Coefficient table below). It is thus important to clear those bytes from the calculation buffer before proceeding
with the CRC calculation itself:
n_prom[7]=(0xFF00 & (n_prom[7])); //CRC byte is replaced by 0
As a simple test of the CRC code, the following coefficient table could be used:
unsigned int nprom[] = {0x3132,0x3334,0x3536,0x3738,0x3940,0x4142,0x4344,0x4500};
the resulting calculated CRC should be 0xB.

DB  15  14  13  12  11  10  9   8   7   6   5   4   3   2   1   0 
Addr
0               16 bit reserved for manufacturer
1               Coefficient 1 (16 bit unsigned)
2               Coefficient 2 (16 bit unsigned)
3               Coefficient 3 (16 bit unsigned)
4               Coefficient 4 (16 bit unsigned)
5               Coefficient 5 (16 bit unsigned)
6               Coefficient 6 (16 bit unsigned)
7                                   0   0   0   0     CRC(0x0)
*/    
/*   
    //Returns 0x0b as per AP520_004 
    C[0] = 0x3132;
    C[1] = 0x3334;
    C[2] = 0x3536;
    C[3] = 0x3738;
    C[4] = 0x3940;
    C[5] = 0x4142;
    C[6] = 0x4344;
    C[7] = 0x4546;
    n_crc = ms.crc4(C); // calculate the CRC
    pc.printf("testing CRC: 0x%x\n", n_crc);
*/



//********************************************************
//! @brief calculate temperature and pressure
//!
//! @return none
//********************************************************   
    /*
void ms5637::calcPT() {
    int32_t D2 = cmd_adc(MS5637_CMD_ADC_D2 + MS5637_CMD_ADC_4096); // read D2
    int32_t D1 = cmd_adc(MS5637_CMD_ADC_D1 + MS5637_CMD_ADC_4096); // read D1
    int64_t dT = D2 - ((uint64_t)C[5] << 8);
    int64_t OFF  = ((uint32_t)C[2] << 17) + ((dT * (C[4]) >> 6));     //was  OFF  = (C[2] << 17) + dT * C[4] / (1 << 6);
    int64_t SENS = ((uint32_t)C[1] << 16) + ((dT * (C[3]) >> 7));     //was  SENS = (C[1] << 16) + dT * C[3] / (1 << 7);
    //T = (2000 + (((uint64_t)dT * C[6]) / (float)(1 << 23))) / 100;
    T=(2000+(dT*C[6])/8388608)/100;
    //int32_t TEMP = 2000 + (int64_t)dT * (int64_t)C[6] / (int64_t)(1 << 23);
    int32_t TEMP = 2000 + (int64_t)dT * (int64_t)(C[6] >> 23);
    if(TEMP < 2000) { // if temperature lower than 20 Celsius
        float T1 = (TEMP - 2000) * (TEMP - 2000);
        int64_t OFF1  = (61 * T1) / 16;
        int64_t SENS1 = (29 * T1) / 16;

        if(TEMP < -1500) { // if temperature lower than -15 Celsius
            T1 = (TEMP + 1500) * (TEMP + 1500);
            OFF1  += 17 * T1;
            SENS1 += 9 * T1 ;
        } 
        OFF -= OFF1;
        SENS -= SENS1;
        T = (float)TEMP / 100; 
    }
//    int64_t P1 = ((((int64_t)D1 * SENS) >> 21) - OFF) >> 15;   
    //P = ((((int64_t)D1 * SENS ) >> 21) - OFF) / (double) (1 << 15) / 100.0;
    P=(D1*SENS/2097152-OFF)/3276800;
}
*/



