#include "mbed.h"
#include "byzance.h"
#include "ExtMem.h"
#include "extmem_config.h"
 
#define DATA_SIZE		(int)1024
#define DATA_ITERATION	1
#define DATA_PART		EXTPART_USER
#define DATA_OFFSET		0
#define DATA_AUTOERASE	false // default

char buffer_read[DATA_SIZE];
char buffer_write[DATA_SIZE];

// nutne pro predmazani
uint32_t subsector_begin 	= 0;
uint32_t subsector_counter	= 0;

// nutne pro normalni beh
int i 			= 0;
int j 			= 0;
int size		= 0;
int bytes_ok	= 0;
int bytes_err	= 0;

// konstruktory
Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GREEN);
DigitalOut ledBlu(LED_BLUE);

ExtMem *extmem;

void init() {

	Byzance::led_module(false);

	// Init spolecneho SPI.
	ByzanceSpi* _spi = new ByzanceSpi(MEM_MOSI, MEM_MISO, MEM_CLK);

	external_spiflash spi_settings;

	spi_settings.speed	 		= 42000000;
	spi_settings.manID	 		= 0x01;
	spi_settings.memType		= 0x40;

	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	spi_settings.spi_csn		= MEM_CS;

	extmem->init(&spi_settings, _spi);

	pc.baud(115200);

	pc.printf("Extmem test!\n");

	size = DATA_SIZE*DATA_ITERATION;

	if(DATA_AUTOERASE){
		pc.printf("Auto erase is ON!\n");
	} else {
		pc.printf("Auto erase is OFF!\n");

		subsector_begin = extmem->calculate_subsector_index(DATA_PART+DATA_OFFSET);
		// vypočítá počet celých subsektorů použitých k alokaci
		subsector_counter = extmem->calculate_subsector_index(DATA_PART+DATA_OFFSET+size) - extmem->calculate_subsector_index(DATA_PART+DATA_OFFSET);
		// pokud data čouhají o nějaký kus přes celý násobek subsektoru, musí pracovat s celým dalším subsektorem
		if((DATA_PART+DATA_OFFSET+size)%spi_settings.subsector_size) subsector_counter++;

		// TODO: nahradit 4096 za prislusny define
		pc.printf("Erasing %d subsector(s) from subsectors with number %d\n", subsector_counter, subsector_begin);
		pc.printf("Erasing %d byte(s) from address 0x%08X\n", subsector_counter*SPIFLASH_SUBSECTOR_SIZE, subsector_begin*SPIFLASH_SUBSECTOR_SIZE);

		extmem->erase_subsectors(subsector_begin, subsector_counter);

	}

	// generate data
	for(i=0; i<DATA_SIZE; i++){
		buffer_write[i] = i;
	}

	// write data
	for(i=0; i<DATA_ITERATION; i++){
		pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem->write_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_write, DATA_SIZE, DATA_AUTOERASE);
	}

	// read data
	for(i=0; i<DATA_ITERATION; i++){
		pc.printf("Pass %04d/%04d: Reading %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem->read_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_read, DATA_SIZE);

		for(j=0; j<DATA_SIZE; j++){
			if(buffer_read[j] == j%256){
				bytes_ok++;
			} else {
				bytes_err++;
			}
		}
	}

	pc.printf("%d expected to read\n", size);
	pc.printf("%d bytes ok\n", bytes_ok);
	pc.printf("%d bytes error\n", bytes_err);

	pc.printf("---------------------------\n");
}

// pokud test probehl spravne, blika SYS+GRN
// pokud se spatne zapsal alespon jediny chybny byte, blika SYS+RED

void loop(){

	if(bytes_err){
		ledRed = 1;
	} else {
		ledGrn = 1;
	}


	Thread::wait(200);

	if(bytes_err){
		ledRed = 0;
	} else {
		ledGrn = 0;
	}

	Thread::wait(200);

}

