#ifndef EXTMEM_H
#define EXTMEM_H
 
#include "mbed.h"
#include "spi_flash_mbed.h"

#if defined(TARGET_BYZANCE_YODAG2)

struct external_spiflash {
	uint32_t speed;
	uint32_t manID;
	uint32_t memType;
	uint32_t memCap;
	uint32_t size;
	uint32_t sectors;
	uint32_t sector_size;
	uint32_t subsectors;
	uint32_t subsector_size;
	uint32_t pages;
	uint32_t page_size;
	uint32_t otp_bytes;
	PinName	spi_mosi;
	PinName spi_miso;
	PinName spi_sck;
	PinName spi_csn;
};

struct external_i2ceeprom {
	uint32_t speed;
};

typedef enum
{
	EXTMEM_SPIFLASH		= 0x00,
	EXTMEM_I2CEEPROM	= 0x01,
	EXTMEM_NOTDEF		= 0xFF
} Extmem_TypeDef;

//TODO: toto asi bude někde externě
typedef enum
{
	PART_MAIN_FIRMWARE		= (uint32_t)0x00000000, //0MiB
	PART_BACKUP_FIRMWARE	= (uint32_t)0x00200000, //2MiB
	PART_DEVICE_FIRMWARE	= (uint32_t)0x00400000, //4MiB
	PART_CONFIG				= (uint32_t)0x00600000,	//6MiB
	PART_BOOTLOADER			= (uint32_t)0x007E0000  //8MiB - 128KiB
} Extpart_TypeDef;

class ExtMem{
	public:

	ExtMem(struct external_spiflash settings);
	//EXTMEM(struct external_i2ceeprom settings);

	char write_data(Extpart_TypeDef part, uint32_t offset, void *data, uint32_t size, bool erase = true);
	char read_data(Extpart_TypeDef part, uint32_t offset, void *data, uint32_t size);

	char format(void);
	char erase_subsectors(uint32_t start_index, uint32_t counter);
	char erase_sectors(uint32_t start_index, uint32_t counter);

	// todo: následující funkce pak budou protected
	uint32_t calculate_subsector_index(uint32_t address);
	uint32_t calculate_sector_index(uint32_t address);
	uint32_t calculate_page_index(uint32_t address);

	inline uint32_t calculate_subsector_begin(uint32_t address);
	inline uint32_t calculate_sector_begin(uint32_t address);
	inline uint32_t calculate_page_begin(uint32_t address);

	bool check_ok(void);

	protected:
	SPIFLASH extflash;
	//I2CEEPROM i2ceeprom;

	external_spiflash spi_settings;
	external_i2ceeprom i2c_settings;

	Extmem_TypeDef memtype = EXTMEM_NOTDEF;
	char subsectorBuffer[4096];
};

#endif

#endif
