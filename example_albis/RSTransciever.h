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

#define RS_CENTRAL_PORT 51237
#define RS_PERIPHERAL_PORT 51236
#define RS_MAX_MSG_LEN 255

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
	static int init(RSMode mode,LoWPANNDInterface *mesh);
	static int init(RSMode mode);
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
#if !LWIP_IPV6
	static int	ip6addr_aton(const char *cp, ip6_addr_t *addr);
#endif
};



#endif /* RSTRANSCIEVER_H_ */
