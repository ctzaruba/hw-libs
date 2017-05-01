#include "ExtMem.h"

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

SpiFlash			*ExtMem::_extflash;
external_spiflash	*ExtMem::_spi_settings;
external_i2ceeprom	*ExtMem::_i2c_settings;

Extmem_TypeDef		ExtMem::_memtype;
char				*ExtMem::_subsector_buffer;

bool				ExtMem::_initialized;

uint16_t 			ExtMem::_secure_counter;
 
/**
  * @brief  Initialization of external memory
  * @param  settings
  * @retval 0 - ok
  * 		1 - error
  */
ExtMem_t ExtMem::init(struct external_spiflash *settings, ByzanceSpi * byz_spi){

	if(ExtMem::_initialized){
		EXTMEM_ERROR("extmem: init: reinit extmem\n");
		return EXTMEM_REINIT;
	}

	_memtype = EXTMEM_SPIFLASH;

	_spi_settings = (external_spiflash*) malloc(sizeof(external_spiflash));

	// malloc failed
	if(_spi_settings==NULL){
		return EXTMEM_MALLOC_ERROR;
	}
	memcpy(_spi_settings, settings, sizeof(external_spiflash));

	_extflash = new SpiFlash(byz_spi, settings->spi_csn, settings->speed);

	_subsector_buffer = (char*)malloc(_spi_settings->subsector_size);

	// malloc failed
	if(_subsector_buffer == NULL) {
		return EXTMEM_MALLOC_ERROR;
	}

	// from now extmem is initialised
	// its necessary to enable related flag (right here) before read or write (which follows)
	_initialized = 1;

	/*
	 * There is something in journal sector
	 * Move it to the proper place.
	 */
	int rc = 0;
	rc = _handle_journal();
	if(rc){
		EXTMEM_ERROR("extmem: init: unhandled journal found and fixed\n");
	} else {
		EXTMEM_TRACE("extmem: init: journal empty\n");
	}

	return EXTMEM_OK;
}

ExtMem_t ExtMem::secure_write(uint32_t address, uint32_t offset, void * data, uint32_t size){

	// velikost dat je větší než journal
	if(size>_spi_settings->subsector_size){
		EXTMEM_ERROR("extmem: secure_read: requested read size is bigger than allowed journal size\n");
		return EXTMEM_OVERLAP;
	}

	uint32_t blocks = 0;
	uint32_t i = 0;
	uint32_t j = 0;
	uint32_t zacatek_cteni	= 0;
	uint32_t konec_cteni	= 0;
	uint32_t delka_cteni	= 0;
	uint32_t nahrazeni_zacatek	= 0;
	uint32_t precteno = 0;

	// vypočítá počet celých stránek použitých k čtení
	blocks = calculate_subsector_index(address + offset + size) - calculate_subsector_index(address+offset);

	// pokud data čouhají o nějaký kus přes celý násobek stránky, musí pracovat s celou další stránkou
	if((address+offset+size)%_spi_settings->subsector_size){
		blocks++;
	}

	EXTMEM_TRACE("extmem: secure_write: budu pracovat s %d bloky dat\n", blocks);

	zacatek_cteni = address+offset;

	// vyrobím si strukturu pro secure index
	struct_journal journal;
	journal.dest_addr	= calculate_subsector_begin(zacatek_cteni);
	journal.blocks		= blocks;

	for(i = 0; i<blocks; i++){

		// přečte požadovaný sektor
		// čtení končí jinde, než na konci aktuálního SUBSEKTORU (čtu asi víc subsektorů)
		if((address + offset + size)<=calculate_subsector_begin(zacatek_cteni)+_spi_settings->subsector_size){
			konec_cteni = address + offset + size;

		// čtu málo dat a všechny se vlezou do současného subsektoru
		} else {
			konec_cteni = calculate_subsector_begin(zacatek_cteni)+_spi_settings->subsector_size;
		}

		delka_cteni = konec_cteni - zacatek_cteni;

		EXTMEM_TRACE("extmem: secure_write: ctu data 0x%08X, delka %d bytu \n", calculate_subsector_begin(zacatek_cteni), _spi_settings->subsector_size);

		// nactu subsektor dat
		//for(j=0; j<(_spi_settings->subsector_size/_spi_settings->page_size); j++){
			//_extflash->read(calculate_subsector_begin(zacatek_cteni) + j*_spi_settings->page_size, _subsector_buffer + j*_spi_settings->page_size, _spi_settings->page_size);
		//}
		read_data(calculate_subsector_begin(zacatek_cteni), 0, _subsector_buffer, _spi_settings->subsector_size);

		nahrazeni_zacatek = zacatek_cteni - calculate_subsector_begin(zacatek_cteni);

		EXTMEM_TRACE("extmem: secure_write: beru pozadovane data od %d a strkam je do bloku od %d, celkem %d bytu\n", precteno, nahrazeni_zacatek, delka_cteni);

		memcpy((_subsector_buffer+nahrazeni_zacatek), (char*)((char*)data + precteno), delka_cteni);

		EXTMEM_TRACE("extmem: secure_write: budu zapisovat do 0x%08X, offset=0x%08X, size=%d\n", EXTPART_SECURE_JOURNAL, i*_spi_settings->subsector_size, _spi_settings->subsector_size);

		// ulozim subsektor dat do journalu
		write_data(EXTPART_SECURE_JOURNAL, i*_spi_settings->subsector_size, _subsector_buffer, _spi_settings->subsector_size);

		precteno 		+= delka_cteni;
		zacatek_cteni	+= delka_cteni;
	}

	EXTMEM_TRACE("extmem: secure_write: kopirovani do journalu OK\n");

	// odted jsou data v journalu platne

	// ulozim si tuto informaci do journal indexu
	write_data(EXTPART_SECURE_INDEX, 0, &journal, sizeof(journal));

	EXTMEM_TRACE("extmem: secure_write: v journalu vemu %d bloku dat a presunu je do 0x%08X\n", journal.blocks, journal.dest_addr);

	// zkopcim data z journalu tam kam patri
	for(i = 0; i<blocks; i++){
		read_data(EXTPART_SECURE_JOURNAL,	i*_spi_settings->subsector_size, _subsector_buffer, _spi_settings->subsector_size);
		write_data(journal.dest_addr, 		i*_spi_settings->subsector_size, _subsector_buffer, _spi_settings->subsector_size);

		EXTMEM_TRACE("extmem: secure_write: vzal jsem data z 0x%08X a strcil jsem je do 0x%08X\n", EXTPART_SECURE_JOURNAL + i*_spi_settings->subsector_size, journal.dest_addr + i*_spi_settings->subsector_size);

	}

	// vymazu journal index
	journal.blocks		= 0xFFFFFFFF;
	journal.dest_addr	= 0xFFFFFFFF;
	write_data(EXTPART_SECURE_INDEX, 0, &journal, sizeof(journal));

	return EXTMEM_OK;
}

/**
  * @brief  This writes data to external memory
  * @param  address
  * @param  offset
  * @param  *data
  * @param  size
  * @retval ==0 - ok
  * 		!=0 - error
  */
ExtMem_t ExtMem::write_data(uint32_t address, uint32_t offset, void *data, uint32_t size, bool erase){

	// subsector = nejmenší jednotka, která jde SMAZAT, např. 4 KB
	// sector = největší jednotka, která jde smazat, např. 64 KB
	// page = nejmenší jednotka, která jde ZAPSAT, např. 256 B

	// pokud je parametr "erase" nastavený na 1 (default),
	// tato funkce si sama předmazává místo, kam bude zapisovat (pomalejší)
	// a čte/zapisuje po SUBSEKTORECH

	// pokud je parametr "erase" nastavený na 1,
	// tato funkce počítá s tím, že už místo bylo předmazáno někdy předtím
	// a zapisuje po STRÁNKÁCH (je to mnohem rychlejší)

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: write_data: extmem is not initialised\n");
		return EXTMEM_NOT_INITIALISED;
	}

	uint32_t i = 0;
	uint32_t j = 0;

	uint32_t zacatek_zapisu = 0;
	uint32_t konec_zapisu 	= 0;
	uint32_t delka_zapisu	= 0;

	zacatek_zapisu = address+offset;

	uint32_t nahrazeni_zacatek = 0;

	uint32_t zapsano = 0;

	// TODO: přidat kontrolu, jestli zapisuju data v rámci rozsahu adres externí flashky

	/*
	 * PAMĚŤ JE TYPU SPI FLASH
	 */
	if(_memtype==EXTMEM_SPIFLASH){
		uint32_t blocks = 0;

		if(erase==1){
			// vypočítá počet celých subsektorů použitých k alokaci
			blocks = calculate_subsector_index(address + offset + size) - calculate_subsector_index(address+offset);
			// pokud data čouhají o nějaký kus přes celý násobek subsektoru, musí pracovat s celým dalším subsektorem
			if((address+offset+size)%_spi_settings->subsector_size) blocks++;
		} else {
			// vypočítá počet celých stránek použitých k alokaci
			blocks = calculate_page_index(address + offset + size) - calculate_page_index(address+offset);
			// pokud data čouhají o nějaký kus přes celý násobek stránky, musí pracovat s celou další stránkou
			if((address+offset+size)%_spi_settings->page_size) blocks++;
		}

		for(i = 0; i<blocks; i++){

			if(erase==1){
				// pokud je konec čtení jinde, než na konci SUBSEKTORU
				if((address + offset + size)<=calculate_subsector_begin(zacatek_zapisu)+_spi_settings->subsector_size){
					konec_zapisu = address + offset + size;
				} else {
					konec_zapisu = calculate_subsector_begin(zacatek_zapisu)+_spi_settings->subsector_size;
				}
			} else {
				// pokud je konec čtení jinde, než na konci STRÁNKY
				if((address + offset + size)<=calculate_page_begin(zacatek_zapisu)+_spi_settings->page_size){
					konec_zapisu = address + offset + size;
				} else {
					konec_zapisu = calculate_page_begin(zacatek_zapisu)+_spi_settings->page_size;
				}
			}

			delka_zapisu = konec_zapisu - zacatek_zapisu;

			// pokud chci subsektor přemazávat za běhu
			// musím si ho načíst do RAM po jednotlivých stránkách
			// v subsektoru v RAM se nahradí data co potřebuju zapsat
			// subsektor ve externí paměti se přemaže
			// subsektor se zapíše do externí paměti
			if(erase==1){

				//todo: nešlo by toto nějak optimalizovat?!
				// např. místo extflash přímo číst touto třídou bez cyklu?!
				for(j=0; j<(_spi_settings->subsector_size/_spi_settings->page_size); j++){
					_extflash->read(calculate_subsector_begin(zacatek_zapisu) + j*_spi_settings->page_size, _subsector_buffer + j*_spi_settings->page_size, _spi_settings->page_size);
				}

				_extflash->erase_subsector(zacatek_zapisu);

				nahrazeni_zacatek = zacatek_zapisu - calculate_subsector_begin(zacatek_zapisu);

				memcpy((_subsector_buffer+nahrazeni_zacatek), (char*)((char*)data + zapsano), delka_zapisu);

				for(j=0; j<(_spi_settings->subsector_size/_spi_settings->page_size); j++){

					_extflash->write(calculate_subsector_begin(zacatek_zapisu) + j*_spi_settings->page_size, _subsector_buffer + j*_spi_settings->page_size, _spi_settings->page_size);
				}

			// subsektor nechci přemazávat (počítám se tím, že se to udělalo mimo tuto knihovnu)
			// stačí jenom zapsat jednotlivé stránky na místa, kam patří
			} else {
				_extflash->write(zacatek_zapisu, ((char*)data + zapsano), delka_zapisu);
			}

			zapsano 		+= delka_zapisu;
			zacatek_zapisu	+= delka_zapisu;
		}

	}

	/*
	* PAMĚŤ JE TYPU EEPROM
	*/
	else if(_memtype==EXTMEM_I2CEEPROM)
	{

	}
	else
	{
		return EXTMEM_ERROR;
	}

	return EXTMEM_OK;
}

/**
  * @brief  This reads data from external memory
  * @param  address
  * @param  offset
  * @param  *data
  * @param  size
  * @retval 0 - ok
  * 		1 - error
  */
ExtMem_t ExtMem::read_data(uint32_t address, uint32_t offset, void *data, uint32_t size){

	// subsector = nejmenší jednotka, která jde SMAZAT, např. 4 KB
	// sector = největší jednotka, která jde smazat, např. 64 KB
	// page = nejmenší jednotka, která jde ZAPSAT, např. 256 B

	// blok = moje univerzální označení pro stránku, nebo subsektor

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: read_data: extmem is not initialised\n");
		return EXTMEM_NOT_INITIALISED;
	}

	uint32_t i = 0;

	uint32_t zacatek_cteni;
	uint32_t konec_cteni;
	uint32_t delka_cteni;

	uint32_t precteno = 0;

	zacatek_cteni = address+offset;

	// TODO: přidat kontrolu, jestli čtu data v rámci rozsahu adres externí flashky

	/*
	 * PAMĚŤ JE TYPU SPI FLASH
	 */
	if(_memtype==EXTMEM_SPIFLASH)
	{

		uint32_t blocks = 0;

		// vypočítá počet celých stránek použitých k čtení
		blocks = calculate_page_index(address + offset + size) - calculate_page_index(address+offset);
		// pokud data čouhají o nějaký kus přes celý násobek stránky, musí pracovat s celou další stránkou
		if((address+offset+size)%_spi_settings->page_size) blocks++;

		for(i = 0; i<blocks; i++){

			// pokud je konec čtení jinde, než na konci stránky
			if((address + offset + size)<=calculate_page_begin(zacatek_cteni)+_spi_settings->page_size){
				konec_cteni = address + offset + size;
			} else {
				konec_cteni = calculate_page_begin(zacatek_cteni)+_spi_settings->page_size;
			}

			delka_cteni = konec_cteni - zacatek_cteni;

			_extflash->read(zacatek_cteni, ((char*)data + precteno), delka_cteni);

			precteno += delka_cteni;
			zacatek_cteni += delka_cteni;
		}

	}

	/*
	* PAMĚŤ JE TYPU EEPROM
	*/
	else if(_memtype==EXTMEM_I2CEEPROM)
	{

	}
	else

	/*
	 *  paměť je nějaký megačudo typ
	 */
	{
		return EXTMEM_ERROR;
	}

	return EXTMEM_OK;
}

/**
  * @brief  This erases the whole memory
  * @param  none
  * @retval 0 - ok
  * 		1 - error
  */
ExtMem_t ExtMem::erase(void){
	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: erase: extmem is not initialised\n");
		return EXTMEM_NOT_INITIALISED;
	}

	_extflash->erase_chip();
	return EXTMEM_OK;
}

/**
  * @brief  This erases subsectors from given address to given address
  * @param  start_address
  * @param  end_address
  * @retval 0 - ok
  * 		1 - error
  */
ExtMem_t ExtMem::erase_subsectors(uint32_t start_index, uint32_t counter){

	// not initialized
	if(!_initialized){
		EXTMEM_ERROR("extmem: erase_subsectors: extmem is not initialised\n");
		return EXTMEM_NOT_INITIALISED;
	}

	uint32_t i = 0;

	for(i = 0; i<counter; i++){
		_extflash->erase_subsector((start_index + i)*_spi_settings->subsector_size);
	}

	return EXTMEM_OK;
}

/**
  * @brief  This erases sectors from given address to given address
  * @param  start_address
  * @param  end_address
  * @retval 0 - ok
  * 		1 - error
  */
ExtMem_t ExtMem::erase_sectors(uint32_t start_index, uint32_t counter){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: erase_sectors: reinit extmem\n");
		return EXTMEM_NOT_INITIALISED;
	}

	uint32_t i = 0;

	for(i = 0; i<counter; i++){
		_extflash->erase_sector((start_index + i)*_spi_settings->sector_size);
	}

	return EXTMEM_OK;
}

/**
  * @brief  This function calculates index of the flash subsector belonging to given address
  * @param  address
  * @retval index or NULL if not initialized
  */
uint32_t ExtMem::calculate_subsector_index(uint32_t address){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: init: extmem is not initialised\n");
		return 0;
	}

	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(_spi_settings->subsector_size);

	return index;
}

/**
  * @brief  This function calculates index of the flash sector belonging to given address
  * @param  address
  * @retval index or NULL if not initialized
  */
uint32_t ExtMem::calculate_sector_index(uint32_t address){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: calculate_sector_index: extmem is not initialised\n");
		return 0;
	}

	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(_spi_settings->sector_size);

	return index;
}

/**
  * @brief  This function calculates index of the flash page belonging to given address
  * @param  address
  * @retval index or NULL if not initialized
  */
uint32_t ExtMem::calculate_page_index(uint32_t address){

	// not initialized
	if(!_initialized){
		EXTMEM_ERROR("extmem: calculate_page_index: extmem is not initialised\n");
		return 0;
	}

	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(_spi_settings->page_size);

	return index;
}

/**
  * @brief  This function calculates begin of the flash subsector belonging to given address
  * @param  address
  * @retval subsector begin or NULL if not initialized
  */
inline uint32_t ExtMem::calculate_subsector_begin(uint32_t address){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: calculate_subsector_begin: extmem is not initialised\n");
		return 0;
	}

	return ((address/(_spi_settings->subsector_size))*_spi_settings->subsector_size);
}

/**
  * @brief  This function calculates begin of the flash sector belonging to given address
  * @param  address
  * @retval sector begin or NULL if not initialized
  */
inline uint32_t ExtMem::calculate_sector_begin(uint32_t address){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: calculate_sector_begin: extmem is not initialised\n");
		return 0;
	}

	return ((address/(_spi_settings->sector_size)*_spi_settings->sector_size));
}

/**
  * @brief  This function calculates begin of the flash page belonging to given address
  * @param  address
  * @retval page begin or NULL if not initialized
  */
inline uint32_t ExtMem::calculate_page_begin(uint32_t address){

	// not initialized
	if(!_initialized){
		EXTMEM_ERROR("extmem: calculate_page_begin: extmem is not initialised\n");
		return 0;
	}

	return ((address/(_spi_settings->page_size)*_spi_settings->page_size));
}

/**
  * @brief  This function determines subsector size of flash memory
  * @param  none
  * @retval subsector size in bytes or NULL if not initialized
  */
uint32_t ExtMem::get_subsector_size(void){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: calculate_subsector_size: extmem is not initialised\n");
		return 0;
	}

	return _spi_settings->subsector_size;
}

/**
  * @brief  This function determines sector size of flash memory
  * @param  none
  * @retval sector size in bytes or NULL if not initialized
  */
uint32_t ExtMem::get_sector_size(void){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: get_sector_size: extmem is not initialised\n");
		return 0;
	}

	return _spi_settings->sector_size;
}

/**
  * @brief  This function determines page size of flash memory
  * @param  none
  * @retval page size in bytes or NULL if not initialized
  */
uint32_t ExtMem::get_page_size(void){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: get_page_size: extmem is not initialised\n");
		return 0;
	}

	return _spi_settings->page_size;
}

/**
  * @brief  This checks external memory
  * @param  none
  * @retval 0 - ok
  * 		1 - error
  */
bool ExtMem::check_ok(void){

	// not initialized
	if(!_initialized) {
		EXTMEM_ERROR("extmem: check_ok: extmem is not initialised\n");
		return 1;
	}

	char manID = 0;
	char memType = 0;
	char memCap = 0;

	_extflash->get_jedec_id(&manID, &memType, &memCap);

	if(_spi_settings->manID != manID) return 1;
	if(_spi_settings->memType != memType) return 1;
	if(_spi_settings->memCap != memCap) return 1;

	return 0;
}

int ExtMem::_handle_journal(void){

	return 0;

}

#endif /* TARGETS DEFINED */
