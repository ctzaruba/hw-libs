/*
 * Copyright (c) 2016 ARM Limited. All rights reserved.
 */

#include "rf_wrapper.h"

// Must be defined for next preprocessor tests to work
#define ATMEL       0
#define MCR20       1
#define NCS36510    2
#define SPIRIT1     3 


#if !defined(ATMEL_SPI_MOSI)
#define ATMEL_SPI_MOSI   RF_SPI4_MOSI//D11 X14
#endif
#if !defined(ATMEL_SPI_MISO)
#define ATMEL_SPI_MISO   RF_SPI4_MISO//D12 X12
#endif
#if !defined(ATMEL_SPI_SCLK)
#define ATMEL_SPI_SCLK   RF_SPI4_SCK//D13 X10
#endif
#if !defined(ATMEL_SPI_CS)
#define ATMEL_SPI_CS     RF_SPI4_NSS//D10 X08
#endif
#if !defined(ATMEL_SPI_RST)
#define ATMEL_SPI_RST    RF_RST//D5 X00
#endif
#if !defined(ATMEL_SPI_SLP)
#define ATMEL_SPI_SLP    RF_SLP_TR//D7	X02
#endif
#if !defined(ATMEL_SPI_IRQ)
#define ATMEL_SPI_IRQ    RF_IRQ//D9 X04
#endif
#if !defined(ATMEL_I2C_SDA)
#define ATMEL_I2C_SDA   RF_I2C2_SDA// D14
#endif
#if !defined(ATMEL_I2C_SCL)
#define ATMEL_I2C_SCL   RF_I2C2_SCL// D15
#endif

#include "NanostackRfPhyAtmel.h"
//NanostackRfPhyAtmel rf_phy(RF_SPI4_MOSI, RF_SPI4_MISO, RF_SPI4_SCK, RF_SPI4_NSS,
//		RF_RST, RF_SLP_TR, RF_IRQ, RF_I2C2_SDA, RF_I2C2_SCL);

NanostackRfPhyAtmel rf_phy(RF_SPI4_MOSI, RF_SPI4_MISO, RF_SPI4_SCK, RF_SPI4_NSS,
		RF_RST, RF_SLP_TR, RF_IRQ, RF_I2C2_SDA, RF_I2C2_SCL);

extern "C" int8_t rf_device_register()
{
	uint8_t mac[6]={0xfa,0xfa,0xfe,0xfa,0xfa,0xfe};
	rf_phy.set_mac_address(mac);
    return rf_phy.rf_register();
}

extern "C" void rf_read_mac_address(uint8_t *mac)
{
    rf_phy.get_mac_address(mac);
}
