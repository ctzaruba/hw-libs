#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2HttpServer.h"

/*
void YodaG2HttpServer::run(){

	int rc = 0;

	ByzanceLogger::debug("Going make HTTP server\n");

	if(Byzance::_eth == NULL){
		Byzance::_eth = new EthernetInterface();
		ByzanceLogger::debug(">>> _eth created\n");
	} else {
		ByzanceLogger::debug(">>> _eth IS ALREADY EXISTING\n");
	}

    do{
       rc = Byzance::_eth->connect();
       if(rc){
    	   ByzanceLogger::debug("eth connect error %d\n", rc);
    	   Thread::wait(100);
       }
   } while(rc);

	TCPSocketServer svr;
	TCPSocketConnection client;

	bool serverIsListened = false;
	bool clientIsConnected = false;

	if(svr.bind(80)< 0) {
		ByzanceLogger::debug("tcp server bind failed.\n");
		return;
	} else {
		ByzanceLogger::debug("tcp server bind successed.\n");
		serverIsListened = true;
	}

	if(svr.listen(10) < 0) {
		ByzanceLogger::debug("tcp server listen failed.\n");
		return;
	} else {
		ByzanceLogger::debug("tcp server is listening...\n");
	}

	while (serverIsListened) {
		//blocking mode(never timeout)
		if(svr.accept(client)<0) {
			ByzanceLogger::debug("failed to accept connection.\n");
		} else {
			ByzanceLogger::debug("connection success!\nIP: %s\n",client.get_address());
			clientIsConnected = true;

			while(clientIsConnected) {
				char buffer[1024] = {};
				switch(client.receive(buffer, 1023)) {
					case 0:
						ByzanceLogger::debug("recieved buffer is empty.\n");
						clientIsConnected = false;
						break;
					case -1:
						ByzanceLogger::debug("failed to read data from client.\n");
						clientIsConnected = false;
						break;
					default:
						ByzanceLogger::debug("Recieved Data: %d\n\n%.*s\n",strlen(buffer),strlen(buffer),buffer);
						if(buffer[0] == 'G' && buffer[1] == 'E' && buffer[2] == 'T' ) {
							ByzanceLogger::debug("GET request incomming.\n");
							if (buffer[3] == ' ' && buffer[4] == '/' && buffer[5] == 'b' && buffer[6] == 't' && buffer[7] == 'n' && buffer[8] == '1') {
								char *responseHtml = (char *)"Button triggered.";
								char echoHeader[256] = {};
								sprintf(echoHeader,"HTTP/1.1 303 See Other\n\rLocation: /\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
								client.send(echoHeader,strlen(echoHeader));
								client.send(responseHtml,strlen(responseHtml));
								clientIsConnected = false;
								ByzanceLogger::debug("btn1 done.\n");
								Byzance::digital_output_set_value("10", true);
								Byzance::digital_output_set_value("10", false);
							} else {
								//setup http response header & data
								char responseHtml[2048] = {};
								sprintf(responseHtml,
									"<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Byznce Yoda G2</title></head>"
									"<body style=\"background-color: #159ab5; color: white; text-align: center; font-family: sans-serif; text-shadow: 0px 0px 7px #222;\">"
									"<h1 style=\"text-align: center; font-family: sans-serif;\">Byzance Yoda G2</h1>"
									"<a href=\"/btn1\" style=\"display: inline-block; width: 200px; height: 40px; background-color: seagreen; box-shadow: 0 0 10px #111; color: white; text-decoration: none; font-family: sans-serif; line-height: 40px; font-size: 22px;\">Klikni!</a>"
									"<br>"
									"<h2>Registred inputs:</h2>"
									"<table style=\"display:inline-block;\">");
								for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); ++i) {
									sprintf(responseHtml + strlen(responseHtml),
										"<tr><td style=\"text-align: right;\">Digital input %s =</td><td>%s</td></tr>",
										(*ByzanceCore::_digitalInputs)[i].get_name(),
										(*ByzanceCore::_digitalInputs)[i].get_last_value()?"<span style=\"color:lime;\">true</span>":"<span style=\"color:red;\">false</span>"
									);
								}
								for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); ++i) {
									sprintf(responseHtml + strlen(responseHtml),
										"<tr><td style=\"text-align: right;\">Analog input %s =</td><td><span style=\"color:pink;\">%f</span></td></tr>",
										(*ByzanceCore::_analogInputs)[i].getName(),
										(*ByzanceCore::_analogInputs)[i].getLastValue()
									);
								}
								sprintf(responseHtml + strlen(responseHtml),
									"</table>"
									"<h2>Request:</h2>"
									"<pre style=\"border: 1px solid black; background-color: #222; color: silver; display: inline-block; width: 50%%; overflow: scroll; text-align: left; padding: 10px; box-shadow: 0 0 10px #111;\">%s</pre>"
									"</body></html>",
									buffer);
								char echoHeader[256] = {};
								sprintf(echoHeader,"HTTP/1.1 200 OK\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
								client.send(echoHeader,strlen(echoHeader));
								client.send(responseHtml,strlen(responseHtml));
								clientIsConnected = false;
								ByzanceLogger::debug("echo back done.\n");
								Thread::wait(10);
							}
						}
						break;
				}
			}
			ByzanceLogger::debug("close connection.\ntcp server is listening...\n");
			client.close();
		}
	}


}
*/

#endif /* TARGET_BYZANCE_YODAG2 */
