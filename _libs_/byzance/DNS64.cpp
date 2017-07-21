/*
 * DNS64.cpp
 *
 *  Created on: 17. 7. 2017
 *      Author: martin
 */

#include "DNS64.h"
#include "nat64_dri.h"
NetworkInterface** DNS64::_eth;


/*
 * DNS64::init(NetworkInterface **itf, uint16_t port)
 *
 * function should open UDP socket for specified port and add callback to it
 *
 * itf - interface to resolve hostname to IPv4 from
 * port - port to open socket on (optional, default 53)
 *
 */
int8_t DNS64::init(NetworkInterface **itf, uint16_t port){
	printf("DNS64: init called\n");
	_eth=itf;
	int8_t ret;
	ret = socket_open(SOCKET_UDP,port,DNS64::_socket_cb);
	if(ret<0){
		printf("DNS64: failed to open socket %d\n",ret);
		return ret;
	}
	return 0;

}

void DNS64::_socket_cb(void *ev){
	printf("DNS64: socket event\n");
	socket_callback_t *sc = (socket_callback_t*)ev;
	switch(sc->event_type){
	case SOCKET_DATA:{
		printf("DNS64: received data len %d\n",sc->d_len);
		uint8_t buf[512];		//RFC says this is maximum size
		ns_address add;
		int16_t ret = socket_read(sc->socket_id,&add,buf,sizeof(buf));
		if(ret < 0){
			printf("DNS64: error reading from socket %d\n",ret);
			return;
		}
		printf("DNS64: read %d bytes from socket\n",ret);
		dns_header_t *p;
		p=(dns_header_t *)buf;
		if(p->flags == htons(0x0100)){
			printf("DNS64: message is standart query\n");
		}else{
			printf("NAT64: invalid flags\n");
		}
		if(p->qs != htons(1)){
			printf("DNS64: number of queries is %d, maximum supported is 1\n",htons(p->qs));
		}
		uint16_t l = strlen((char *)buf+sizeof(dns_header_t));
		if(l > 255){		//maximum hostname len
			printf("DNS64: hostname exceeded maximum len\n");
			return;
		}
		uint16_t len=0;
		uint8_t iter=0;
		char name[255];
		while(buf[sizeof(dns_header_t)+len]){
			len+=buf[sizeof(dns_header_t)+len]+1;
			printf("first char %d\n",buf[sizeof(dns_header_t)+len]);
			iter++;
			if(iter>16 || len>255){
				printf("bad msg, too many subdomains or name too long\n");
				return;
			}
		}
		memcpy(name,buf+sizeof(dns_header_t)+1,len);
		len=0;
		while(buf[sizeof(dns_header_t)+len]){
			len+=buf[sizeof(dns_header_t)+len]+1;
			if(buf[sizeof(dns_header_t)+len] == 0)
				break;
			name[len-1]='.';
		};
		name[l] = 0;
		printf("asking for %s\n",name);
		SocketAddress rem_addr;
		if(*_eth != NULL){
			ret = (*_eth)->gethostbyname(name,&rem_addr,NSAPI_IPv4);
			if(ret == 0){
				printf("DNS64: solved ip for %s is %s\n",name,rem_addr.get_ip_address());
			}else{
				printf("DNS64: get by hostname returned %d\n",ret);
				return;
			}
		}else{
			printf("NAT64: eth is null!\n");
			return;
		}
		//
		dns_AAAAresponse_t resp = {
				htons(0xc00c),	//name for first query offset
				htons(0x001c),	//AAAA record
				htons(0x0001),	//class
				htonl(0x15180),	//timeout
				htons(16),		//number of IPv6 address bytes
				NAT_PREFIX		//fill NAT prefix
		};
		p->flags=htons(0x8180);		//set flags response, etc.
		p->ans=htons(1);			//number of answers is one
		memcpy(&resp.ipv6[12],rem_addr.get_ip_bytes(),4);					//build IP in response - add last bytes to NAT_PREFIX
		memcpy((char *)buf+sizeof(dns_header_t)+l+4+1,&resp,sizeof(resp));
		//and send the buffer with response
		ret = socket_sendto(sc->socket_id,&add,buf,sizeof(dns_header_t)+l+5+sizeof(resp));
		if(ret != 0){
			printf("DNS64: sending to socket failed - remote address is maybe not registered yet\n");
			return;
		}

	}
		break;
	case SOCKET_TX_FAIL:
		printf("DNS64: transmit failed\n");
		break;
	case SOCKET_TX_DONE:
		printf("DNS64: transmit done\n");
		break;
	default:
		printf("DNS64: other event %d\n",sc->event_type);
	}
}
