#include "mbed.h"
#include "rtos.h"

#include "extmem.h"
#include "extmem_config.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);

#if(0)
#include "byzance.h"
#endif

#include "build_datetime.h"

DigitalIn button(USER_BUTTON);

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

    pc.printf("Firmware build datetime is %02d. %02d. %04d - %02d:%02d:%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_LEN4, BUILD_HOUR, BUILD_MINUTE, BUILD_SECOND);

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


    while(true) {

    	/*
    	 * sbira znak po znaku ze seriovky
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
    }
}
