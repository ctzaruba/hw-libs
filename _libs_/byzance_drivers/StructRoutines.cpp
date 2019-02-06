#include "StructRoutines.h"

// TODO: add bootloader - interface bootloader_print
REGISTER_DEBUG(StructRoutines);

/*
 * @return 0 - not empty
 * @return 1 - empty
 *
 */
bool struct_is_empty(void *data, uint32_t size){

	uint32_t i = 0;
	uint32_t x = 0;

	// how many bytes from struct are 0xFF
	for(i=0; i<size; i++){
		// increments x everytime byte of structure equals 0xFF (clean FLASH) or 0x00 (clean RAM)
		if((((uint8_t*)data)[i] == 0xFF) || (((uint8_t*)data)[i] == 0x00)){
			x++;
		}
	}

	if(x==size){
		return 1;
	}

	return 0;
}

void struct_clean(void *data, uint32_t size){
	for(uint32_t i=0; i<size; i++){
		((uint8_t*)data)[i] = 0x00;
	}
}

