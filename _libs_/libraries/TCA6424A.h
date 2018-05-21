// I2Cdev library collection - TCA6424A I2C device class header file
// Based on Texas Instruments TCA6424A datasheet, 9/2010 (document SCPS193B)
// 7/31/2011 by Jeff Rowberg <jeff@rowberg.net>
// Updates should (hopefully) always be available at https://github.com/jrowberg/i2cdevlib
//
// Changelog:
//     2011-07-31 - initial release

/* ============================================
I2Cdev device library code is placed under the MIT license
Copyright (c) 2011 Jeff Rowberg

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
===============================================
*/

#ifndef _TCA6424A_H_
#define _TCA6424A_H_

#include "mbed.h"
#include "stdint.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#define TCA6424A_ADDRESS_ADDR_LOW   0x22 // address pin low (GND)
#define TCA6424A_ADDRESS_ADDR_HIGH  0x23 // address pin high (VCC)
#define TCA6424A_DEFAULT_ADDRESS    TCA6424A_ADDRESS_ADDR_LOW

#define TCA6424A_RA_INPUT0          0x00
#define TCA6424A_RA_INPUT1          0x01
#define TCA6424A_RA_INPUT2          0x02
#define TCA6424A_RA_OUTPUT0         0x04
#define TCA6424A_RA_OUTPUT1         0x05
#define TCA6424A_RA_OUTPUT2         0x06
#define TCA6424A_RA_POLARITY0       0x08
#define TCA6424A_RA_POLARITY1       0x09
#define TCA6424A_RA_POLARITY2       0x0A
#define TCA6424A_RA_CONFIG0         0x0C
#define TCA6424A_RA_CONFIG1         0x0D
#define TCA6424A_RA_CONFIG2         0x0E

#define TCA6424A_AUTO_INCREMENT     0x80

#define TCA6424A_LOW                0
#define TCA6424A_HIGH               1

#define TCA6424A_POLARITY_NORMAL    0
#define TCA6424A_POLARITY_INVERTED  1

#define TCA6424A_OUTPUT             0
#define TCA6424A_INPUT              1

#define TCA6424A_P00                0
#define TCA6424A_P01                1
#define TCA6424A_P02                2
#define TCA6424A_P03                3
#define TCA6424A_P04                4
#define TCA6424A_P05                5
#define TCA6424A_P06                6
#define TCA6424A_P07                7
#define TCA6424A_P10                8
#define TCA6424A_P11                9
#define TCA6424A_P12                10
#define TCA6424A_P13                11
#define TCA6424A_P14                12
#define TCA6424A_P15                13
#define TCA6424A_P16                14
#define TCA6424A_P17                15
#define TCA6424A_P20                16
#define TCA6424A_P21                17
#define TCA6424A_P22                18
#define TCA6424A_P23                19
#define TCA6424A_P24                20
#define TCA6424A_P25                21
#define TCA6424A_P26                22
#define TCA6424A_P27                23


/**
 * @brief Driver for TCA6424A 24-bit I2C IO pin expander.
 *
 */
class TCA6424A {
    public:
		/** Default constructor, uses default I2C address.
		 * @see TCA6424A_DEFAULT_ADDRESS
		 */
        TCA6424A();

        /** Specific address constructor.
         * @param address I2C address
         * @see TCA6424A_DEFAULT_ADDRESS
         * @see TCA6424A_ADDRESS_ADDR_LOW
         * @see TCA6424A_ADDRESS_ADDR_HIGH
         */
        TCA6424A(uint8_t address);
        
        /** Power on and prepare for general usage.
         * The TCA6424A I/O expander requires no preparation after power-on. All pins
         * will be default to INPUT mode, and the device is ready for usage immediately.
         * This is an empty function for consistency and/or future expansion.
         */
        void initialize(PinName sda, PinName scl);

        /** Verify the I2C connection.
         * Make sure the device is connected and responds as expected.
         * @return True if connection is valid, false otherwise
         */
        bool testConnection();
        
        /** Get a single INPUT pin's logic level.
         * @return Pin logic level (0 or 1)
         */
        bool readPin(uint16_t pin);

        /** Get all pin logic levels from one bank.
         * @param bank Which bank to read (0/1/2 for P0*, P1*, P2* respectively)
         * @return 8 pins' logic levels (0 or 1 for each pin)
         */
        uint8_t readBank(uint8_t bank);

        /** Get all pin logic levels from all banks.
         * Reads into single 3-byte data container.
         * @param banks Container for all bank's pin values (P00-P27)
         */
        bool readAll(uint8_t *banks);

        /** Get all pin logic levels from all banks.
         * Reads into individual 1-byte containers.
         * @param bank0 Container for Bank 0's pin values (P00-P07)
         * @param bank1 Container for Bank 1's pin values (P10-P17)
         * @param bank2 Container for Bank 2's pin values (P20-P27)
         */
        bool readAll(uint8_t *bank0, uint8_t *bank1, uint8_t *bank2);

        /** Get a single OUTPUT pin's setting.
         * Note that this returns the level set in the flip-flop, and does not
         * necessarily represent the actual logic level present at the pin.
         * @return Pin output setting (0 or 1)
         */
        bool getPinOutputLevel(uint16_t pin);

        /** Get all pin output settings from one bank.
         * Note that this returns the level set in the flip-flop, and does not
         * necessarily represent the actual logic level present at the pin.
         * @param bank Which bank to read (0/1/2 for P0*, P1*, P2* respectively)
         * @return 8 pins' output settings (0 or 1 for each pin)
         */
        uint8_t getBankOutputLevel(uint8_t bank);

        /** Get all pin output settings from all banks.
         * Reads into single 3-byte data container.
         * @param banks Container for all bank's pin values (P00-P27)
         */
        void getAllOutputLevel(uint8_t *banks);

        /** Get all pin output settings from all banks.
         * Reads into individual 1-byte containers. Note that this returns the level
         * set in the flip-flop, and does not necessarily represent the actual logic
         * level present at the pin.
         * @param bank0 Container for Bank 0's pin values (P00-P07)
         * @param bank1 Container for Bank 1's pin values (P10-P17)
         * @param bank2 Container for Bank 2's pin values (P20-P27)
         */
        void getAllOutputLevel(uint8_t *bank0, uint8_t *bank1, uint8_t *bank2);

        /** Set a single OUTPUT pin's logic level.
         * @param pin Which pin to write (0-23)
         * @param value New pin output logic level (0 or 1)
         */
        void writePin(uint16_t pin, bool value);

        /** Set all OUTPUT pins' logic levels in one bank.
         * @param bank Which bank to write (0/1/2 for P0*, P1*, P2* respectively)
         * @param value New pins' output logic level (0 or 1 for each pin)
         */
        void writeBank(uint8_t bank, uint8_t value);

        /** Set all OUTPUT pins' logic levels in all banks.
         * @param banks All pins' new logic values (P00-P27) in 3-byte array
         */
        void writeAll(uint8_t *banks);

        /** Set all OUTPUT pins' logic levels in all banks.
         * @param bank0 Bank 0's new logic values (P00-P07)
         * @param bank1 Bank 1's new logic values (P10-P17)
         * @param bank2 Bank 2's new logic values (P20-P27)
         */
        void writeAll(uint8_t bank0, uint8_t bank1, uint8_t bank2);


        /** Get a single pin's polarity (normal/inverted) setting.
         * @return Pin polarity setting (0 or 1)
         */
        bool getPinPolarity(uint16_t pin);

        /** Get all pin polarity (normal/inverted) settings from one bank.
         * @param bank Which bank to read (0/1/2 for P0*, P1*, P2* respectively)
         * @return 8 pins' polarity settings (0 or 1 for each pin)
         */
        uint8_t getBankPolarity(uint8_t bank);

        /** Get all pin polarity (normal/inverted) settings from all banks.
         * Reads into single 3-byte data container.
         * @param banks Container for all bank's pin values (P00-P27)
         */
        void getAllPolarity(uint8_t *banks);

        /** Get all pin polarity (normal/inverted) settings from all banks.
         * Reads into individual 1-byte containers.
         * @param bank0 Container for Bank 0's pin values (P00-P07)
         * @param bank1 Container for Bank 1's pin values (P10-P17)
         * @param bank2 Container for Bank 2's pin values (P20-P27)
         */
        void getAllPolarity(uint8_t *bank0, uint8_t *bank1, uint8_t *bank2);

        /** Set a single pin's polarity (normal/inverted) setting.
         * @param pin Which pin to write (0-23)
         * @param polarity New pin polarity setting (0 or 1)
         */
        void setPinPolarity(uint16_t pin, bool polarity);

        /** Set all pin polarity (normal/inverted) settings in one bank.
         * @param bank Which bank to write (0/1/2 for P0*, P1*, P2* respectively)
         * @return New pins' polarity settings (0 or 1 for each pin)
         */
        void setBankPolarity(uint8_t bank, uint8_t polarity);

        /** Set all pin polarity (normal/inverted) settings in all banks.
         * @param banks All pins' new logic values (P00-P27) in 3-byte array
         */
        void setAllPolarity(uint8_t *banks);

        /** Set all pin polarity (normal/inverted) settings in all banks.
         * @param bank0 Bank 0's new polarity values (P00-P07)
         * @param bank1 Bank 1's new polarity values (P10-P17)
         * @param bank2 Bank 2's new polarity values (P20-P27)
         */
        void setAllPolarity(uint8_t bank0, uint8_t bank1, uint8_t bank2);

        // CONFIG* registers (xCh - xEh)

        /** Get a single pin's direction (I/O) setting.
         * @return Pin direction setting (0 or 1)
         */
        bool getPinDirection(uint16_t pin);

        /** Get all pin direction (I/O) settings from one bank.
         * @param bank Which bank to read (0/1/2 for P0*, P1*, P2* respectively)
         * @return 8 pins' direction settings (0 or 1 for each pin)
         */
        uint8_t getBankDirection(uint8_t bank);

        /** Get all pin direction (I/O) settings from all banks.
         * Reads into single 3-byte data container.
         * @param banks Container for all bank's pin values (P00-P27)
         */
        void getAllDirection(uint8_t *banks);

        /** Get all pin direction (I/O) settings from all banks.
         * Reads into individual 1-byte containers.
         * @param bank0 Container for Bank 0's pin values (P00-P07)
         * @param bank1 Container for Bank 1's pin values (P10-P17)
         * @param bank2 Container for Bank 2's pin values (P20-P27)
         */
        void getAllDirection(uint8_t *bank0, uint8_t *bank1, uint8_t *bank2);

        /** Set a single pin's direction (I/O) setting.
         * @param pin Which pin to write (0-23)
         * @param direction Pin direction setting (0 or 1)
         */
        void setPinDirection(uint16_t pin, bool direction);

        /** Set all pin direction (I/O) settings in one bank.
         * @param bank Which bank to read (0/1/2 for P0*, P1*, P2* respectively)
         * @param direction New pins' direction settings (0 or 1 for each pin)
         */
        void setBankDirection(uint8_t bank, uint8_t direction);

        /** Set all pin direction (I/O) settings in all banks.
         * @param banks All pins' new direction values (P00-P27) in 3-byte array
         */
        void setAllDirection(uint8_t *banks);

        /** Set all pin direction (I/O) settings in all banks.
         * @param bank0 Bank 0's new direction values (P00-P07)
         * @param bank1 Bank 1's new direction values (P10-P17)
         * @param bank2 Bank 2's new direction values (P20-P27)
         */
        void setAllDirection(uint8_t bank0, uint8_t bank1, uint8_t bank2);

    private:

        int8_t	_read_bit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t *data);
        bool	_write_bit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t data);

        int8_t	_read_byte(uint8_t devAddr, uint8_t regAddr, uint8_t *data);
        bool	_write_byte(uint8_t devAddr, uint8_t regAddr, uint8_t data);

        int8_t	_read_bytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t *data);
        bool	_write_bytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t* data);

        uint8_t _addr;
        uint8_t _buffer[3];

        I2C*	_i2c;
};

#endif /* _TCA6424A_H_ */
