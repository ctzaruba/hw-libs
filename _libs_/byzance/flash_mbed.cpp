#include "flash_mbed.h"
 
N25Q064A::N25Q064A(PinName mosi, PinName miso, PinName sclk, PinName cs):flash_spi(mosi, miso, sclk), flash_cs(cs) {
    flash_spi.format(8,3);

    flash_cs=1;
    flash_spi.frequency(64000000);
}
 
void N25Q064A::get_jedec_id(char *manID, char *memType, char *memCap) {
	char b1, b2, b3;

	flash_cs=0;
    flash_spi.write(0x9F);
    b1 = flash_spi.write(0x00);
    b2 = flash_spi.write(0x00);
    b3 = flash_spi.write(0x00);
    flash_cs=1;
    
    *manID = b1;
    *memType = b2;
    *memCap = b3;
    
    //wait_ms(100);

}
 
void N25Q064A::read(int address, char *buffer, int length) {
    flash_cs=0;
    flash_spi.write(N25Q064A_READ);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
    for (int i = 0; i<length; i++)
        buffer[i]=flash_spi.write(0x00);
    flash_cs=1;
    //wait_ms(10);
}
 
void N25Q064A::write(int address, char *buffer, int length, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(N25Q064A_WRITE);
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
 
void N25Q064A::eraseSector(int address, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(N25Q064A_SECTOR_ERASE);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());

    //wait_ms(10);
}
 
void N25Q064A::eraseBlock(int address, bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(N25Q064A_BLOCK_ERASE);
    flash_spi.write(address>>16);
    flash_spi.write(address>>8);
    flash_spi.write(address);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());
}
 
void N25Q064A::eraseChip(bool block) {
    setWriteEnable();
    flash_cs=0;
    flash_spi.write(N25Q064A_CHIP_ERASE);
     
    flash_cs=1;
    
    if (block)
        while(isBusy());
}
 
void N25Q064A::setWriteEnable( void ) {
    flash_cs=0;
    flash_spi.write(N25Q064A_WREN);
    flash_cs=1;
}
 
char N25Q064A::getStatus( void ) {
    flash_cs=0;
    flash_spi.write(N25Q064A_RDSR);
    
    char retval = flash_spi.write(0);
    flash_cs=1;
    return retval;
}
 
bool N25Q064A::isBusy( void ) {
    char retval = getStatus();
    retval = retval & 0x01;
    return retval;
}
