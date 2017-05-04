#ifndef NRF905_mbed_h
#define NRF905_mbed_h

// neni definovano pro BUSKITG2
#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E) || \
    defined(TARGET_BYZANCE_WRLSKITG2)

#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceSpi.h"
#include "ByzanceLogger.h"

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

// sending data takes 5ms
#ifndef NRF_DEFAULT_TIMEOUT
#define NRF_DEFAULT_TIMEOUT	500
#endif

typedef enum
{
	NRF905_SLEEP	= 0x00,
	NRF905_TX		= 0x01,
	NRF905_RX		= 0x02
} NRF905_state_t;

typedef enum
{
	NRF905_STATUS_OK				= 0x00, // ok
	NRF905_STATUS_BUSY				= 0x01, // NRF is used in another thread
	NRF905_STATUS_TIMEOUT			= 0x01, // response timeout
	NRF905_STATUS_READ_ERROR		= 0x02, // unsuccessful SPI read
	NRF905_STATUS_WRITE_ERROR		= 0x03, // unsuccessful SPI write
	NRF905_STATUS_GENERAL_ERROR 	= 0xFF	// unknown error
} NRF905_status_t;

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

  /** NRF905 constructor
   *
   * TODO add long description
   *
   * @param 	byz_spi	pointer to instance of spi
   * @param 	csn		chip select
   * @param 	ce		ce pin
   * @param 	pwr		pwr pin
   * @param 	txe		txe pin
   * @param 	dr		dr pin
   * @param 	am		am pin
   * @param 	cd		cd pin
   */
  NRF905(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am = NC, PinName cd = NC);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   */
  NRF905_status_t read_status(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);
    
  // všeobecná konfigurace čipu

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param conf TODO doplnit
   * @param ms TODO doplnit
   */
  NRF905_status_t read_config(uint8_t *conf, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param conf TODO doplnit
   * @param ms TODO doplnit
   */
  NRF905_status_t write_config(uint8_t *conf, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param ms TODO doplnit
   */
  NRF905_status_t write_default_config(int ms = NRF_DEFAULT_TIMEOUT);

  // zapne/vypne/resetuje čip
  // todo: zatím není doimplementované

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param ms TODO doplnit
   */
  NRF905_status_t start(int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param ms TODO doplnit
   */
  NRF905_status_t stop(int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param ms TODO doplnit
   */
  NRF905_status_t reset(int ms = NRF_DEFAULT_TIMEOUT);

  // přepnutí do režimu TX nebo RX
  /** TODO add brief
   *
   * TODO add long description
   */
  void set_tx();

  /** TODO add brief
   *
   * TODO add long description
   */
  void set_rx();

  // odeslání/přečtení packetu
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param buff TODO doplnit
   * @param len TODO doplnit
   * @param addr TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t tx_packet(uint8_t *buff, uint32_t len, uint32_t addr = 0xE7E7E7E7, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param buff TODO doplnit
   * @param len TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t rx_packet(uint8_t *buff, uint32_t *len, int ms = NRF_DEFAULT_TIMEOUT);
    

  // vytažení některých parametrů
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetChNo(uint16_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetChNo(uint16_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetAutoRetran(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetAutoRetran(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetRxRedPwr(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetRxRedPwr(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetPaPwr(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetPaPwr(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetHfreqPll(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetHfreqPll(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetTxAfw(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetTxAfw(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetRxAfw(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetRxAfw(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetRxPw(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetRxPw(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetTxPw(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetTxPw(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetRxAddress(uint32_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetRxAddress(uint32_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetCrcMode(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetCrcMode(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetCrcEn(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetCrcEn(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetXof(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetXof(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetUpClkEn(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetUpClkEn(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);

////////////////////////////////////////////////////////////
  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_GetUpClkFreq(uint8_t *val, int ms = NRF_DEFAULT_TIMEOUT);

  /** TODO add brief
   *
   * TODO add long description
   *
   * @param val TODO doplnit
   * @param ms TODO doplnit
   *
   * @return NRF905_status_t
   */
  NRF905_status_t config_SetUpClkFreq(uint8_t val, int ms = NRF_DEFAULT_TIMEOUT);


  /** attach_CD_callback
   *
   * TODO add long description
   *
   */
  void attach_CD_callback(void (*function)(void));

  /** attach_CD_callback
   *
   * TODO add long description
   *
   */
  template<typename T>
  void attach_CD_callback(T *object, void (T::*member)(void)) {
	  _cd_callback.attach(object, member);
  }

  /** attach_AM_callback
   *
   * TODO add long description
   *
   */
  void attach_AM_callback(void (*function)(void));

  /** attach_AM_callback
   *
   * TODO add long description
   *
   */
  template<typename T>
  void attach_AM_callback(T *object, void (T::*member)(void)) {
	  _am_callback.attach(object, member);
  }

    /** attach_DR_callback
       *
       * TODO add long description
       *
       */
  void attach_DR_callback(void (*function)(void));

  /** attach_DR_callback
   *
   * TODO add long description
   *
   */
  template<typename T>
  void attach_DR_callback(T *object, void (T::*member)(void)) {
	  _dr_callback = callback(object, member);
  }

private:  

  	ByzanceSpi *nrf_spi;
    DigitalOut nrf_csn;
    DigitalOut nrf_ce;
    DigitalOut nrf_pwr;
    DigitalOut nrf_txe;
    InterruptIn nrf_dr;
    InterruptIn nrf_am;
    InterruptIn nrf_cd;
    
    uint32_t _address = 0x00000000;

    // přepisuje se v DR interruptu, pokud je vysílač v režimu TX a všechna data jsou v pořádku odeslána
    volatile uint8_t NRF905_sent = 0;

    NRF905_state_t  NRF905_status = NRF905_SLEEP;

    Callback<void(void)> _cd_callback;
    Callback<void(void)> _am_callback;
    Callback<void(void)> _dr_callback;

    void cd_interrupt(void);
    void am_interrupt(void);
    void dr_interrupt(void);

};

extern NRF905 nrf905;

#endif /* TARGETS DEFINED */

#endif /* NRF905_mbed_h */

