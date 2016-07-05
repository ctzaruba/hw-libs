#include "mbed.h"
#include "rtos.h"

/*
#include <Timer.h>

#include "ProtocolTimeout.h"
#include "CommunicationInterface.h"
#include "SerialPckt.h"
#include "WirelessPckt.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
*/

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

// Debug is slow :)
//#define MQTT_DEBUG 1
//#define BYZANCE_DEBUG pc.printf

#include "byzance.h"
#include "build_datetime.h"

PwmOut		ledSys(LED_SYS);
DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);
//DigitalOut led4(LED4);

//PwmOut ledPwm1(PF_8);
//PwmOut ledPwm2(PE_14);

DigitalIn button(USER_BUTTON);
//AnalogIn ain0(PA_3);

uint8_t sysLedSpeed = 5;

void threadLedPwm(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    ledSys.period(0.005f);
    while(true) {
        for(float p = 0.0f; p < 1.0f; p += 0.05f) {
            ledSys = p;
            Thread::wait(sysLedSpeed*10);
        }
        for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
            ledSys = p;
            Thread::wait(sysLedSpeed*10);
        }
        ledGrn=!ledGrn;
    }
}

BYZANCE_DIGITAL_IN (led_red, {
    ledRed = value;
    pc.printf("DIN1: %d \n", value);
})


BYZANCE_DIGITAL_IN(led_green, {
    ledGrn = value;
    pc.printf("DIN2: %d \n", value);
})

BYZANCE_DIGITAL_IN(din555, {
    pc.printf("DIN555: %d \n", value);
})

BYZANCE_ANALOG_IN(pwmled1, {
    //ledPwm1 = value;
    pc.printf("AIN1: %f \n", value);
})

BYZANCE_ANALOG_IN(ain10, {
    pc.printf("AIN10: %f \n", value);
})


BYZANCE_MESSAGE_IN(test1, ByzanceString, ByzanceBool, ByzanceInt, {
    printf("test1\n");
    printf("arg1=%s\n", arg1);
    printf("arg2=%d\n", arg2);
    printf("arg3=%ld\n", arg3);

});

BYZANCE_MESSAGE_IN(test2, ByzanceFloat, ByzanceFloat, {

    printf("test2\n");
    printf("arg1=%f\n", arg1);
    printf("arg2=%f\n", arg2);

});

BYZANCE_MESSAGE_OUT(click1, ByzanceBool, ByzanceString, ByzanceFloat);

BYZANCE_MESSAGE_OUT(out3, ByzanceInt, ByzanceInt, ByzanceInt, ByzanceInt);

BYZANCE_MESSAGE_OUT(test666, ByzanceString, ByzanceString, ByzanceInt, ByzanceString, ByzanceString, ByzanceFloat, ByzanceBool, ByzanceString);

BYZANCE_DIGITAL_OUT(clicked1);
BYZANCE_ANALOG_OUT(analog1);

intptr_t freeMem()
{
    char   stackVariable;
    void   *heap;
    heap  = malloc(4);
    intptr_t size = (intptr_t)(void*)&stackVariable - (intptr_t)heap;
    free(heap);
    return size;
}

char serialCmd[128];
int	serialCmdLen = 0;
char tmpBuffer[128];
char incommingData = 0;
char c = 0;
int  cCnt = 0;

char mqttIP[4];
uint32_t mqttPort = 0;

int main(int argc, char* argv[])
{
    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    pc.printf("Firmware build datetime is %02d. %02d. %04d - %02d:%02d:%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_LEN4, BUILD_HOUR, BUILD_MINUTE, BUILD_SECOND);
    pc.printf("Waiting for connection...\n");

    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

    //InitCommunication();

    Thread threadPwm(threadLedPwm);


/*
	external_spiflash spi_settings;

	spi_settings.speed	 		= 84000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	//PC_3, PC_2, PB_10, PD_7
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	ExtMem extmem(spi_settings);
*/

    //Byzance::connect("192.168.65.237", 1881); // Tom
    //Byzance::connect("192.168.65.30", 1881); // David
	//Byzance::connect("192.168.65.179", 1881); // Martin

    char bufferWrls[200];

    uint32_t i = 0;

    /*
    for(i=0; i<10; i++){
    	sprintf(bufferWrls, (const char*)"Ahoj Viktore %d\n", (int)i);
    	Wrls.SendData((unsigned char*)bufferWrls, (uint16_t)strlen(bufferWrls));
    	wait_ms(200);
    }
    */

    Byzance_Err_TypeDef res;

	res = Byzance::connect();
	{

		switch(res){
		case BYZANCE_OK:
			pc.printf("Connection OK\n");
			break;
		case BYZANCE_IP_ERROR:
			pc.printf("Connection IP_ERROR\n");
			for(i=0; i<100; i++){
				ledRed=!ledRed;
				wait_ms(10);
			}
			NVIC_SystemReset();
			break;
		case BYZANCE_MQTT_CONNECTION_ERROR:
			pc.printf("Connection MQTT_CONNECTION_ERROR\n");
			for(i=0; i<100; i++){
				ledRed=!ledRed;
				wait_ms(10);
			}
			NVIC_SystemReset();
			break;
		case BYZANCE_MQTT_SUBSCRIBE_ERROR:
			pc.printf("Connection MQTT_SUBSCRIBE_ERROR\n");
			for(i=0; i<100; i++){
				ledRed=!ledRed;
				wait_ms(10);
			}
			NVIC_SystemReset();
			break;
		default:
			// když se TCP spojení nebo MQTT subscribe nepodaří, tak se MCU resetuje
			pc.printf("Connection WTF?!\n");
			NVIC_SystemReset();
		}
	}

    sysLedSpeed = 1;

    bool lastButtonValue = false;

    char test[255];

    int clicked = 0;

    while(true) {

    	/*
    	 * čtení ze sériovky
    	 */
    	if(pc.readable()){
    		c = pc.getc();
    		if(c=='\n'){
    			serialCmdLen = cCnt;
    			cCnt = 0;
    			incommingData = 1;
    		} else if(c=='\r') {
    			// ignoruje \r
    		} else {
    			serialCmd[cCnt] = c;
    			cCnt++;
    		}
    	}

    	if(incommingData){

    		//pc.printf("serialCmdLen = %d\n", serialCmdLen);

    		incommingData = 0;

    		// adress is expected in format 192.168.065.179

    		if(strncmp(serialCmd, "mqttip=", 7) == 0){
    			if(serialCmdLen!=22){
    				pc.printf("Wrong IP size\n");
    			} else {
					strncpy(tmpBuffer, serialCmd+7, (serialCmdLen-7));
					tmpBuffer[(serialCmdLen-7)] = '\0'; // terminační nula
					mqttIP[0] = (tmpBuffer[0]-0x30)*100 + (tmpBuffer[1]-0x30)*10 + tmpBuffer[2]-0x30;
					mqttIP[1] = (tmpBuffer[4]-0x30)*100 + (tmpBuffer[5]-0x30)*10 + tmpBuffer[6]-0x30;
					mqttIP[2] = (tmpBuffer[8]-0x30)*100 + (tmpBuffer[9]-0x30)*10 + tmpBuffer[10]-0x30;
					mqttIP[3] = (tmpBuffer[12]-0x30)*100 + (tmpBuffer[13]-0x30)*10 + tmpBuffer[14]-0x30;
					pc.printf("IP is set to %03d.%03d.%03d.%03d\n", mqttIP[0], mqttIP[1], mqttIP[2], mqttIP[3]);

					//extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP, mqttIP, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP);
					pc.printf("Save succesfull\n");
    			}

    		} else if (strncmp(serialCmd, "mqttport=", 9) == 0) {
    			strncpy(tmpBuffer, serialCmd+9, (serialCmdLen-9));
    			tmpBuffer[(serialCmdLen-9)] = '\0'; // terminační nula
    			mqttPort = atoi(tmpBuffer);
    			pc.printf("Port is set to %04d\n", mqttPort);

    			//extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &mqttPort, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
    			pc.printf("Save succesfull\n");

    		} else if (strncmp(serialCmd, "reset", 5) == 0){
    			HAL_NVIC_SystemReset();
    		} else {
    			pc.printf("Unsupported command\n");
    		}

    		serialCmdLen = 0;
    	}

        if (button != lastButtonValue) {
            lastButtonValue = button;

            pc.printf("CLICK: %d \n", lastButtonValue);

            snprintf(test, sizeof(test), "Click #%d", clicked);

            click1(lastButtonValue, test, 0.6f);

            clicked1(lastButtonValue);

            if (lastButtonValue) {

                //HAL_NVIC_SystemReset();


                analog1(66.55f);

                out3(11, 22, 33, 44);
            } else {
                clicked++;

                test666("Frantisek", "Dobrota", 666, "rodak", "z blizke", 12346.789, true, "vesnice");
            }

            pc.printf("freeMem: %d \n", freeMem());
        }
        Thread::wait(2);
    }
}
