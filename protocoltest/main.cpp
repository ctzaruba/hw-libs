#include "mbed.h"
 #include "ByzSer.h"
#include "ByzWrls.h"





DigitalOut myled(LED1);//PE_6);

ByzSer BusDbg(SERIAL_TX, SERIAL_RX, 115200);	// tx, rx - realny uart
ByzWrls BusWrls(PA_9, PA_10, 115200);	// tx, rx - realny uart


int main() {



    while(1) {
    	BusDbg.printf("Pokusny text: %d, %d\n\r", BusDbg.x, BusDbg.var);
    	BusWrls.printf("Pokusny text WRLS: %d, %d\n\r", BusWrls.x, BusWrls.var);

    	myled = 1;
        wait(0.1);
        myled = 0;
        wait(0.1);
    }
}
