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
		BINARY_ERROR("*binary: pending bootloader is too big (%d, max %d)\n", bin_new.size, INTMEM_SIZEOF_BOOTLOADER);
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

#define DEBUG_ENABLED

	uint32_t i = 0;
	uint32_t rc = 0;
	uint32_t cnt = 0;
	struct_binary firmware;
	struct_binary backup;

	#ifdef DEBUG_ENABLED
	pc_printf("* New firmware size:\n");
	#endif

	rc = intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_FIRMWARE, &firmware, sizeof(struct_binary));
	if(rc != INTMEM_OK){
		BINARY_ERROR("binary: extmem read error during loading FIRMWARE (err=%d)\n", rc);
		return 1;
	}

	rc = intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &backup, sizeof(struct_binary));
	if(rc != INTMEM_OK){
		BINARY_ERROR("binary: extmem read error during loading BACKUP (err=%d)\n", rc);
		return 1;
	}

	#ifdef DEBUG_ENABLED
	pc_printf("binary: CURRENT FIRMWARE\n");
	show_binary_info(&firmware, "- ");
	pc_printf("binary: CURRENT BACKUP\n");
	show_binary_info(&backup, "- ");
	#endif

	// if requested program size is bigger than MCU size
	// jump to application address defined in APPLICATION_ADDRESS
	#ifdef DEBUG_ENABLED
	pc_printf("* Program size: \t");
	#endif

	/*
	 * CHECK AND REPAIR *FIRMWARE* BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((firmware.size == 0x00000000)||(firmware.size == 0xFFFFFFFF)){
		firmware.size = INTMEM_SIZEOF_FIRMWARE;
		BINARY_WARNING("*binary: unknown firmware size, assumed to %d bytes\n", firmware.size);
	}

	// firmware is too big
	if(firmware.size>INTMEM_SIZEOF_BACKUP) {
		BINARY_ERROR("*binary: pending firmware is too big (%d, max %d)\n", firmware.size, INTMEM_SIZEOF_FIRMWARE);
		return 1;
	}

	/*
	 * CHECK AND REPAIR *BACKUP* BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((backup.size == 0x00000000)||(backup.size == 0xFFFFFFFF)){
		backup.size = INTMEM_SIZEOF_FIRMWARE;
		BINARY_WARNING("*binary: unknown backup size, assumed to %d bytes\n", backup.size);
	}

	// backup is too big
	if(backup.size>INTMEM_SIZEOF_BACKUP) {
		BINARY_ERROR("*binary: pending backup is too big (%d, max %d)\n", backup.size, INTMEM_SIZEOF_FIRMWARE);
		return 1;
	}

	#ifdef DEBUG_ENABLED
	pc_printf("***************************************************************\n");
	pc_printf("* FLASH PAGE SWAP process start\n");
	pc_printf("***************************************************************\n");
	#endif

	uint32_t bigger = 0;

	if(firmware.size>backup.size){
		bigger = firmware.size;
	} else {
		bigger = backup.size;
	}

	#ifdef DEBUG_ENABLED
	pc_printf("* Bigger binnary has %d bytes\n", bigger);
	#endif

	cnt = bigger/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if(bigger%ADDR_FLASH_DEVICE_PAGE_SIZE) cnt++;

	#ifdef DEBUG_ENABLED
	pc_printf("* Total pages to swap = %d\n", cnt);
	#endif

	uint8_t fwbuffer0[ADDR_FLASH_DEVICE_PAGE_SIZE];
	uint8_t fwbuffer1[ADDR_FLASH_DEVICE_PAGE_SIZE];

	for(i = 0; i < cnt; i++){

		// načte z každého firmware 2 KiB
		intmem->read_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);
		intmem->read_data(INTPART_BACKUP  , i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);

		// maže po 2KiB
		intmem->erase(INTPART_FIRMWARE + i * ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_FIRMWARE + (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
		intmem->erase(INTPART_BACKUP   + i * ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_BACKUP   + (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);

		// zapíše prohozeně 2 KiB
		// potom měnit poslední parametr, nebo smazat erase příkazy
		intmem->write_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);
		intmem->write_data(INTPART_BACKUP  , i * ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);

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
	 * Swap backup<->firmware info
	 */
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_FIRMWARE,	&backup, 	sizeof(struct_binary));
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP,		&firmware,	sizeof(struct_binary));

	uint32_t flashFlag = 0;
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &flashFlag, INTMEM_SIZEOF_FLASHFLAG);
	#ifdef DEBUG_ENABLED
	pc_printf("* Flash flag:\tERASED\n");
	pc_printf("* Flashing \tDONE\n");
	#endif
  
	return 0;

}

void show_binary_info(struct_binary *bin, const char* prefix){
	pc_printf("binary: ver:\t%c%d.%d.%d\n", bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	pc_printf("binary: size:\t%u\n", bin->size);
	pc_printf("binary: crc:\t0x%08X\n", bin->crc);
	pc_printf("binary: time:\t%u\n", bin->timestamp);
	pc_printf("binary: b_id:\t%s\n", bin->build_id);
	pc_printf("binary: name:\t%s\n", bin->name);
}
#endif

// HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#ifdef __cplusplus
}
#endif
#endif

#endif /* defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2) */
