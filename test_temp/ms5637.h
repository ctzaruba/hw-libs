#ifndef MS5637H
#define MS5637_H

#include "mbed.h"

// Macros
#define MS5637_ADDR_W 		0xEC // Address for write
#define MS5637_ADDR_R 		0xED // Address for read
#define MS5637_CMD_RESET 	0x1E // Reset command
#define MS5637_CMD_PROM_RD 	0xA0 // PROM read command
#define MS5637_CMD_ADC_READ 0x00 // ADC read command
#define MS5637_CMD_ADC_CONV 0x40 // ADC conversion command

#define MS5637_CMD_ADC_D1 	0x00 // ADC D1 conversion
#define MS5637_CMD_ADC_D2 	0x10 // ADC D2 conversion

#define MS5637_CMD_ADC_256 	0x00 // ADC OSR=256
#define MS5637_CMD_ADC_512 	0x02 // ADC OSR=512
#define MS5637_CMD_ADC_1024 0x04 // ADC OSR=1024
#define MS5637_CMD_ADC_2048 0x06 // ADC OSR=2048
#define MS5637_CMD_ADC_4096 0x08 // ADC OSR=4096

/** Create ms5637 controller class
 *
 * @param ms5637 class
 *
 */
class ms5637 {

public:
	/** Creates a MS5637 object using the specified I2C object
	 *
	 * @param I2C object to communicate with
	 */
	ms5637(PinName sda, PinName scl);

	/** Initializes the MS5637 and reads PROM coefficients
	 *
	 *  @param NONE
	 */
	void init(void);

	/** Reads and calculates temperature
	 *
	 *  @param NONE
	 *  @return temperature in deg. C
	 */
	float getTemperature(void);

	/** Reads and calculates compensated barometric pressure
	 *
	 *  @param NONE
	 *  @return compensated barometric pressure in mbars
	 */
	float getPressure(void);


	//DEBUG
	uint32_t getCislo(void);



private:
	void loadPROM(void);
	uint32_t readADC(char mode);
	unsigned char crc4(unsigned n_prom[]);

protected:
	I2C _i2c;

};
#endif
