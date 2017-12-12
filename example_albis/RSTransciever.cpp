/*
 * RSTransciever.cpp
 *
 *  Created on: 12. 10. 2017
 *      Author: martin
 */

#include "RSTransciever.h"

DigitalOut ledGreen(LED_GREEN);
NetworkInterface *RSTransciever::_itf;
int8_t RSTransciever::_socket;
char RSTransciever::_br_ip[64];
RSMode RSTransciever::_mode;
RawSerial *RSTransciever::_serial;
DigitalOut *RSTransciever::_dir;
osThreadId RSTransciever::_thread_id;
DigitalOut L2(Y12);
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

int RSTransciever::init(RSMode mode,LoWPANNDInterface *mesh, RawSerial *s, PinName dir) {
	RSTRANSCIEVER_INFO("RSTransciever: intiating\n");
	if(mode == MODE_CENTRAL){
		RSTRANSCIEVER_ERROR("RSTransciever: error - invalid configuration (cant be central with mesh interface)\n");
		return -1;
	}
	_dir = new DigitalOut(dir);
	_serial = s;
	_itf = (NetworkInterface*)mesh;
	mesh->getRouterIpAddress(_br_ip,sizeof(_br_ip));
	_prepare_socket(mode);
	_mode = MODE_PERIPHERAL;
	return 0;
}

int RSTransciever::init(RSMode mode, RawSerial *s){
	RSTRANSCIEVER_INFO("RSTransciever: intiating\n");
	if(mode == MODE_PERIPHERAL){
		RSTRANSCIEVER_ERROR("RSTransciever: error - invalid configuration (cant be central without mesh interface)\n");
		return -1;
	}
	_serial = s;
	_prepare_socket(mode);
	_mode = MODE_CENTRAL;
}

int RSTransciever::send(uint8_t *data, uint16_t len){
	ns_address_t addr;

	addr.type = ADDRESS_IPV6;
	if(_mode == MODE_CENTRAL){
		addr.identifier = RS_PERIPHERAL_PORT;
		uint8_t mc_addr[] = IPV6_LAN_BROADCAST;
		memcpy(addr.address,mc_addr,16);	//send everything on multicast address
	}
	else if(_mode == MODE_PERIPHERAL){
		addr.identifier = RS_CENTRAL_PORT;
		ip6_addr_t br;
		int rc = ip6addr_aton(_br_ip,&br);
		memcpy(addr.address,&br,16);	//send everyting on border router ip
	}
	else{
		RSTRANSCIEVER_ERROR("RSTransciever: invalid mode!\n");
	}
	RSTRANSCIEVER_INFO("RSTransciever: sending msg len %d\n",len);
	return socket_sendto(_socket,&addr,data,len);
}

int RSTransciever::_prepare_socket(RSMode mode){
	RSTRANSCIEVER_INFO("RSTransciever: preparing socket\n");
	if(mode == MODE_CENTRAL){		//open socket on the right port
		_socket = socket_open(SOCKET_UDP,RS_CENTRAL_PORT,_socket_cb);
	}else if(mode == MODE_PERIPHERAL){
		_socket = socket_open(SOCKET_UDP,RS_PERIPHERAL_PORT,_socket_cb);
	}
	RSTRANSCIEVER_INFO("RSTransciever: socket id is %d\n",_socket);
	ns_address_t addr;
	memcpy(addr.address,ns_in6addr_any,16);
	if(mode == MODE_CENTRAL){
		addr.identifier = RS_CENTRAL_PORT;
	}else if(mode == MODE_PERIPHERAL){
		addr.identifier = RS_PERIPHERAL_PORT;
	}

	addr.type = ADDRESS_IPV6;
	int rc = socket_bind(_socket,&addr);
	if(rc < 0){
		RSTRANSCIEVER_ERROR("RSTransciever: error binding socket %d\n",rc);
	}
	RSTRANSCIEVER_INFO("RSTransciever: socket_bind ret %d\n",rc);
}

void RSTransciever::_socket_cb(void *ev){
	socket_callback_t *sc = (socket_callback_t*)ev;
	uint8_t buffer[RS_MAX_MSG_LEN];
	switch(sc->event_type){
	case SOCKET_TX_DONE:
		RSTRANSCIEVER_TRACE("RSTransciever: transmit done\n");
		break;
	case SOCKET_DATA:
		ledGreen=LED_STATE_ON;
		RSTRANSCIEVER_INFO("RSTransciever: recieved data len %d\n",sc->d_len);
		socket_read(_socket,NULL,buffer,sizeof(buffer));


		if(_mode == MODE_PERIPHERAL)
			*_dir = 1;

		_thread_id = Thread::gettid();

		for(uint16_t i=0; i < RS_MAX_MSG_LEN && i < sc->d_len;i++){
			_serial->putc(buffer[i]);
		}
		Thread::wait(2);
		if(_mode == MODE_PERIPHERAL)
			*_dir = 0;
		ledGreen=LED_STATE_OFF;
		break;
	case SOCKET_TX_FAIL:
		RSTRANSCIEVER_ERROR("RSTransciever: transmit failed\n");
		break;
	default:
		RSTRANSCIEVER_WARNING("RSTransciever: other event %d\n",sc->event_type);
	}
}

void RSTransciever::_char_sent(){
	L2=!L2;
	_serial->attach(NULL,RawSerial::TxIrq);
	osSignalSet(_thread_id,RS_CHAR_SENT);//t_p->signal_set();
}


#if !LWIP_IPV6
/**
 * Check whether "cp" is a valid ascii representation
 * of an IPv6 address and convert to a binary address.
 * Returns 1 if the address is valid, 0 if not.
 *
 * @param cp IPv6 address in ascii representation (e.g. "FF01::1")
 * @param addr pointer to which to save the ip address in network order
 * @return 1 if cp could be converted to addr, 0 on failure
 */
int
RSTransciever::ip6addr_aton(const char *cp, ip6_addr_t *addr)
{
  u32_t addr_index, zero_blocks, current_block_index, current_block_value;
  const char *s;

  /* Count the number of colons, to count the number of blocks in a "::" sequence
     zero_blocks may be 1 even if there are no :: sequences */
  zero_blocks = 8;
  for (s = cp; *s != 0; s++) {
    if (*s == ':') {
      zero_blocks--;
    } else if (!isxdigit(*s)) {
      break;
    }
  }

  /* parse each block */
  addr_index = 0;
  current_block_index = 0;
  current_block_value = 0;
  for (s = cp; *s != 0; s++) {
    if (*s == ':') {
      if (addr) {
        if (current_block_index & 0x1) {
          addr->addr[addr_index++] |= current_block_value;
        }
        else {
          addr->addr[addr_index] = current_block_value << 16;
        }
      }
      current_block_index++;
      current_block_value = 0;
      if (current_block_index > 7) {
        /* address too long! */
        return 0;
      }
      if (s[1] == ':') {
        if (s[2] == ':') {
          /* invalid format: three successive colons */
          return 0;
        }
        s++;
        /* "::" found, set zeros */
        while (zero_blocks > 0) {
          zero_blocks--;
          if (current_block_index & 0x1) {
            addr_index++;
          } else {
            if (addr) {
              addr->addr[addr_index] = 0;
            }
          }
          current_block_index++;
          if (current_block_index > 7) {
            /* address too long! */
            return 0;
          }
        }
      }
    } else if (isxdigit(*s)) {
      /* add current digit */
      current_block_value = (current_block_value << 4) +
          (isdigit(*s) ? (u32_t)(*s - '0') :
          (u32_t)(10 + (islower(*s) ? *s - 'a' : *s - 'A')));
    } else {
      /* unexpected digit, space? CRLF? */
      break;
    }
  }

  if (addr) {
    if (current_block_index & 0x1) {
      addr->addr[addr_index++] |= current_block_value;
    }
    else {
      addr->addr[addr_index] = current_block_value << 16;
    }
  }

  /* convert to network byte order. */
  if (addr) {
    for (addr_index = 0; addr_index < 4; addr_index++) {
      addr->addr[addr_index] = lwip_htonl(addr->addr[addr_index]);
    }
  }

  if (current_block_index != 7) {
    return 0;
  }

  return 1;
}
#endif //!LWIP6
