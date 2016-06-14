#ifndef N25Q064A_H
#define N25Q064A_H
 
#include "mbed.h"
 
#define N25Q064A_WRITE_STATUS  0x01
#define N25Q064A_WRITE         0x02
#define N25Q064A_READ          0x03
#define N25Q064A_RDSR          0x05
#define N25Q064A_WREN          0x06
#define N25Q064A_SECTOR_ERASE  0x20
#define N25Q064A_CHIP_ERASE    0xC7
#define N25Q064A_BLOCK_ERASE   0xD8
#define N25Q064A_JEDEC         0x9F
 
/**
* Class to write/read from N25Q064A serial flash memory
*
* This class is used for binary access, for file system access
* there is N25Q064A_USBFileSystem.
*
* No write restrictions are implemented, the memory also should not
* have write restrictions enabled, this is factory default.
*/
class N25Q064A {
public:
 
/** Constructor
*
* @param mosi - Mosi pin to be used
* @param miso - Miso pin to be used
* @param sclk - Sclk pin to be used
* @param cs - CS pin to be used
*/
N25Q064A(PinName mosi, PinName miso, PinName sclk, PinName cs);
 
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
 
/** Erase a sector (4KB)
*
* @param address - address in the sector that needs to be erased 
* @param block - true (default) to block until erasing is finished 
*/
void eraseSector(int address, bool block = true);
 
/** Erase a block (64KB)
*
* @param address - address in the block that needs to be erased 
* @param block - true (default) to block until erasing is finished 
*/
void eraseBlock(int address, bool block = true);
 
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
 
private:
 
char getStatus( void );

 
SPI flash_spi;
DigitalOut flash_cs;
  
};
  
#endif
