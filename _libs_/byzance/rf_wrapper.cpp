/*
 * Copyright (c) 2016 ARM Limited. All rights reserved.
 */

#include "rf_wrapper.h"
#include "mbed_interface.h"

// Must be defined for next preprocessor tests to work
#define ATMEL       0
#define MCR20       1
#define NCS36510    2
#define SPIRIT1     3 


#if !defined(ATMEL_SPI_MOSI)
#define ATMEL_SPI_MOSI   X14//D11
#endif
#if !defined(ATMEL_SPI_MISO)
#define ATMEL_SPI_MISO   X12//D12
#endif
#if !defined(ATMEL_SPI_SCLK)
#define ATMEL_SPI_SCLK   X10//D13
#endif
#if !defined(ATMEL_SPI_CS)
#define ATMEL_SPI_CS     X08//D10
#endif
#if !defined(ATMEL_SPI_RST)
#define ATMEL_SPI_RST    X00//D5
#endif
#if !defined(ATMEL_SPI_SLP)
#define ATMEL_SPI_SLP    X02//D7
#endif
#if !defined(ATMEL_SPI_IRQ)
#define ATMEL_SPI_IRQ    X03//D9
#endif
#if !defined(ATMEL_I2C_SDA)
#define ATMEL_I2C_SDA   X13// D14
#endif
#if !defined(ATMEL_I2C_SCL)
#define ATMEL_I2C_SCL   X15// D15
#endif

#include "NanostackRfPhyAtmel.h"
NanostackRfPhyAtmel rf_phy(ATMEL_SPI_MOSI, ATMEL_SPI_MISO, ATMEL_SPI_SCLK, ATMEL_SPI_CS,
                           ATMEL_SPI_RST, ATMEL_SPI_SLP, ATMEL_SPI_IRQ, ATMEL_I2C_SDA, ATMEL_I2C_SCL);


extern "C" int8_t rf_device_register()
{
	uint8_t my_mac[8];
	mbed_mac_address((char *)my_mac);
	rf_phy.set_mac_address(my_mac);
    return rf_phy.rf_register();
}

extern "C" void rf_read_mac_address(uint8_t *mac)
{
    rf_phy.get_mac_address(mac);
}
