/*
 * I2CWrapper.h
 *
 *  Created on: 14. 12. 2017
 *      Author: martin
 */

#ifndef I2CWRAPPER_H_
#define I2CWRAPPER_H_
#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"


/**
 * @brief Class that helps communicating over I2C
 *
 */
class I2CWrapper:public I2C{
public:
	/**
	 * I2CWrapper constructor
	 *
	 * @param sda I2C SDA pin
	 * @param scl I2C SCL pin
	 * @param address I2C address of device
	 *
	 * @return 0 on success, non-0 on fail
	 */
	I2CWrapper(PinName sda, PinName scl,uint8_t address);

	/**
	 * Write value to register.
	 *
	 *  @param reg register to write in
	 *  @param val value to write
	 *
	 *  @return 0 on success, non-0 on fail
	 */
	int write_reg(uint8_t reg, uint8_t val);

	/**
	 * Write multiple values to registers.
	 *
	 * @param reg device register to start from
	 * @param val pointer to array with values to write
	 * @param size number of bytes to write
	 *
	 * @return 0 on success, non-0 on fail
	 */
	int write_reg(uint8_t reg, uint8_t *val, uint16_t size);

	/**
	 * Read register.
	 *
	 * @param reg register to read
	 * @param val pointer to the byte to read data in to
	 *
	 * @return 0 on success, non-0 on fail
	 */
	int read_reg(uint8_t reg, uint8_t *val);

	/**
	 * Read multiple registers.
	 *
	 * @param reg register to start reading from
	 * @param val pointer to the byte array to read data in to
	 * @param size mumber of bytes to read
	 *
	 * @return 0 on success, non-0 on fail
	 */
	int read_reg(uint8_t reg, uint8_t *val, uint16_t size);

	/**
	 * Write bit of the register.
	 *
	 * @param reg register to write in
	 * @param bit bit to write (0 - 7)
	 * @param val value to write (1/0)
	 *
	 * @return 0 on success, non-0 on fail
	 */
	int write_bit(uint8_t reg, uint8_t bit, bool val);

	/**
	 * Read bit of the register
	 *
	 * @param reg register to read from
	 * @param bit bit to read (0 - 7)
	 * @param *val pointer to the bit to read data in
	 *
	 * @return 0 on success, non-0 on fail
	 */
	int read_bit(uint8_t reg, uint8_t bit, bool *val);

	/**
	 * Try all addresses on I2C bus and print results to stdio.
	 */
	int search();
protected:
	uint8_t _address;
};



#endif /* I2CWRAPPER_H_ */
