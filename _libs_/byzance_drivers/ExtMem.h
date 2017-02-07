#ifndef EXTMEM_H
#define EXTMEM_H
 
#include "mbed.h"
#include "SpiFlash.h"

#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#include "byzance_debug.h"
	#include "ByzanceLogger.h"
#endif

#if defined(TARGET_BYZANCE_YODAG2)

#ifndef EXTMEM_DEBUGGING
#define EXTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if EXTMEM_DEBUGGING
	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define EXTMEM_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define EXTMEM_LOG(...);			{}
	#endif

	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define EXTMEM_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define EXTMEM_ERROR(...);			{}
	#endif

	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define EXTMEM_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define EXTMEM_WARNING(...);		{}
	#endif

	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define EXTMEM_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define EXTMEM_INFO(...);			{}
	#endif

	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define EXTMEM_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define EXTMEM_DEBUG(...);			{}
	#endif

	#if EXTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define EXTMEM_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define EXTMEM_TRACE(...);			{}
	#endif

#else
	#define EXTMEM_LOG(...);				{}
	#define EXTMEM_ERROR(...);				{}
	#define EXTMEM_WARNING(...);			{}
	#define EXTMEM_INFO(...);				{}
	#define EXTMEM_DEBUG(...);				{}
	#define EXTMEM_TRACE(...);				{}
#endif

typedef enum : unsigned char {
	EXTMEM_OK				= 0x00, // vše ok
	EXTMEM_ERASE_ERROR		= 0x02, // nepodarilo se mazani
	EXTMEM_WRITE_ERROR		= 0x03, // nepodaril se zapis
	EXTMEM_OVERLAP			= 0x04,	// zapisuju, kam nemam
	EXTMEM_MALLOC_ERROR		= 0x05, // malloc chcipnul
	EXTMEM_NOT_INITIALISED	= 0x06,
	EXTMEM_REINIT			= 0x07,
	EXTMEM_ERROR			= 0xFF
} ExtMem_t;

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

/*
 * Návratový typ
 */
typedef enum
{
	EXTMEM_SPIFLASH		= 0x00,
	EXTMEM_I2CEEPROM	= 0x01,
	EXTMEM_NOTDEF		= 0xFF
} Extmem_TypeDef;

class ExtMem{
	public:

		// constructor
		static ExtMem_t init(struct external_spiflash *settings, ByzanceSpi * byz_spi);

		// write and read functions
		static ExtMem_t write_data(uint32_t address, uint32_t offset, void *data, uint32_t size, bool erase = true);
		static ExtMem_t read_data(uint32_t address, uint32_t offset, void *data, uint32_t size);

		// erase functions
		static ExtMem_t erase(void);
		static ExtMem_t erase_subsectors(uint32_t start_index, uint32_t counter);
		static ExtMem_t erase_sectors(uint32_t start_index, uint32_t counter);

		// todo: následující funkce pak budou protected
		static uint32_t calculate_subsector_index(uint32_t address);
		static uint32_t calculate_sector_index(uint32_t address);
		static uint32_t calculate_page_index(uint32_t address);

		//
		static inline uint32_t calculate_subsector_begin(uint32_t address);
		static inline uint32_t calculate_sector_begin(uint32_t address);
		static inline uint32_t calculate_page_begin(uint32_t address);

		static uint32_t get_subsector_size(void);
		static uint32_t get_sector_size(void);
		static uint32_t get_page_size(void);

		static bool check_ok(void);

	protected:

		static SpiFlash *_extflash;

		static external_spiflash *_spi_settings;
		static external_i2ceeprom *_i2c_settings;

		static Extmem_TypeDef _memtype;
		static char *_subsector_buffer;
  
	private:

		static bool _initialized;
  
		// constructor and destructor is private, because this is static class
		ExtMem(){};
		~ExtMem(){};
};

#endif

#endif
