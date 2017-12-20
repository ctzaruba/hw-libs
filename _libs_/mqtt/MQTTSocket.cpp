#include "MQTTSocket.h"

REGISTER_DEBUG(MQTTSocket);

Callback<void(void)>	MQTTSocket::_socket_changed_callback;

MQTTSocket::MQTTSocket(){
	connected = 0;
}

MQTTSocket::~MQTTSocket(){
	mysock->close();
	delete mysock;
}

void MQTTSocket::init(NetworkInterface *itf) {

	mysock = new TCPSocket(itf);

	mysock->sigio(&change);
}

int MQTTSocket::connect(char* hostname, int port, int timeout) {

	int rc = -1;

	//mysock->set_blocking(false);
	mysock->set_blocking(true);
	mysock->set_timeout(timeout);

	// 0 on success, negative error code on failure
	rc = mysock->connect(hostname, port);
	if(rc==0){
		connected = 1;
	} else {
		connected = 0;
	}

	return rc;

}

int MQTTSocket::connect(const SocketAddress &address, int timeout) {
	int rc = -1;

	//mysock->set_blocking(false);
	mysock->set_blocking(true);
	mysock->set_timeout(timeout);

	// 0 on success, negative error code on failure
	rc = mysock->connect(address);
	if(rc==0){
		connected = 1;
	} else {
		connected = 0;
	}

	return rc;
}

int MQTTSocket::read(unsigned char* buffer, int len, int timeout) {

	//mysock->set_blocking(false);
	mysock->set_blocking(true);
	mysock->set_timeout(timeout);

	int rc;
	//  Number of received bytes on success, negative error code on failure
	rc = mysock->recv((char*)buffer, len);

	__TRACE("recv vratil %d\n", rc);

	//if(rc<0) connected = 0;


	return rc;

}
  
int MQTTSocket::write(unsigned char* buffer, int len, int timeout) {

	//mysock->set_blocking(false);
	mysock->set_blocking(true);
	mysock->set_timeout(timeout);

	int rc;
	// Number of sent bytes on success, negative error code on failure
	rc = mysock->send((char*)buffer, len);

	//if(rc<0) connected = 0;

	return rc;

}

bool MQTTSocket::is_connected(){
      return connected;
}
  
int MQTTSocket::disconnect(){

	int rc = 0;

	//0 on success, negative error code on failure
	rc = mysock->close();

	if(!rc) connected = 0;

	return rc;
}
  
int MQTTSocket::bind(uint16_t port){
  return mysock->bind(port);
}

void MQTTSocket::change(void){

	if(_socket_changed_callback){
		_socket_changed_callback.call();
	}

}

void MQTTSocket::attach_changed(void (*function)(void)){

	_socket_changed_callback = callback(function);
}
