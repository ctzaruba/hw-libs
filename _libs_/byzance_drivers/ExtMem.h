#ifndef EXTMEM_H
#define EXTMEM_H
 
#include "mbed.h"
#include "SpiFlash.h"
#include "extmem_config.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#define EXTMEM_MUTEX_DEFINITION_H

#define EXTMEM_MUTEX_DEFINITION_C

#define	EXTMEM_MUTEX_LOCK

#define	EXTMEM_MUTEX_UNLOCK

#else

#define EXTMEM_MUTEX_DEFINITION_H	static Mutex _lock

#define EXTMEM_MUTEX_DEFINITION_C	Mutex	ExtMem::_lock

#define	EXTMEM_MUTEX_LOCK \
	if(_lock.lock(EXTMEM_MUTEX_TIMEOUT)!=osOK){\
		return EXTMEM_TIMEOUT;\
	}\

#define	EXTMEM_MUTEX_UNLOCK _lock.unlock()

#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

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
	EXTMEM_TIMEOUT			= 0x08,
	EXTMEM_ERROR			= 0xFF
} ExtMem_t;

struct struct_journal {
	uint32_t blocks;
	uint32_t dest_addr;
};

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

#define EXTMEM_MUTEX_TIMEOUT	1000

class ExtMem{
	public:

		// constructor
		/** Initialization of external memor
         *
         * @param settings
         * @param byz_spi
         * @return 0 - ok
         * @return	1 - error
         */
		static ExtMem_t init(struct external_spiflash *settings, ByzanceSpi * byz_spi);

		/** This reads data from external memory
         *
         * @param  address
         * @param  offset
         * @param  data
         * @param  size
         * @return 0 - ok
         * @return 1 - error
         */
		static ExtMem_t read_data(uint32_t address, uint32_t offset, void *data, uint32_t size);

		// write and read functions
		/** This writes data to external memory
         *
         * @param address
         * @param offset
         * @param data
         * @param size
         * @param erase
         * @return ==0 - ok
         * @return !=0 - error
         */
		static ExtMem_t write_data(uint32_t address, uint32_t offset, void *data, uint32_t size, bool erase = true);

		/** This reads data from external memory
         *
         * @param  offset
         * @param  data
         * @param  size
         * @return
         */
		static ExtMem_t secure_write(uint32_t address, uint32_t offset, void * data, uint32_t size);

		// erase functions
		/** This erases the whole memory
         *
         * @param  none
         * @return 0 - ok
         * @return 1 - error
         */
		static ExtMem_t erase(void);

		/** This erases subsectors from given address to given address
         *
         * @param  start_index
         * @param  counter
         * @return 0 - ok
         * @return 1 - error
         */
		static ExtMem_t erase_subsectors(uint32_t start_index, uint32_t counter);

		/** This erases sectors from given address to given address
         *
         * @param  start_index
         * @param  counter
         * @return 0 - ok
         * @return 1 - error
         */
		static ExtMem_t erase_sectors(uint32_t start_index, uint32_t counter);

		// todo: následující funkce pak budou protected
		/** This function calculates index of the flash subsector belonging to given address
         *
         * @param  address
         * @return index or NULL if not initialized
         */
		static uint32_t calculate_subsector_index(uint32_t address);

		/** This function calculates index of the flash sector belonging to given address
         *
         * @param  address
         * @return index or NULL if not initialized
         */
		static uint32_t calculate_sector_index(uint32_t address);

		/** This function calculates index of the flash page belonging to given address
         *
         * @param  address
         * @return index or NULL if not initialized
         */
		static uint32_t calculate_page_index(uint32_t address);

		//
		/** This function calculates begin of the flash subsector belonging to given address
         *
         * @param  address
         * @return subsector begin or NULL if not initialized
         */
		static inline uint32_t calculate_subsector_begin(uint32_t address);

		/** This function calculates begin of the flash sector belonging to given address
          *
          * @param  address
          * @return sector begin or NULL if not initialized
          */
		static inline uint32_t calculate_sector_begin(uint32_t address);

		/** This function calculates begin of the flash page belonging to given address
         *
         * @param  address
         * @return page begin or NULL if not initialized
         */
		static inline uint32_t calculate_page_begin(uint32_t address);


        /** This function determines subsector size of flash memory
         *
         * @param  none
         * @return subsector size in bytes or NULL if not initialized
         */
		static uint32_t get_subsector_size(void);

		/** This function determines sector size of flash memory
         *
         * @param  none
         * @return sector size in bytes or NULL if not initialized
         */
		static uint32_t get_sector_size(void);

		/** This function determines page size of flash memory
         *
         * @param  none
         * @return page size in bytes or NULL if not initialized
         */
		static uint32_t get_page_size(void);


		/** This checks external memory
          *
          * @param  none
          * @return 0 - ok
          * @return	1 - error
          */
		static bool check_ok(void);

	protected:

		static SpiFlash *_extflash;

		static external_spiflash *_spi_settings;
		static external_i2ceeprom *_i2c_settings;

		static Extmem_TypeDef _memtype;
		static char *_subsector_buffer;

		// must be higher than sizeof(subsector)
		// so uint8_t is insufficient
		static uint16_t _secure_counter;
  
	private:

		static bool _initialized;

		EXTMEM_MUTEX_DEFINITION_H;

		/** This function handles pending operation in journal
         *
         * @param  journal	- journal struct loaded from extmem journal index
         * @return positive - journal handled successfully
         * @return zero		- nothing happened, no operation pending
         * @return negative	- error code
         */
		static int _handle_journal(struct_journal* journal);

		/** This function erases journal index struct
         *
         * @param  journal	- journal struct loaded from extmem journal index
         */
		static int _empty_journal(struct_journal* journal);
  
		// constructor and destructor is private, because this is static class
		ExtMem(){};
		~ExtMem(){};
};

#endif /* EXTMEM_H */

#endif /* TARGETS DEFINED */
