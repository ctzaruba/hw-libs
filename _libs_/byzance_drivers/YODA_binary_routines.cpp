#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_binary_routines.h"

// coby bin from buffer to
// - bootloader
// - backup (from main firmware, when static backup is performed)
uint32_t update_yoda_component(bin_component_t component, ExtMem *extmem, IntMem *intmem){

	uint32_t rc;
	uint32_t cnt = 0;

	BINARY_TRACE("binary: update start\n");

	// load buffer info
	struct_binary bin_buffer;
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(struct_binary));
	if(rc != EXTMEM_OK){
		BINARY_ERROR("binary: extmem read error");
		return ERROR_CODE_EXTMEM_READ_ERROR;
	}

	BinManager::show_binary(&bin_buffer);

	// todo: asi malloc a navratova hodnota z neho
	char ext_memory_buffer[ADDR_FLASH_DEVICE_PAGE_SIZE];

	// todo: kontrola velikosti dané komponenty

	/*
	 * ERASE MEMORY
	 */
	uint32_t subsector_begin 	= 0;
	uint32_t subsector_counter	= 0;
	switch(component){
	case BIN_COMPONENT_BOOTLOADER:
		// erase bootloader section
		BINARY_INFO("binary: erase intmem addr 0x%08X-0x%08X\n", INTMEM_BEGIN, INTMEM_BEGIN + bin_buffer.size);
		rc = intmem->erase(INTMEM_BEGIN, INTMEM_BEGIN + bin_buffer.size);
		if(rc != INTMEM_OK){
			BINARY_ERROR("binary: intmem erase error");
			return ERROR_CODE_INTMEM_ERASE_ERROR;
		}
		break;
	case BIN_COMPONENT_BACKUP:
		// erase backup section
		subsector_begin	= extmem->calculate_subsector_index(EXTPART_BACKUP);
		subsector_counter	= extmem->calculate_subsector_index(EXTPART_BACKUP + bin_buffer.size) - extmem->calculate_subsector_index(EXTPART_BACKUP) + 1;
		BINARY_DEBUG("binary: erase extmem %d sectors from sector %d\n", subsector_counter, subsector_begin);
		rc = extmem->erase_subsectors(subsector_begin, subsector_counter);
		if(rc != 0){
			BINARY_ERROR("binary: erase error.\n");
			return ERROR_CODE_EXTMEM_ERASE_ERROR;
		}
		break;
	default:
		return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
	}

	/*
	 * Calculate number of iterations
	 */
	cnt = bin_buffer.size/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if(bin_buffer.size % ADDR_FLASH_DEVICE_PAGE_SIZE) cnt++;

	BINARY_TRACE("binary: ready to copy %d pages\n", cnt);

	/*
	 * UPDATE PROCESS
	 */
	for(uint32_t i = 0; i < cnt; i++){

		/*
		 * READ PAGE FROM SOURCE BUFFER
		 */
		BINARY_TRACE("binary: reading page %03d/%03d\n", i, cnt);
		rc = extmem->read_data(EXTPART_BUFFER, i * ADDR_FLASH_DEVICE_PAGE_SIZE, ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
		if(rc != EXTMEM_OK){
			BINARY_ERROR("binary: extmem read error");
			return ERROR_CODE_EXTMEM_READ_ERROR;
		}

		/*
		 * WRITE PAGE TO ITS DESTINATION
		 */
		BINARY_TRACE("binary: writing page %03d/%03d\n", i, cnt);
		switch(component){
		case BIN_COMPONENT_BOOTLOADER:
			rc = intmem->write_data(INTMEM_BEGIN, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
			if(rc != INTMEM_OK){
				BINARY_ERROR("binary: write error");
				return ERROR_CODE_INTMEM_WRITE_ERROR;
			}
			break;
		case BIN_COMPONENT_BACKUP:
			rc = extmem->write_data(EXTPART_BACKUP, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
			if(rc != EXTMEM_OK){
				BINARY_ERROR("binary: write error");
				return ERROR_CODE_EXTMEM_WRITE_ERROR;
			}
			break;
		default:
			return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
		}

		BINARY_TRACE("binary: done %8d KiB\n", (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
	}

	BINARY_TRACE("binary: updating component info\n");

	// mark binary as valid
	bin_buffer.state = BINSTRUCT_STATE_VALID;

	/*
	 * Update component informations
	 */
	switch(component){
	case BIN_COMPONENT_BOOTLOADER:
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_buffer, sizeof(struct_binary));
		break;
	case BIN_COMPONENT_BACKUP:
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_buffer, sizeof(struct_binary));
		break;
	default:
		return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
	}

	if(rc != EXTMEM_OK){
		BINARY_ERROR("binary: extmem write error");
		return ERROR_CODE_EXTMEM_WRITE_ERROR;
	}

	BINARY_TRACE("binary: update end\n");

	return ERROR_CODE_OK;
}

uint32_t flash_firmware(FlashMode_t mode, ExtMem *extmem, IntMem* intmem, DigitalOut *led){

	struct_binary 		bin_firmware;
	uint32_t 			i = 0;
	uint32_t 			cnt = 0;
	uint32_t 			rc = 0;

	BINARY_TRACE("***************************************************************\n");
	if(mode == MODE_FLASH){
		BINARY_TRACE("* FLASH process start\n");
	} else if (mode == MODE_RESTORE){
		BINARY_TRACE("* RESTORE process start\n");
	}
	BINARY_TRACE("***************************************************************\n");

	/*
	 * LOAD AND SHOW FIRMWARE INFO
	 */
	if(mode == MODE_FLASH){
		// load firmware info from BUFFER
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_firmware, sizeof(struct_binary));
	} else if (mode == MODE_RESTORE){
		// load firmware info from BACKUP
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_firmware, sizeof(struct_binary));
	}

	if(rc){
		BINARY_ERROR("* Pending firmware load was UNSUCCESFULL\n");
		return UPDATE_ERROR_LOAD;
	} else {
		BINARY_TRACE("* Pending firmware\n");
		BinManager::show_binary(&bin_firmware);
	}

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((bin_firmware.size == 0x00000000)||(bin_firmware.size == 0xFFFFFFFF)){

		// in flash mode assume some size to unknown firmware
		if(mode==MODE_FLASH){
			bin_firmware.size = INTMEM_SIZEOF_FIRMWARE;
			BINARY_TRACE("* Unknown firmware size, assumed to %d bytes\n", bin_firmware.size);

		// in restore mode don't restore unknown firmware
		} else if (mode==MODE_RESTORE){
			BINARY_ERROR("* Unknown size to restore, ending restore procedure\n");
			return UPDATE_ERROR_SIZE;
		}
	}

	// binary is bigger than FIRMWARE section -> assume to full MCU flash size
	if(bin_firmware.size>INTMEM_SIZEOF_FIRMWARE){
		BINARY_ERROR("* Firmware is too big (%d, max %d)\n", bin_firmware.size, INTMEM_SIZEOF_FIRMWARE);
		return UPDATE_ERROR_SIZE;
	}

	// check binary validity
	if(bin_firmware.state!=BINSTRUCT_STATE_VALID){
		BINARY_ERROR("* Firmware is invalid, skipping process\n");
		return UPDATE_ERROR_INVALID;
	}

	/*
	 * ERASE MCU
	 */
	BINARY_TRACE("* MCU erasing %d bytes, wait few seconds\n", bin_firmware.size);

	rc = intmem->erase(INTPART_FIRMWARE, INTPART_FIRMWARE + bin_firmware.size);

	if(rc){
		BINARY_TRACE("* MCU erase ERROR (%d)\n");
		return UPDATE_ERROR_ERASE;
	} else {
		BINARY_TRACE("* MCU erased succesfully\n");
	}

	/*
	 * COPY FIRMWARE FROM EXT FLASH TO MCU
	 */

	if(mode==MODE_FLASH){
		BINARY_TRACE("* Copying %8d bytes from external flash to MCU\n", bin_firmware.size);
	} else if(mode==MODE_RESTORE){
		BINARY_TRACE("* Restoring %8d bytes from external flash to MCU\n", bin_firmware.size);
	}

	uint8_t fwbuffer[SPIFLASH_SUBSECTOR_SIZE];
	cnt = bin_firmware.size/SPIFLASH_SUBSECTOR_SIZE;
	if(bin_firmware.size%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	for(i=0; i<cnt; i++){

		// read one page from external flash
		if(mode==MODE_FLASH){
			rc = extmem->read_data(EXTPART_BUFFER, i*SPIFLASH_SUBSECTOR_SIZE, fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
		} else if(mode==MODE_RESTORE){
			rc = extmem->read_data(EXTPART_BACKUP, i*SPIFLASH_SUBSECTOR_SIZE, fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
		}

		if(rc){
			BINARY_TRACE("* extmem read error (%d)\n", rc);
			return UPDATE_ERROR_READ;
		}

		// write to intmem
		rc = intmem->write_data(INTPART_FIRMWARE, i*SPIFLASH_SUBSECTOR_SIZE, fwbuffer, SPIFLASH_SUBSECTOR_SIZE, 0);
		if(rc){
			BINARY_TRACE("* intmem write error (%d)\n", rc);
			return UPDATE_ERROR_WRITE;
		}


		if(mode == MODE_FLASH){
			BINARY_TRACE("* Copied %8d KiB\n", (i+1)*SPIFLASH_SUBSECTOR_SIZE);
		} else  {
			BINARY_TRACE("* Restored %8d KiB\n", (i+1)*SPIFLASH_SUBSECTOR_SIZE);
		}

		*led = !*led;

	}

	/*
	 * UPDATE SECTION WITH FIRMWARE INFORMATIONS
	 */
	rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));

	if(rc){
		BINARY_TRACE("* extmem write error (%d)\n", rc);
		return UPDATE_ERROR_WRITE;
	} else {
		BINARY_TRACE("* this bin has been flashed:\n");
		BinManager::show_binary(&bin_firmware);

		BINARY_TRACE("* Succesfully flashed %8d bytes\n", bin_firmware.size);
	}

	return UPDATE_ERROR_OK;
}

#endif /* TARGETS DEFINED */
