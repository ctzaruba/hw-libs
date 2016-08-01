#include "support_functions.h"

#if defined(TARGET_BYZANCE_YODAG2)
void get_mac_address(char* addr) {
    char mac[6];
    int startAddress = (0x1FFF7800) + (BYZANCE_OTP_MAC_ADDRESS_SECTOR*32);
    int macOffset =  0;
    while(macOffset < (32-6)) {
        if ((*(volatile char *)(startAddress + macOffset)) != 0x00) {
            break;
        }
        ++macOffset;
    }
    mac[0] = *(volatile char *)(startAddress + macOffset + 0);
    mac[1] = *(volatile char *)(startAddress + macOffset + 1);
    mac[2] = *(volatile char *)(startAddress + macOffset + 2);
    mac[3] = *(volatile char *)(startAddress + macOffset + 3);
    mac[4] = *(volatile char *)(startAddress + macOffset + 4);
    mac[5] = *(volatile char *)(startAddress + macOffset + 5);
    sprintf(addr, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
#endif

/*
 * return 0 = OK
 * cokoliv jiného = error
 */

int get_subtopic(string topic, char* subtopic, uint8_t level){

	int start = 0;
	int len = 0;

	// naplní do vektoru pozice lomítka
    vector<int> results = find_location(topic,'/');

    // pokud není dostatek lomítek, vyhodí chybu
    if(results.size()<level) return 1;

    // pokud chci vytáhnout první level, vytahuju subtopic od 0 do prvního lomítka
    if(level==0){
    	start = 0;
    	len = results.at(0);
    }

    // pokud chci vytáhnout poslední level, vytahuju subtopic od posledního lomítka do konce
    else if (level==results.size()){
    	start = results.at(level-1) + 1;
    	len = topic.length() - results.at(level-1) - 1;
    } else {
    	start = results.at(level-1) + 1;
    	len = results.at(level) - results.at(level-1) - 1;
    }

    string pomocny = topic.substr(start, len);
    strcpy(subtopic, pomocny.c_str());

	return 0;
}


/*
 * najde všechny pozice konkrétního znaku a uloží do vektoru
 */
vector<int> find_location(string sample, char c)
{
	vector<int> characterLocations;
    for(uint32_t i =0; i < sample.size(); i++)
        if(sample[i] == c)
        	characterLocations.push_back(i);

    return characterLocations;
}

/**
 * Chip ID ma 96b, tj. 24 Bytu (MAC adresa je 48b a je to hexa string 12 Bytu).
 * U STM32F0 to zacina na adrese 0x1FFF F7AC.
 * https://techoverflow.net/blog/2015/02/03/reading-the-stm32-unique-device-id-in-c/
 *
 * Vstupem je pointer na char o delce min. 25 znaku.
 */
void get_full_id(char * pcID){
	char pcPart[10];

	if (pcID == NULL){
		return;
	}

	sprintf(pcPart, "%08X", (int)STM32_UUID[0]);
	strcpy(pcID, pcPart);

	sprintf(pcPart, "%08X", (int)STM32_UUID[1]);
	strcat(pcID, pcPart);

	sprintf(pcPart, "%08X", (int)STM32_UUID[2]);
	strcat(pcID, pcPart);

	return;
}

uint32_t get_chip_seed(void){
	return (uint32_t)(STM32_UUID[2] + STM32_UUID[1] + STM32_UUID[0]);
}
