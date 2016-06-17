#include "spi_flash_mbed.h"
 
SPIFLASH::SPIFLASH(PinName mosi, PinName miso, PinName sclk, PinName cs, uint32_t frequency):flash_spi(mosi, miso, sclk), flash_cs(cs) {
    flash_spi.format(8,3);

    flash_cs=1;
    flash_spi.frequency(frequency);
}
 
void SPIFLASH::get_jedec_id(char *manID, char *memType, char *memCap) {
	char b1, b2, b3;

	flash_cs=0;
    flash_spi.write(SPIFLASH_RDID);
    b1 = flash_spi.write(0x00);
    b2 = flash_spi.write(0x00);
    b3 = flash_spi.write(0x00);
    flash_cs=1;
    
    *manID = b1;
    *memType = b2;
    *memCap = b3;
    
    //wait_ms(100);

}
 
void SPIFLASH::read(int address, char *buffer, int length) {
    flash_cs=0;
    flash_spi.write(SPIFLASH_READ);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
    for (int i = 0; i<length; i++)
        buffer[i]=flash_spi.write(0x00);
    flash_cs=1;
    //wait_ms(10);
}
 
void SPIFLASH::write(int address, char *buffer, int length, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(SPIFLASH_PP);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
    
    for (int i = 0; i<length; i++)
        flash_spi.write(buffer[i]);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());

    //wait_ms(10);
}
 
void SPIFLASH::eraseSubsector(int address, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(SPIFLASH_SSE);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());

    //wait_ms(10);
}
 
void SPIFLASH::eraseSector(int address, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(SPIFLASH_SE);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());
}
 
void SPIFLASH::eraseChip(bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(SPIFLASH_BE);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());
}
 
void SPIFLASH::setWriteEnable( void ) {
    flash_cs=0;
    flash_spi.write(SPIFLASH_WREN);
    flash_cs=1;
}
 
char SPIFLASH::getStatus( void ) {
    flash_cs=0;
    flash_spi.write(SPIFLASH_RDSR);
    
    char retval = flash_spi.write(0);
    flash_cs=1;
    return retval;
}
 
bool SPIFLASH::isBusy( void ) {
    char retval = getStatus();
    retval = retval & 0x01;
    return retval;
}

/*
uint32_t SPIFLASH::getSize(void){
	return SPIFLASH_SIZE;
}

uint32_t SPIFLASH::getSectors(void){
	return SPIFLASH_SECTORS;
}

uint32_t SPIFLASH::getSectorSize(void){
	return SPIFLASH_SECTOR_SIZE;
}

uint32_t SPIFLASH::getSubsectors(void){
	return SPIFLASH_SUBSECTORS;
}

uint32_t SPIFLASH::getSubsectorSize(void){
	return SPIFLASH_SUBSECTOR_SIZE;
}

uint32_t SPIFLASH::getPages(void){
	return SPIFLASH_PAGES;
}

uint32_t SPIFLASH::getPageSize(void){
	return SPIFLASH_PAGE_SIZE;
}

uint32_t SPIFLASH::getOTPbytes(void){
	return SPIFLASH_OTP_BYTES;
}
*/
