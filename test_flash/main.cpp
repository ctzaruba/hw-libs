#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	ByzanceLogger::init(&pc);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

#define TEST_DATA_SIZE 64

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	pc.printf("**************************\n");
	pc.printf("* FLASH TEST\n");
	pc.printf("**************************\n");

	while(!Flash::ready()){
		pc.printf("flash not ready\n");
		Thread::wait(10);
	}

	pc.printf("flash ready\n");

	pc.printf("flash size = %d\n", Flash::size());

	char test_write[TEST_DATA_SIZE];

	// create dummy data
	for(uint32_t i=0; i<TEST_DATA_SIZE; i++){
		test_write[i] = i;
	}

	int rc = 0;

	rc = Flash::write(0, test_write, sizeof(test_write));
	if(rc>0){
		pc.printf("sucessfully written %d bytes\n", rc);
	} else {
		pc.printf("error while write (err=%d)\n", rc);
		while(1){

		}
	}

	char test_read[TEST_DATA_SIZE];
	rc = Flash::read(0, test_read, sizeof(test_read));
	if(rc>0){
		pc.printf("sucessfully read %d bytes\n", rc);
	} else {
		pc.printf("error while read (err=%d)\n", rc);
		while(1){

		}
	}

	uint32_t diff = 0;

	for(uint32_t i = 0; i<TEST_DATA_SIZE; i++){
		if(test_read[i]!=test_write[i]) diff++;
	}

	if(diff){
		pc.printf("error in %d bytes\n", diff);
	} else {
		pc.printf("%d bytes written and read successfully\n", TEST_DATA_SIZE);
	}

}

void loop(){
	Thread::wait(500);
}



