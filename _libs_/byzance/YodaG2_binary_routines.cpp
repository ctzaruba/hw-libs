#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2_binary_routines.h"

uint32_t update_yoda_component(Component_t component, ExtMem *extmem, IntMem *intmem){

	uint32_t rc;
	uint32_t cnt = 0;

	BINARY_TRACE("binary: update start\n");

	// load buffer info
	binary_struct bin_buffer;
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(binary_struct));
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
		rc = intmem->erase((uint32_t)ADDR_MCU_FLASH_START, (uint32_t)(ADDR_MCU_FLASH_START + bin_buffer.size));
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
		subsector_begin	= extmem->calculate_subsector_index(EXTPART_YODA_BACKUP);
		subsector_counter	= extmem->calculate_subsector_index(EXTPART_YODA_BACKUP + bin_buffer.size) - extmem->calculate_subsector_index(EXTPART_YODA_BACKUP) + 1;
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
			rc = intmem->write_data((uint32_t) ADDR_MCU_FLASH_START, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
			if(rc != INTMEM_OK){
				BINARY_ERROR("binary: write error");
				return ERROR_CODE_INTMEM_WRITE_ERROR;
			}
			break;
		case COMPONENT_FIRMWARE:
			break;
		case COMPONENT_BACKUP:
			rc = extmem->write_data(EXTPART_YODA_BACKUP, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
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
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_buffer, sizeof(binary_struct));
		break;
	case COMPONENT_FIRMWARE:
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_buffer, sizeof(binary_struct));
		break;
	case COMPONENT_BACKUP:
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_buffer, sizeof(binary_struct));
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
#endif

void binary_show(){
}

