#include "byzance.h"
#include "nsdynmemLIB.h"
#include "socket_api.h"
#include "net_interface.h"
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
int8_t con_stat=-1;
int8_t sc;

void tcp_handler(void *cb){
	socket_callback_t *sc = (socket_callback_t*)cb;
	uint8_t buf[100];
	switch(sc->event_type){
	case SOCKET_DATA:
		while(socket_read(sc->socket_id,NULL,buf,sizeof(buf)) > 0);
		printf("socket data %d\n",sc->d_len);
		break;
	case SOCKET_CONNECT_DONE:
		printf("connect done\n");
		break;
	default:
		printf("other tcp event %x\n",sc->event_type);
	}
}

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){


	ByzanceLogger::init(&pc);
	pc.baud(115200);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(true);
}

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	sc = socket_open(SOCKET_TCP,61112,tcp_handler);
	printf("socket opened %d\n",sc);

}

void loop(){
	if(con_stat<0){
		ns_address add;
		uint8_t ip[]={0x00,0x64,0xFF,0x9B,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 192,168,67,137};
		memcpy(add.address,ip,16);
		add.identifier=61112;
		add.type=ADDRESS_IPV6;
		con_stat = socket_connect(sc,&add,0);
		printf("con stat is %d\n",con_stat);
	}

	const mem_stat_t *heap_info = ns_dyn_mem_get_mem_stat();
    if (heap_info) {
        printf("Heap size: %d reserved: %d reserved max: %d alloc fail: %d\n",heap_info->heap_sector_size,heap_info->heap_sector_allocated_bytes,heap_info->heap_sector_allocated_bytes_max,heap_info->heap_alloc_fail_cnt);
    }
    else{
    	printf("memstat returned NULL\n");
    }
	pc.printf("ip=%s\n", Byzance::get_ip_address());
	Thread::wait(500);
}



