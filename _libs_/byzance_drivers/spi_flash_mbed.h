#ifndef SPI_FLASH_MBED_H
#define SPI_FLASH_MBED_H
 
#include "mbed.h"

/*
#ifndef SPIFLASH_NAME
#error "Define type of FLASH memory in macro SPIFLASH_NAME (e.g. N25Q065A)"
#endif
*/

/*
FLASH SIZE
*/
//#if SPIFLASH_NAME == N25Q64A
#define SPIFLASH_SIZE             (uint32_t)8388608
#define SPIFLASH_SECTORS          (uint32_t)128
#define SPIFLASH_SECTOR_SIZE      (uint32_t)65536
#define SPIFLASH_SUBSECTORS       (uint32_t)2048
#define SPIFLASH_SUBSECTOR_SIZE   (uint32_t)4096
#define SPIFLASH_PAGES            (uint32_t)32768
#define SPIFLASH_PAGE_SIZE        (uint32_t)256
#define SPIFLASH_OTP_BYTES        (uint32_t)64
//#endif

/*
COMPATIBLE COMMANDS
*/

// datasheet page 55/154, table 13
// http://docs-europe.electrocomponents.com/webdocs/0f7f/0900766b80f7f8aa.pdf

#define SPIFLASH_WRSR			0x01 // Write Status Register
#define SPIFLASH_PP				0x02 // Page Program
#define SPIFLASH_READ			0x03 // Read Data Bytes
#define SPIFLASH_WRDI			0x04 // Write Disable
#define SPIFLASH_RDSR			0x05 // Read Status Register
#define SPIFLASH_WREN			0x06 // Write Enable

#define SPIFLASH_FAST_READ		0x0b // Read Data Bytes at Higher Speed

#define SPIFLASH_QIEFP			0x12 // Quad Input Extended Fast Program

#define SPIFLASH_SSE			0x20 // Sub Sector Erase
#define SPIFLASH_BE				0xC7 // Bulk Erase
#define SPIFLASH_SE				0xD8 // Sector Erase
#define SPIFLASH_RDID			0x9F // Read Identification
 
/**
* Class to write/read from SPIFLASH serial flash memory
*
* No write restrictions are implemented, the memory also should not
* have write restrictions enabled, this is factory default.
*/
class SPIFLASH {
public:
 
/** Constructor
*
* @param mosi - Mosi pin to be used
* @param miso - Miso pin to be used
* @param sclk - Sclk pin to be used
* @param cs - CS pin to be used
*/
SPIFLASH(PinName mosi, PinName miso, PinName sclk, PinName cs, uint32_t frequency);
 
/** Checks if communication with the device functions
*
* @return none
*/
void get_jedec_id(char *manID, char *memType, char *memCap);
 
/** Read a number of memory locations
*
* Take into account reading will stay within the page (256B) the address is in
*
* @param address - start address to read from
* @param buffer - char array to read the data into
* @param length - number of samples to read
*/
void read(int address, char *buffer, int length);
 
/** Write a number of memory locations
*
* Take into account writing will stay within the page (256B) the address is in
*
* @param address - start address to write to
* @param buffer - char array to read the data from
* @param length - number of samples to write
* @param block - true (default) to block until writing is finished 
*/
void write(int address, char *buffer, int length, bool block = true);
 
/** Erase a subsector (4KB)
*
* @param address - address in the sector that needs to be erased 
* @param block - true (default) to block until erasing is finished 
*/
void eraseSubsector(int address, bool block = true);
 
/** Erase a sector (64KB)
*
* @param address - address in the block that needs to be erased 
* @param block - true (default) to block until erasing is finished 
*/
void eraseSector(int address, bool block = true);
 
/** Erase the entire chip
* 
* @param block - true (default) to block until erasing is finished 
*/
void eraseChip(bool block = true);
 
/** Check if writing/erasing is being performed
*
* @return - true if busy, false if idle
*/
bool isBusy( void );

void setWriteEnable( void );

/*
uint32_t getSize(void);
uint32_t getSectors(void);
uint32_t getSectorSize(void);
uint32_t getSubsectors(void);
uint32_t getSubsectorSize(void);
uint32_t getPages(void);
uint32_t getPageSize(void);
uint32_t getOTPbytes(void);
*/
 
private:

char getStatus( void );

SPI flash_spi;
DigitalOut flash_cs;
  
};
  
#endif
