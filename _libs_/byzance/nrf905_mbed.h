#ifndef NRF905_mbed_h
#define NRF905_mbed_h

// neni definovano pro BUSKITG2
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)

#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceSpi.h"

#ifndef WIRELESS_DEBUGGING
#define WIRELESS_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if WIRELESS_DEBUGGING
	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WIRELESS_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WIRELESS_LOG(...);			{}
	#endif

	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WIRELESS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WIRELESS_ERROR(...);		{}
	#endif

	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WIRELESS_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WIRELESS_WARNING(...);		{}
	#endif

	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WIRELESS_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WIRELESS_INFO(...);			{}
	#endif

	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WIRELESS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WIRELESS_DEBUG(...);		{}
	#endif

	#if WIRELESS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WIRELESS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WIRELESS_TRACE(...);		{}
	#endif

#else
	#define WIRELESS_LOG(...);				{}
	#define WIRELESS_ERROR(...);			{}
	#define WIRELESS_WARNING(...);			{}
	#define WIRELESS_INFO(...);				{}
	#define WIRELESS_DEBUG(...);			{}
	#define WIRELESS_TRACE(...);			{}
#endif

typedef enum
{
	NRF905_SLEEP	= 0x00,
	NRF905_TX		= 0x01,
	NRF905_RX		= 0x02
} NRF905_StatusTypeDef;

typedef enum
{
	NRF905_WC		= 0x00, // write configuration register
	NRF905_RC		= 0x10, // read configuration register

	NRF905_WTP		= 0x20, // write tx payload
	NRF905_RTP		= 0x21,	// read tx payload

	NRF905_WTA		= 0x22, // write tx address
	NRF905_RTA		= 0x23, // read tx address

	NRF905_RRP		= 0x24	// read rx payload
	// todo: channel config
} NRF905_Cmd_TypeDef;

struct NRF905_packet {
  uint8_t data[32];
  uint32_t len;
};

class NRF905 {
public:

  // konstruktor
  NRF905(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am = NC, PinName cd = NC);
    
  // všeobecná konfigurace čipu
  void read_config(uint8_t *conf_buf);
  void write_config(uint8_t *conf_buf);
  void write_default_config(void);

  // zapne/vypne/resetuje čip
  void start();
  void stop();
  void reset(uint8_t delay);  

  // přepnutí do režimu TX nebo RX
  void set_tx(void);
  void set_rx(void);

  // odeslání/přečtení packetu
  uint8_t tx_packet(uint8_t *buff, uint32_t len, uint32_t addr = 0xE7E7E7E7);
  uint8_t rx_packet(uint8_t *buff, uint32_t *len);
    
  // vytažení některých parametrů
  void config_GetChNo(uint16_t *chno);
  void config_SetChNo(uint16_t chno);

  void config_GetAutoRetran(uint8_t *autoRetran);
  void config_SetAutoRetran(uint8_t autoRetran);

  void config_GetRxRedPwr(uint8_t *rxRedPwr);
  void config_SetRxRedPwr(uint8_t rxRedPwr);

  void config_GetPaPwr(uint8_t *paPwr);
  void config_SetPaPwr(uint8_t paPwr);

  void config_GetHfreqPll(uint8_t *hfreqPll);
  void config_SetHfreqPll(uint8_t hfreqPll);

  void config_GetTxAfw(uint8_t *txAfw);
  void config_SetTxAfw(uint8_t txAfw);

  void config_GetRxAfw(uint8_t *rxAfw);
  void config_SetRxAfw(uint8_t rxAfw);

  void config_GetRxPw(uint8_t *rxPw);
  void config_SetRxPw(uint8_t rxPw);

  void config_GetTxPw(uint8_t *txPw);
  void config_SetTxPw(uint8_t txPw);

  void config_GetRxAddress(uint32_t *rxAddress);
  void config_SetRxAddress(uint32_t rxAddress);

  void config_GetCrcMode(uint8_t *crcMode);
  void config_SetCrcMode(uint8_t crcMode);

  void config_GetCrcEn(uint8_t *crcEn);
  void config_SetCrcEn(uint8_t crcEn);

  void config_GetXof(uint8_t *xof);
  void config_SetXof(uint8_t xof);

  void config_GetUpClkEn(uint8_t *upClkEn);
  void config_SetUpClkEn(uint8_t upClkEn);

  void config_GetUpClkFreq(uint8_t *upClkFreq);
  void config_SetUpClkFreq(uint8_t upClkFreq);

  void attach_DR_callback(void (*function)(void));
  template<typename T>
  void attach_DR_callback(T *object, void (T::*member)(void)) {
	  _dr_callback.attach(object, member);
  }


  void attach_AM_interrupt(void (*function)(void));
  template<typename T>
  void attach_AM_interrupt(T *object, void (T::*member)(void)) {
	  address_match_function_pointer.attach(object, member);
  }

  void attach_CD_interrupt(void (*function)(void));
  template<typename T>
  void attach_CD_interrupt(T *object, void (T::*member)(void)) {
	  carrier_detect_function_pointer.attach(object, member);
  }

  //void 		process_isr(void);
  uint8_t 	read_status(void);



private:  

  	ByzanceSpi *nrf_spi;
    DigitalOut nrf_csn;
    DigitalOut nrf_ce;
    DigitalOut nrf_pwr;
    DigitalOut nrf_txe;
    InterruptIn nrf_dr;
    InterruptIn nrf_am;
    InterruptIn nrf_cd;
    
    uint32_t address = 0x00000000;

    // přepisuje se v DR interruptu, pokud je vysílač v režimu TX a všechna data jsou v pořádku odeslána
    volatile uint8_t NRF905_sent = 0;

    NRF905_StatusTypeDef  NRF905_status = NRF905_SLEEP;

    Callback<void(void)> _dr_callback;
    Callback<void(void)> address_match_function_pointer;
    Callback<void(void)> carrier_detect_function_pointer;

    void dr_interrupt(void);
    void am_interrupt(void);
    void cd_interrupt(void);

    void dr_fall(void);


};

extern NRF905 nrf905;

#endif

#endif

