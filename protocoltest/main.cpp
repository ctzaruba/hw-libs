#include "main.h"




DigitalOut myled(LED1);//PE_6);

SerialProtocol Bus1(SERIAL_TX, SERIAL_RX, 115200);	// tx, rx - realny uart


int main() {




    while(1) {
    	//BusDbg.printf("Pokusny text: %d, %d\n\r", BusDbg.x, BusDbg.var);
    	//BusWrls.printf("Pokusny text WRLS: %d, %d\n\r", BusWrls.x, BusWrls.var);

    	myled = 1;
        wait(0.1);
        myled = 0;
        wait(0.1);
    }
}
