#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2_binary_routines.h"

// HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#ifdef __cplusplus
 extern "C" {
#endif
#endif

// #if for HAL bootloader compatibility
#if !defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) && !defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
uint32_t update_device_bootloader(IntMem *intmem){

	struct_binary bin_new;

	uint32_t rc = 0;
	uint32_t cnt = 0;

	BINARY_INFO("binary: BOOTLOADER update process start\n");

	defaults_struct_bin(&bin_new);
	rc = intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin_new, sizeof(struct_binary));
	if(rc){
		BINARY_ERROR("binary: pending binary load was unsuccessful (#%d)\n", rc);
		return 1;
	}

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((bin_new.size == 0x00000000)||(bin_new.size == 0xFFFFFFFF)){
		bin_new.size = INTMEM_SIZEOF_BOOTLOADER;
		BINARY_WARNING("*binary: unknown firmware size, assumed to %d bytes\n", bin_new.size);
	}

	// binary is bigger than BOOTLOADER section -> assume to full BOOTLOADER flash size
	if(bin_new.size>INTMEM_SIZEOF_BOOTLOADER) {
		bin_new.size = INTMEM_SIZEOF_FIRMWARE;
		BINARY_WARNING("binary: invalid firmware size, assumed to %d bytes\n", bin_firmware.size);
	}

	BINARY_TRACE("binary: pending binary:\n");
	BINARY_TRACE("binary: ver:\t%c%d.%d.%d\n", bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	BINARY_TRACE("binary: size:\t%u\n", bin->size);
	BINARY_TRACE("binary: crc:\t0x%08X\n", bin->crc);
	BINARY_TRACE("binary: time:\t%u\n", bin->timestamp);
	BINARY_TRACE("binary: b_id:\t%s\n", bin->build_id);
	BINARY_TRACE("binary: name:\t%s\n", bin->name);

	char ext_memory_buffer[ADDR_FLASH_DEVICE_PAGE_SIZE];

	// Spocitam si, kolik sektoru prepisu.
	cnt = bin_new.size/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if(bin_new.size % ADDR_FLASH_DEVICE_PAGE_SIZE) cnt++;

	for(uint32_t i = 0; i < cnt; i++){
		intmem->read_data(INTPART_BACKUP,	 i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
		intmem->write_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, true);
		Thread::yield();
		BINARY_DEBUG("binary: copied %8d KiB\n", (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
	}

	// aktualizuje informace o firmware
	rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_new, sizeof(struct_binary));
	if(rc){
		BINARY_ERROR("binary: update unsucessful (error=%d).", rc);
		return 1;
	}

	BINARY_INFO("binary: update process end\n");

	return 0;
}
#endif

// #if for HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
uint32_t swap_device_firmware(IntMem *intmem){

#ifdef ZATIM_NE
	/*
	 * MCU FLASH
	 */

	#ifdef DEBUG_ENABLED
	pc_printf("* New firmware size:\n");
	#endif

	struct_binary backup;
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &backup, sizeof(struct_binary));

	#ifdef DEBUG_ENABLED
	pc_printf("* (hex) %08X (bytes)\n", program_size_new);
	pc_printf("* (dec) %08d (bytes)\n", program_size_new);
	pc_printf("* Space for firmware:\n");
	pc_printf("* (hex)0x%08X (bytes)\n", INTMEM_SIZEOF_FIRMWARE);
	pc_printf("* (dec)0x%08d (bytes)\n", INTMEM_SIZEOF_FIRMWARE);
	#endif

	// if requested program size is bigger than MCU size
	// jump to application address defined in APPLICATION_ADDRESS
	#ifdef DEBUG_ENABLED
	pc_printf("* Program size: \t");
	#endif

	// programSize is not set
	if(program_size_new == 0x00000000){
		#ifdef DEBUG_ENABLED
		pc_printf("ERROR\n");
		#endif
		bootloader_end();
	}

	// internal memory is erased
	else if(program_size_new == 0xFFFFFFFF)	{
		#ifdef DEBUG_ENABLED
		pc_printf("ERROR\n");
		#endif
		bootloader_end();
	}

	// future program size must be equal od smaller than MCU application sector
	else if((uint32_t)(INTMEM_SIZEOF_FIRMWARE) >= (uint32_t)(program_size_new)){
		#ifdef DEBUG_ENABLED
		pc_printf("OK\n");
		#endif
	}

	// everything is OK
	else{
		#ifdef DEBUG_ENABLED
		pc_printf("BIG\n");
		#endif
		bootloader_end();
	}

	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &program_size_actual, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);

	// MCU program size is not set -> assume to full MCU flash size
	if((program_size_actual == 0x00000000)||(program_size_actual == 0xFFFFFFFF)){
		#ifdef DEBUG_ENABLED
		pc_printf("* MCU program size not set (%d).\n", program_size_actual);
		pc_printf("* Backing up all.\n");
		#endif
	}

	else if((uint32_t)(INTMEM_SIZEOF_FIRMWARE) < (uint32_t)(program_size_actual)){
		#ifdef DEBUG_ENABLED
		pc_printf("* MCU program size TOO BIG (%08d)\n", program_size_actual);
		#endif

		bootloader_end();
	}
	// everything is OK
	else{
		#ifdef DEBUG_ENABLED
		pc_printf("* Actual program size = %d\n", program_size_actual);
		#endif
	}

	#ifdef DEBUG_ENABLED
	pc_printf("***************************************************************\n");
	pc_printf("* FLASH PAGE SWAP process start\n");
	pc_printf("***************************************************************\n");
	#endif

	uint32_t bigger = 0;

	if(program_size_actual>program_size_new){
		bigger = program_size_actual;
	} else {
		bigger = program_size_new;
	}

	#ifdef DEBUG_ENABLED
	pc_printf("* Bigger = %d\n", bigger);
	#endif

	numOfProgramPages = bigger/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if(bigger%ADDR_FLASH_DEVICE_PAGE_SIZE) numOfProgramPages++;

	#ifdef DEBUG_ENABLED
	pc_printf("* pages=%d\n", numOfProgramPages);
	#endif

	for(i = 0; i < numOfProgramPages; i++){

		// načte z každého firmware 2 KiB
		IntMem::read_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::read_data(INTPART_BACKUP  , i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);

		// maže po 2KiB
		IntMem::erase(INTPART_FIRMWARE + i * ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_FIRMWARE + (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::erase(INTPART_BACKUP   + i * ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_BACKUP   + (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);

		// zapíše prohozeně 2 KiB
		// potom měnit poslední parametr, nebo smazat erase příkazy
		IntMem::write_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::write_data(INTPART_BACKUP  , i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);

		#ifdef DEBUG_ENABLED
		pc_printf("* page=%d swapped\n", i);
		#endif

		if(i % 2){
			BSP_LED_On(GREEN);
		} else {
			BSP_LED_Off(GREEN);
		}
	}

	/*
	 * FLAGS SWAPPING
	 */

	uint32_t program_size_tmp = 0;

	program_size_tmp = program_size_new;
	program_size_new = program_size_actual;
	program_size_actual = program_size_tmp;

	// ulozi aktualni velikost prohozenych binarek do interni pameti
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &program_size_new, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &program_size_actual, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);

	#ifdef DEBUG_ENABLED
	pc_printf("* New program size is %d bytes\n", program_size_new);
	pc_printf("* Actual program size is %d bytes\n", program_size_actual);
	#endif

	flashFlag = 0;
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &flashFlag, INTMEM_SIZEOF_FLASHFLAG);
	#ifdef DEBUG_ENABLED
	pc_printf("* Flash flag:\tERASED\n");
	pc_printf("* Flashing \tDONE\n");
	#endif
  
#endif

	return 0;

}
#endif

// HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#ifdef __cplusplus
}
#endif
#endif

#endif /* defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2) */
