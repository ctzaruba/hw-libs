#include "byzance.h"
#include "LoWPANNDInterface.h"
#include "NetworkInterface.h"
#include "socket_api.h"
#include "net_interface.h"

#define BYZANCE_OVER_USB 0
#define IPV6_LAN_BROADCAST {0xff,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1}//special LAN broadcast addr

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;
int8_t socket=-1;
bool test_running = false;
uint32_t data=0;
static int tries,err,oks;
InterruptIn but(USR);
Timer to;

/*
 * mode 1 - border router
 * mode 0 - lowpan slave
 */
#define MODE 1

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

int sendall(uint32_t d){
	tries++;
	ns_address_t addr;
	addr.identifier = 61112;
	uint8_t mc_addr[] = IPV6_LAN_BROADCAST;
	memcpy(addr.address,mc_addr,16);	//send everything on multicast address
	return socket_sendto(socket,&addr,(char*)&d,sizeof(d));
}

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void socket_cb(void *ev){
	socket_callback_t *sc = (socket_callback_t*)ev;
	uint8_t buffer[4];
	switch(sc->event_type){
	case SOCKET_TX_DONE:
		//tries++;
		to.reset();
		to.start();
		to_computer("transmit done\n");
		break;
	case SOCKET_DATA:
		to_computer("recieved data len %d\n",sc->d_len);
		to.stop();
		socket_read(socket,NULL,buffer,sizeof(buffer));
		if(memcmp(buffer,&data,sizeof(data)) == 0){
			oks++;
		}
		to_computer("recv num %d\n",data);
		data++;

		to.reset();
		to.stop();
		if(data > 1000){
			to_computer("testing done tries %d err %d oks %d\n",tries,err,oks);
			test_running=false;
			break;
		}
		sendall(data);
		break;
	case SOCKET_TX_FAIL:
		to_computer("transmit failed\n");
		break;
	default:
		to_computer("other event %d\n",sc->event_type);
	}
}

void socket_cb2(void *ev){
	socket_callback_t *sc = (socket_callback_t*)ev;
	uint8_t buffer[4];
	switch(sc->event_type){
	case SOCKET_TX_DONE:
		to_computer("transmit done\n");
		break;
	case SOCKET_DATA:
		to_computer("recieved data len %d\n",sc->d_len);
		ns_address_t addr;
		socket_read(socket,&addr,buffer,sizeof(buffer));
		socket_sendto(socket,&addr,buffer,sizeof(buffer));

		break;
	case SOCKET_TX_FAIL:
		to_computer("transmit failed\n");
		break;
	default:
		to_computer("other event %d\n",sc->event_type);
	}
}

Timer ipshow;

void but_handler(){
#if MODE
	if(!test_running){
		to_computer("test starting\n");
		data=0;
		err=0;
		tries=0;
		oks=0;
		int rc = sendall(data);
		if(rc == 0){
			to_computer("test started\n");
			test_running=true;
			to.start();
		}else{
			to_computer("staritng test failed\n");
		}
	}else{
		to_computer("test is already running\n");
	}
#endif

}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	ipshow.start();

}

void loop(){

	// open socket
	if(socket<0){
		ns_address_t addr;
#if MODE
		socket = socket_open(SOCKET_UDP,61111,socket_cb);
		addr.identifier = 61111;
#else
		socket = socket_open(SOCKET_UDP,61112,socket_cb2);
		addr.identifier = 61112;
#endif
		addr.type = ADDRESS_IPV6;
		int rc = socket_bind(socket,&addr);
		to_computer("socket %d bind rc %d\n",socket,rc);
		but.rise(&but_handler);
	}

	// timeout -> no response
	if(test_running && to.read_ms()>300){
		to_computer("error occured\n");
		err++;
		data++;
		sendall(data);
		to.reset();
		to.start();
	}

	if(ipshow.read_ms()>1000){
		to_computer("ip = %s\n", Byzance::get_ip_address());
		ipshow.reset();
	}


	ThisThread::sleep_for(20);
}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}



