#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2_binary_routines.h"

uint32_t update_yoda_component(Component_t component, ExtMem *extmem, IntMem *intmem){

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

	BINARY_TRACE("binary: pending binary:\n");
	BINARY_TRACE("binary: ver:\t%c%d.%d.%d\n", bin_buffer.version_name, bin_buffer.version_major, bin_buffer.version_minor, bin_buffer.version_patch);
	BINARY_TRACE("binary: size:\t%u\n", bin_buffer.size);
	BINARY_TRACE("binary: crc:\t0x%08X\n", bin_buffer.crc);
	BINARY_TRACE("binary: time:\t%u\n", bin_buffer.timestamp);
	BINARY_TRACE("binary: b_id:\t%s\n", bin_buffer.build_id);
	BINARY_TRACE("binary: name:\t%s\n", bin_buffer.name);
  BINARY_TRACE("binary: valid:\t%u\n", bin_buffer.valid);

	// todo: asi malloc a navratova hodnota z neho
	char ext_memory_buffer[ADDR_FLASH_DEVICE_PAGE_SIZE];

	// todo: kontrola velikosti dané komponenty

	/*
	 * ERASE MEMORY
	 */
	uint32_t subsector_begin 	= 0;
	uint32_t subsector_counter	= 0;
	switch(component){
	case COMPONENT_BOOTLOADER:
		// erase bootloader section
		BINARY_INFO("binary: erase intmem addr 0x%08X-0x%08X\n", INTMEM_BEGIN, INTMEM_BEGIN + bin_buffer.size);
		rc = intmem->erase(INTMEM_BEGIN, INTMEM_BEGIN + bin_buffer.size);
		if(rc != INTMEM_OK){
			BINARY_ERROR("binary: intmem erase error");
			return ERROR_CODE_INTMEM_ERASE_ERROR;
		}
		break;
	case COMPONENT_BACKUP:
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
		case COMPONENT_BOOTLOADER:
			rc = intmem->write_data(INTMEM_BEGIN, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
			if(rc != INTMEM_OK){
				BINARY_ERROR("binary: write error");
				return ERROR_CODE_INTMEM_WRITE_ERROR;
			}
			break;
		case COMPONENT_BACKUP:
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

	/*
	 * Update component informations
	 */
	switch(component){
	case COMPONENT_BOOTLOADER:
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_buffer, sizeof(struct_binary));
		break;
	case COMPONENT_BACKUP:
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_buffer, sizeof(struct_binary));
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

uint32_t backup_firmware(ExtMem *extmem, IntMem *intmem, Serial &pc, DigitalOut &led_grn){

	struct_config_yoda	config;
	struct_binary 		bin_firmware;
	uint32_t			i = 0;
	uint32_t 			cnt = 0;
	uint32_t 			rc = 0;

	/*
	 * LOAD CONFIG
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

	if(config.bootloader_report){
		pc.printf("***************************************************************\n");
		pc.printf("* BACKUP process\n");
		pc.printf("***************************************************************\n");
	}

	/*
	 * LOAD AND SHOW FIRMWARE INFO
	 */
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));

	if(config.bootloader_report){
		if(rc){
			pc.printf("* Firmware to backup loading was UNSUCCESFULL\n");
			return 1;
		} else {
			pc.printf("* Firmware to backup\n");
			show_binary_info(&bin_firmware, "* ", pc);
		}
	}

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((bin_firmware.size == 0x00000000)||(bin_firmware.size == 0xFFFFFFFF)){
		bin_firmware.size = INTMEM_SIZEOF_FIRMWARE;
		if(config.bootloader_report){
			pc.printf("* Unknown firmware size, assumed to %d bytes\n", bin_firmware.size);
		}
	}

	// binary is bigger than FIRMWARE section -> assume to full MCU flash size
	if(bin_firmware.size>INTMEM_SIZEOF_FIRMWARE) {
		if(config.bootloader_report){
			pc.printf("* Firmware is too big (%d, max %d)\n", bin_firmware.size, INTMEM_SIZEOF_FIRMWARE);
		}
		return 1;
	}

	if(config.bootloader_report){
		pc.printf("* Backing up %8d bytes from MCU to extmem\n", bin_firmware.size);
	}

	uint8_t fwbuffer[SPIFLASH_SUBSECTOR_SIZE];


	cnt = bin_firmware.size/SPIFLASH_SUBSECTOR_SIZE;
	if(bin_firmware.size%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	for(i=0; i<cnt; i++){

		/*
		// copy page from intmem to fwbuffer
		for(j=0; j<SPIFLASH_SUBSECTOR_SIZE; j++){
			fwbuffer[j] = *(uint8_t *)(INTPART_FIRMWARE + i*SPIFLASH_SUBSECTOR_SIZE + j);
		}
		*/
		// todo: na to mame peknou intmem funkci, zmenit
		intmem->read_data(INTPART_FIRMWARE, (uint32_t)(i*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
		if(rc){
			pc.printf("* intmem read error (%d)\n", rc);
			return 1;
		}
		extmem->write_data(EXTPART_BACKUP, 	(uint32_t)(i*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
		if(rc){
			pc.printf("* extmem write error (%d)\n", rc);
			return 1;
		}

		if(config.bootloader_report){
			pc.printf("* Backed up %8d KiB\n", (i+1)*SPIFLASH_SUBSECTOR_SIZE);
		}

		led_grn = !led_grn;
	}

	/*
	 * save firmware info to backup section
	 */
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_firmware, sizeof(struct_binary));

	if(config.bootloader_report){
		if(rc){
			pc.printf("* There was a problem at the end of backup (%d)\n", rc);
			return 1;
		} else {
			pc.printf("* Backup successful %8d bytes\n", bin_firmware.size);
		}
	}

	return 0;

}

uint32_t flash_firmware(FlashMode_t mode, ExtMem *extmem, IntMem* intmem, Serial &pc, DigitalOut &led_grn){

	struct_config_yoda	config;
	struct_binary 		bin_firmware;
	uint32_t 			i = 0;
	uint32_t 			cnt = 0;
	uint32_t 			rc = 0;

	/*
	 * LOAD CONFIG
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

	if(config.bootloader_report){
		pc.printf("***************************************************************\n");
		if(mode == MODE_FLASH){
			pc.printf("* FLASH process start\n");
		} else if (mode == MODE_RESTORE){
			pc.printf("* RESTORE process start\n");
		}
		pc.printf("***************************************************************\n");
	}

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

	if(config.bootloader_report){
		if(rc){
			pc.printf("* Pending firmware load was UNSUCCESFULL\n");
			return 1;
		} else {
			pc.printf("* Pending firmware\n");
			show_binary_info(&bin_firmware, "* ", pc);
		}
	}

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((bin_firmware.size == 0x00000000)||(bin_firmware.size == 0xFFFFFFFF)){

		// in flash mode assume some size to unknown firmware
		if(mode==MODE_FLASH){
			bin_firmware.size = INTMEM_SIZEOF_FIRMWARE;
			if(config.bootloader_report){
				pc.printf("* Unknown firmware size, assumed to %d bytes\n", bin_firmware.size);
			}

		// in restore mode don't restore unknown firmware
		} else if (mode==MODE_RESTORE){
			if(config.bootloader_report){
				pc.printf("* Unknown size to restore, ending restore procedure\n");
				return 2;
			}
		}
	}

	// binary is bigger than FIRMWARE section -> assume to full MCU flash size
	if(bin_firmware.size>INTMEM_SIZEOF_FIRMWARE){
		if(config.bootloader_report){
			pc.printf("* Firmware is too big (%d, max %d)\n", bin_firmware.size, INTMEM_SIZEOF_FIRMWARE);
		}
		return 3;
	}

	/*
	 * ERASE MCU
	 */
	if(config.bootloader_report){
		pc.printf("* MCU erasing, wait few seconds\n");
	}

	rc = intmem->erase(INTPART_FIRMWARE, INTPART_FIRMWARE + bin_firmware.size);

	if(config.bootloader_report){
		if(rc){
			pc.printf("* MCU erase ERROR (%d)\n");
			return 4;
		} else {
			pc.printf("* MCU erased succesfully\n");
		}
	}

	/*
	 * COPY FIRMWARE FROM EXT FLASH TO MCU
	 */

	if(config.bootloader_report){
		if(mode==MODE_FLASH){
			pc.printf("* Copying %8d bytes from external flash to MCU\n", bin_firmware.size);
		} else if(mode==MODE_RESTORE){
			pc.printf("* Restoring %8d bytes from external flash to MCU\n", bin_firmware.size);
		}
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
			pc.printf("* extmem read error (%d)\n", rc);
			return 5;
		}

		// write to intmem
		rc = intmem->write_data(INTPART_FIRMWARE, i*SPIFLASH_SUBSECTOR_SIZE, fwbuffer, SPIFLASH_SUBSECTOR_SIZE, 0);
		if(rc){
			pc.printf("* intmem write error (%d)\n", rc);
			return 6;
		}

		if(config.bootloader_report){
			if(mode == MODE_FLASH){
				pc.printf("* Copied %8d KiB\n", (i+1)*SPIFLASH_SUBSECTOR_SIZE);
			} else  {
				pc.printf("* Restored %8d KiB\n", (i+1)*SPIFLASH_SUBSECTOR_SIZE);
			}
		}
		led_grn = !led_grn;

	}

	/*
	 * UPDATE SECTION WITH FIRMWARE INFORMATIONS
	 */
	rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));
	if(config.bootloader_report){
		if(rc){
			pc.printf("* There was a problem at the end of flashing (%d)\n", rc);
			return 7;
		} else {
			pc.printf("* Succesfully flashed %8d bytes\n", bin_firmware.size);
		}
	}

	return 0;
}

// used in bootloader
void show_binary_info(struct_binary *bin, const char* prefix, Serial &serial){
	serial.printf("%sver:\t%c%d.%d.%d\n", prefix, bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	serial.printf("%ssize:\t%u\n", prefix, bin->size);
	serial.printf("%scrc:\t0x%08X\n", prefix, bin->crc);
	serial.printf("%stime:\t%u\n", prefix, bin->timestamp);
	serial.printf("%sb_id:\t%s\n", prefix, bin->build_id);
	serial.printf("%sname:\t%s\n", prefix, bin->name);
  serial.printf("%svalid:\t%d\n", prefix, bin->valid);
}

#endif
