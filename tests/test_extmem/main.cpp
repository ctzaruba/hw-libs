#include "mbed.h"
#include "byzance.h"
#include "ExtMem.h"
#include "extmem_config.h"
 
#define DATA_SIZE		(int)1024
#define DATA_ITERATION	64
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
int size		= DATA_SIZE*DATA_ITERATION;
int bytes_ok	= 0;
int bytes_err	= 0;

// konstruktory
Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GREEN);
DigitalOut ledBlu(LED_BLUE);

ExtMem *extmem;

Timer t;

float time_operation = 0;

Thread thread1;
Thread thread2;

osThreadId mainThreadID;

#define SIGNAL_READ_DATA		0x01
#define SIGNAL_WRITE_DATA		0x02

#define SIGNAL_READ1_FINISHED	0x04
#define SIGNAL_READ2_FINISHED	0x08

#define SIGNAL_WRITE1_FINISHED	0x10
#define SIGNAL_WRITE2_FINISHED	0x20

void thread1_function() {

	Timer tim1;
	float time1 = 0;

	int ok1		= 0;
	int err1	= 0;

	int i 		= 0;
	int j 		= 0;

	osEvent evt;

	while(1){

		ok1		= 0;
		err1	= 0;

		// wait for any signal
		evt = Thread::signal_wait(0, osWaitForever);

		/*
		 * READ SIGNAL RECEIVED
		 */
		if((evt.value.signals & SIGNAL_READ_DATA) && evt.status == osEventSignal){

			tim1.start();

			pc.printf("thread1 READ start\n");

			// read data
			for(i=0; i<DATA_ITERATION; i++){
				//pc.printf("Pass %04d/%04d: Reading %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
				extmem->read_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_read, DATA_SIZE);

				// compare data
				for(j=0; j<DATA_SIZE; j++){
					if(buffer_read[j] == buffer_write[j]){
						ok1++;
					} else {
						pc.printf("thread1 read = 0x%02X, write = 0x%02X\n", buffer_read[j], buffer_write[j]);
						err1++;
					}
				}
			}

			tim1.stop();

			pc.printf("thread1 %d expected to read\n", size);
			pc.printf("thread1 %d bytes ok\n", ok1);
			pc.printf("thread1 %d bytes error\n", err1);

			// time in seconds
			time1 = tim1.read_ms()/1000.0;

			pc.printf("thread1 read speed = %f kB/s (%f sec)\n", ((float)size/1024)/time1, time1);

			tim1.reset();

			osSignalSet(mainThreadID, SIGNAL_READ1_FINISHED);
		}

		/*
		 * WRITE SIGNAL RECEIVED
		 */
		if((evt.value.signals & SIGNAL_WRITE_DATA) && evt.status == osEventSignal){

			pc.printf("thread1 WRITE start\n");

			tim1.start();

			// write data
			for(i=0; i<DATA_ITERATION; i++){
				//pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
				extmem->write_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_write, DATA_SIZE, DATA_AUTOERASE);
			}

			tim1.stop();

			// time in seconds
			time1 = tim1.read_ms()/1000.0;

			pc.printf("thread2 write speed = %f kB/s (%f sec)\n", ((float)size/1024)/time1, time1);

			tim1.reset();

			osSignalSet(mainThreadID, SIGNAL_WRITE1_FINISHED);
		}

	}

	//thread1.terminate();
}

void thread2_function() {

	Timer tim2;
	float time2 = 0;

	int ok2		= 0;
	int err2	= 0;
	int i 		= 0;
	int j 		= 0;

	osEvent evt;

	while(1){

		ok2		= 0;
		err2	= 0;

		// wait for any signal
		evt = Thread::signal_wait(0, osWaitForever);
		if((evt.value.signals & SIGNAL_READ_DATA) && evt.status == osEventSignal){

			tim2.start();

			pc.printf("thread2 READ start\n");

			// read data
			for(i=0; i<DATA_ITERATION; i++){
				//pc.printf("Pass %04d/%04d: Reading %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
				extmem->read_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_read, DATA_SIZE);

				// compare data
				for(j=0; j<DATA_SIZE; j++){
					if(buffer_read[j] == buffer_write[j]){
						ok2++;
					} else {
						pc.printf("thread2 read = 0x%02X, write = 0x%02X\n", buffer_read[j], buffer_write[j]);
						err2++;
					}
				}
			}

			tim2.stop();

			pc.printf("thread2 %d expected to read\n", size);
			pc.printf("thread2 %d bytes ok\n", ok2);
			pc.printf("thread2 %d bytes error\n", err2);

			// time in seconds
			time2 = tim2.read_ms()/1000.0;

			pc.printf("thread2 read speed = %f kB/s (%f sec)\n", ((float)size/1024)/time2, time2);

			tim2.reset();

			osSignalSet(mainThreadID, SIGNAL_READ2_FINISHED);
		}

		/*
		 * WRITE SIGNAL RECEIVED
		 */
		if((evt.value.signals & SIGNAL_WRITE_DATA) && evt.status == osEventSignal){

			pc.printf("thread2 WRITE start\n");

			tim2.start();

			// write data
			for(i=0; i<DATA_ITERATION; i++){
				//pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
				extmem->write_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_write, DATA_SIZE, DATA_AUTOERASE);
			}

			tim2.stop();

			// time in seconds
			time2 = tim2.read_ms()/1000.0;

			pc.printf("thread2 write speed = %f kB/s (%f sec)\n", ((float)size/1024)/time2, time2);

			tim2.reset();

			osSignalSet(mainThreadID, SIGNAL_WRITE2_FINISHED);
		}
	}

	//thread2.terminate();
}

void pre_init(){

	ByzanceLogger::init(&pc);
	pc.baud(115200);

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

/*
 * Maximum speed is described here
 *
 * https://www.xeltek.com/resources/technical-articles/ic-manufacturers/programming-time-for-micron-memory-device/
 *
 * N25Q	Program (Sec)	Verify (Sec)	Erase (Sec)	Blank Check (Sec)	x4 programming supported (Y/N )	Clock Speed
 * 64Mb	24.87	        6.6	            37.5	    5.85	            Yes (256 Byte)	                16M
 *
 */

/*
 * Other source
 *
 * http://www.macronix.com/Lists/ApplicationNote/Attachments/1947/AN0244V1%20-%20Comparing%20Micron%20N25Q128A%20with%20Macronix%20MX25U12835F.pdf
 *
 * Speed:
 * page program - 0.5ms to 5 ms - 256 bytes page
 * erase 64KB sector 700ms to 3s
 */

void init() {

	Byzance::led_module(false);

	osEvent evt;

	// acquire main thread ID for future use
    mainThreadID = osThreadGetId();

	pc.printf("Extmem test!\n");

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

	// start another 2 threads
	thread1.start(&thread1_function);
	thread2.start(&thread2_function);

	pc.printf("Waiting a few seconds to settle down...\n");
	ThisThread::sleep_for(10000);
	pc.printf("Waiting finished\n");

	pc.printf("Testing to write size = 0\n");

	extmem->write_data(DATA_PART, 0, buffer_write, 0, false);

	pc.printf("Test finished\n");

	// randomize and generate offset
	time_t timestamp = 0;
	timestamp = time(NULL);
	srand(timestamp);
	uint32_t offset = rand()%256;
	pc.printf("Timestamp used as random seed = %u\n", timestamp);
	pc.printf("Random data offset = %u\n", offset);

	//size = DATA_SIZE*DATA_ITERATION;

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

		t.start();

		extmem->erase_subsectors(subsector_begin, subsector_counter);

		pc.printf("Erasing finished\n");

		t.stop();

		// time in seconds
		time_operation = t.read_ms()/1000.0;

		pc.printf("erase speed = %f kB (%f sec)/s\n", ((float)size/1024)/time_operation, time_operation);

	}

	// generate data
	for(i=0; i<DATA_SIZE; i++){
		buffer_write[i] = i + offset;
	}

	t.reset();
	t.start();

	// write data
	for(i=0; i<DATA_ITERATION; i++){
		//pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem->write_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_write, DATA_SIZE, DATA_AUTOERASE);
	}

	t.stop();

	// time in seconds
	time_operation = t.read_ms()/1000.0;

	pc.printf("write speed = %f kB/s (%f sec)\n", ((float)size/1024)/time_operation, time_operation);

	t.reset();
	t.start();

	// read data
	for(i=0; i<DATA_ITERATION; i++){
		//pc.printf("Pass %04d/%04d: Reading %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem->read_data(DATA_PART, DATA_OFFSET + i*DATA_SIZE, buffer_read, DATA_SIZE);

		// compare data
		for(j=0; j<DATA_SIZE; j++){
			if(buffer_read[j] == buffer_write[j]){
				bytes_ok++;
			} else {
				pc.printf("read = 0x%02X, write = 0x%02X\n", buffer_read[j], buffer_write[j]);
				bytes_err++;
			}
		}
	}

	t.stop();

	pc.printf("%d expected to read\n", size);
	pc.printf("%d bytes ok\n", bytes_ok);
	pc.printf("%d bytes error\n", bytes_err);

	// time in seconds
	time_operation = t.read_ms()/1000.0;

	pc.printf("read speed = %f kB/s (%f sec)\n", ((float)size/1024)/time_operation, time_operation);

	pc.printf("synchronous stage finished\n");
	pc.printf("---------------------------\n");

	/*
	 * Read stage
	 */

	thread1.signal_set(SIGNAL_READ_DATA);
	thread2.signal_set(SIGNAL_READ_DATA);

	// wait for both threads to finish read
	evt = Thread::signal_wait(SIGNAL_READ1_FINISHED|SIGNAL_READ2_FINISHED, osWaitForever);

	pc.printf("thread read stage finished\n");
	pc.printf("---------------------------\n");

	ThisThread::sleep_for(1000);

	/*
	 * Write stage
	 */

	thread1.signal_set(SIGNAL_WRITE_DATA);
	thread2.signal_set(SIGNAL_WRITE_DATA);

	// wait for both threads to finish write
	evt = Thread::signal_wait(SIGNAL_WRITE1_FINISHED|SIGNAL_WRITE2_FINISHED, osWaitForever);

	pc.printf("thread write stage finished\n");
	pc.printf("---------------------------\n");

	ThisThread::sleep_for(1000);

	/*
	 * Combined stage
	 */

	thread1.signal_set(SIGNAL_READ_DATA);
	thread2.signal_set(SIGNAL_WRITE_DATA);

	// wait for both threads to finish write
	evt = Thread::signal_wait(SIGNAL_READ1_FINISHED|SIGNAL_WRITE2_FINISHED, osWaitForever);

	pc.printf("thread combined stage finished\n");
	pc.printf("---------------------------\n");

}

// pokud test probehl spravne, blika GRN
// pokud se spatne zapsal alespon jediny chybny byte, blika RED

void loop(){

	if(bytes_err){
		ledRed = 1;
	} else {
		ledGrn = 1;
	}


	ThisThread::sleep_for(200);

	if(bytes_err){
		ledRed = 0;
	} else {
		ledGrn = 0;
	}

	ThisThread::sleep_for(200);

}

