/*
 * PCA9536.h
 *
 *  Created on: 18. 10. 2017
 *      Author: martin
 */

#ifndef PCA9536_H_
#define PCA9536_H_

#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"

#define PCA9536_ADDR 				0x82

#define PCA9536_PINS 				4

#define PCA9536_REG_INPUT 			0x00
#define PCA9536_REG_OUTPUT 			0x01
#define PCA9536_REG_POLARITY 		0x02
#define PCA9536_REG_CONFIGURATION 	0x03


/**
 * @brief Driver for PCA9536 4-bit I2C IO pin expander.
 */
class PCA9536{
	public:
		PCA9536(PinName sda, PinName scl);

		/*
		 * all funtions has the same return codes
		 *
		 *  0 		OK
		 * -2 		invalid pin
		 * other 	inherted from I2C library
		 */

		/**
		 * Set port as input.
		 *
		 * @return 0 on success; non-0 on fail
		 */
		int set_all_inputs();

		/**
		 * Set port as output.
		 *
		 * @return 0 on success; non-0 on fail
		 */
		int set_all_outputs();

		/**
		 * Set pin as output.
		 *
		 * @param pin pin number to set as output (0 - 3)
		 *
		 * @return 0 on success; -2 on invalid pin; non-0 on fail
		 */
		int set_output(uint8_t pin);

		/**
		 * Set pin as input.
		 *
		 * @param pin pin number to set (0 - 3)
		 *
		 * @return 0 on success; -2 on invalid pin; non-0 on fail
		 */
		int set_input(uint8_t pin);

		/**
		 * Set port value.
		 *
		 * @param value value to set on port (0 - F)
		 *
		 * @return 0 on success; non-0 on fail
		 */
		int set_value(uint8_t value);

		/**
		 * Set pin value.
		 *
		 * @param pin pin number to set (0 - 3)
		 * @param pin value to set (0 or 1)
		 *
		 * @return 0 on success; -2 on invalid pin; non-0 on fail
		 *
		 */
		int set_value(uint8_t pin, uint8_t value);

		/**
		 * Get port value.
		 *
		 * @param value pointer to byte to read the value in to
		 *
		 * @return 0 on success; non-0 on fail
		 */
		int get_value(uint8_t *value);

		/**
		 * Get pin value.
		 *
		 * @param pin pin to read
		 * @param value pointer to byte to read the value in to
		 *
		 * @return 0 on success; -2 on invalid pin; non-0 on fail
		 */
		int get_value(uint8_t pin, uint8_t *value);
	protected:
	    I2C     _i2c;

	    //write val to reg
	    int _write_reg(uint8_t reg, uint8_t val);

	    //read val from reg
	    int _read_reg(uint8_t reg, uint8_t *val);
};


#endif /* PCA9536_H_ */
