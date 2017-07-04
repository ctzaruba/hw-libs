#include "byzance.h"
#include "LowpanBR.h"
#include "mbed.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#include "NanostackRfPhyAtmel.h"
#include "NanostackInterface.h"
#include "rf_wrapper.h"
extern NanostackRfPhyAtmel rf_phy;
extern LoWPANNDInterface mesh;
NetworkInterface* network;

rtos::Thread *thread;

TCPSocket* sock;

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	ByzanceLogger::init(&pc);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void _thread_handler(){
	ns_hal_init(NULL, 12000, NULL, 0);	//inicializace RAM
	mesh.initialize(&rf_phy);			//inicializace mesh api

	network = (NetworkInterface*)&mesh;

	int error = 0;
	do{

		printf("conecting to mesh\n");
		// 0 on success, negative when error
		error = network->connect();

		if (error) {	//tato metoda je blokujici
			printf("Connection failed! %d\n", error);
		}

	} while(error);

	printf("connected\n");

	while (network->get_ip_address()==NULL){
	        Thread::wait(500);
	}
	printf("IP OK\n");

	while (network->get_mac_address()==NULL){
	        Thread::wait(500);
	}
	printf("MAC OK\n");

	sock = new TCPSocket(network);	//socket nad pretypovanym mesh interfacem
	SocketAddress address;
	char ip[16] = {0x00,0x64,0xFF,0x9B,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 192,168,67,137};//ipv6 adresa - NAT64 prefix + 4B IPv4 adresy
	address.set_ip_bytes(ip, NSAPI_IPv6);	//nastavim bajty a typ adrese
	address.set_port(61112);				//cilovy port
	sock->set_blocking(true);
	//sock->set_timeout(2000);
	sock->bind(1235);						//zdrojovy port
    sock->connect(address);					//provede se trojcestny handshake, po uspesnem spojeni se pokracuje dale

    uint8_t data[]="ahojahoj\n";				//testovaci data
    int rc = 0;

    printf("SOCKET OK\n");

	while(1){
		printf("info: mesh IPv6 is %s\n",network->get_ip_address());
		printf("info: mesh MAC is %s\n",network->get_mac_address());
		printf("sending example packet\n");
		rc = sock->send(data, sizeof(data));		//odeslani testovacich dat kazdou sekundu
		if(rc==sizeof(data)){
			printf("sent successfully\n");
		} else {
			printf("send error = %d\n", rc);
		}
		Thread::wait(5000);
	}
}

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    printf("Waiting for init...\n");
	thread = new rtos::Thread(osPriorityNormal, 2000);		//vytvorit obsluhujici vlakno
	thread->start(&_thread_handler);						//spustit jej
}

void loop(){
	//pc.printf("ip=%s ipv6\n", Byzance::get_ip_address());
	Thread::wait(1000);
}





