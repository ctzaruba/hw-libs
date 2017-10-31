/*
 * RSTransciever.h
 *
 *  Created on: 12. 10. 2017
 *      Author: martin
 */

#ifndef RSTRANSCIEVER_H_
#define RSTRANSCIEVER_H_

#include "LoWPANNDInterface.h"
#include "NetworkInterface.h"
#include "socket_api.h"
#include "net_interface.h"
#include "ip6_addr.h"
#include "byzance_debug.h"

//logs

#ifndef RSTRANSCIEVER_DEBUGGING
#define RSTRANSCIEVER_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if RSTRANSCIEVER_DEBUGGING
	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define RSTRANSCIEVER_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_LOG(...);			{}
	#endif

	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define RSTRANSCIEVER_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_ERROR(...);			{}
	#endif

	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define RSTRANSCIEVER_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_WARNING(...);		{}
	#endif

	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define RSTRANSCIEVER_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_INFO(...);			{}
	#endif

	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define RSTRANSCIEVER_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_DEBUG(...);			{}
	#endif

	#if RSTRANSCIEVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define RSTRANSCIEVER_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define RSTRANSCIEVER_TRACE(...);			{}
	#endif

#else
	#define RSTRANSCIEVER_LOG(...);				{}
	#define RSTRANSCIEVER_ERROR(...);				{}
	#define RSTRANSCIEVER_WARNING(...);			{}
	#define RSTRANSCIEVER_INFO(...);				{}
	#define RSTRANSCIEVER_DEBUG(...);				{}
	#define RSTRANSCIEVER_TRACE(...);				{}
#endif

//network settings
#define RS_CENTRAL_PORT 	51237
#define RS_PERIPHERAL_PORT 	51236


#define RS_MAX_MSG_LEN 		255

//signals
#define RS_SIGNAL_TIMEOUT 	1<<1
#define RS_SIGNAL_NEW_CHAR 	1
#define RS_CHAR_SENT		1<<2

//link settings
#define RS_BAUDRATE 		19200
#define RS_DELAY 			(uint64_t)((80*1000000)/RS_BAUDRATE)	//8 characters delay; 10/BADRATE = 1 character in us

typedef enum{
	MODE_CENTRAL,
	MODE_PERIPHERAL
} RSMode;

#if !LWIP_IPV6
#define in_range(c, lo, up)  ((u8_t)c >= lo && (u8_t)c <= up)
#define isprint(c)           in_range(c, 0x20, 0x7f)
#define isdigit(c)           in_range(c, '0', '9')
#define isxdigit(c)          (isdigit(c) || in_range(c, 'a', 'f') || in_range(c, 'A', 'F'))
#define islower(c)           in_range(c, 'a', 'z')
#define isspace(c)           (c == ' ' || c == '\f' || c == '\n' || c == '\r' || c == '\t' || c == '\v')
#define xchar(i)             ((i) < 10 ? '0' + (i) : 'A' + (i) - 10)
struct ip6_addr_t {
  u32_t addr[4];
};
#endif
#define IPV6_LAN_BROADCAST {0xff,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1}//special LAN broadcast addr

class RSTransciever{
public:
	static int init(RSMode mode,LoWPANNDInterface *mesh, RawSerial *s, PinName dir);
	static int init(RSMode mode, RawSerial *s);
	static int send(uint8_t *data, uint16_t len);
	//int yield(RSMode mode,LoWPANNDInterface mesh);
protected:
	RSTransciever();
	static int _prepare_socket(RSMode mode);
	static void _socket_cb(void *ev);

	static NetworkInterface *_itf;
	static int8_t _socket;
	static char _br_ip[64];
	static RSMode _mode;
	static RawSerial *_serial;
	static DigitalOut *_dir;
	static void _char_sent();
	static osThreadId _thread_id;
#if !LWIP_IPV6
	static int	ip6addr_aton(const char *cp, ip6_addr_t *addr);
#endif
};



#endif /* RSTRANSCIEVER_H_ */
