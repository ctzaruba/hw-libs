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

	BINARY_TRACE("binary: show structure\n");
	// todo: show binary structure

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
		BINARY_INFO("binary: erase intmem addr 0x%08X-0x%08X\n", (uint32_t)ADDR_MCU_FLASH_START, (uint32_t)(ADDR_MCU_FLASH_START + bin_buffer.size));
		rc = intmem->erase(INTMEM_BEGIN, INTMEM_BEGIN + bin_buffer.size);
		if(rc != INTMEM_OK){
			BINARY_ERROR("binary: intmem erase error");
			return ERROR_CODE_INTMEM_ERASE_ERROR;
		}
		break;
	case COMPONENT_FIRMWARE:
		// todo: dodelat firmware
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
		BINARY_TRACE("binary: reading page %03d/03d\n", i, cnt);
		rc = extmem->read_data(EXTPART_BUFFER, i * ADDR_FLASH_DEVICE_PAGE_SIZE, ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
		if(rc != EXTMEM_OK){
			BINARY_ERROR("binary: extmem read error");
			return ERROR_CODE_EXTMEM_READ_ERROR;
		}

		/*
		 * WRITE PAGE TO ITS DESTINATION
		 */
		BINARY_TRACE("binary: writing page %03d/03d\n", i, cnt);
		switch(component){
		case COMPONENT_BOOTLOADER:
			rc = intmem->write_data(INTMEM_BEGIN, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
			if(rc != INTMEM_OK){
				BINARY_ERROR("binary: write error");
				return ERROR_CODE_INTMEM_WRITE_ERROR;
			}
			break;
		case COMPONENT_FIRMWARE:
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
	case COMPONENT_FIRMWARE:
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_buffer, sizeof(struct_binary));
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

#ifdef NOT_YET
	// load config
	struct_yoda_config config;
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_yoda_config));

	// load current firmware info
	struct_binary bin_firmware;
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));

	if(config.bootloader_report){
		pc.printf("***************************************************************\n");
		pc.printf("* BACKUP check before backup\n");
		pc.printf("***************************************************************\n");
	}

	// MCU program size is not set -> assume to full MCU flash size
	if((bin_firmware.size == 0x00000000)||(bin_firmware.size == 0xFFFFFFFF)){

		if(config.bootloader_report){
			pc.printf("* MCU program size not set (%d).\n", bin_firmware.size);
			pc.printf("* Skipping backup.\n");
		}
	}

	if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)<(uint32_t)(bin_firmware.size)) {
		if(config.bootloader_report){
			pc.printf("* MCU program size TOO BIG (%08X)\n", bin_firmware.size);
		}

		bootloader_end();
	}



	if(config.bootloader_report){
		pc.printf("* Backing up %8d bytes from MCU to ext flash\n", bin_firmware.size);
	}

	// bude načítat firmware z procesoru po 4 KiB stránkách
	// a zapisovat je tak do externí paměti.
	// Je to nejrychlejší, protože subsector má 4KiB.
	uint8_t fwbuffer[SPIFLASH_SUBSECTOR_SIZE];

	uint32_t cnt = 0;
	cnt = bin_firmware.size/SPIFLASH_SUBSECTOR_SIZE;
	if(bin_firmware.size%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	for(i=0; i<cnt; i++){

		for(j=0; j<SPIFLASH_SUBSECTOR_SIZE; j++){
			fwbuffer[j] = *(uint8_t *)(APPLICATION_ADDRESS + i*SPIFLASH_SUBSECTOR_SIZE + j);
		}

		extmem->write_data(EXTPART_BACKUP, (uint32_t)(i*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);

		if(config.bootloader_report){
			// po 0. průchodu je zapsáno SPIFLASH_SUBSECTOR_SIZE,
			// proto se jeden SPIFLASH_SUBSECTOR_SIZE přičítá do zobrazení
			pc.printf("* Backed up %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE + SPIFLASH_SUBSECTOR_SIZE);
		}

		led_grn = !led_grn;
	}

	/*
	 * MAKE FIRMWARE -> BACKUP
	 */
	struct_binary bin_backup;
	memcpy(bin_backup, bin_firmware, sizeof(struct_binary));
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));

	if(config.bootloader_report){
		pc.printf("* Succesfully backed up %8d bytes\n", program_size_actual);
	}

#endif NOT_YET

}

void binary_show(){
}


#endif
