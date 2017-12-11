#ifndef TK3G_H
#define TK3G_H

#include "mbed.h"
#include "TCA6424A.h"

#include "ByzanceLogger.h"
#include "byzance_debug.h"

// https://stackoverflow.com/questions/523724/c-c-check-if-one-bit-is-set-in-i-e-int-variable
#define CHECK_BIT(var,pos) ((var) & (1<<(pos)))

/*
 * Calibration constants
 */
#define	MADARSKA_KONSTANTA_VBUS ((float)(57.0))
#define	MADARSKA_KONSTANTA_3V3 ((float)(3.25 * 2))

#define	MADARSKA_KONSTANTA_CURR_POE_ACT (float)32.5	// Plny rozsah ADC odpovida uvedenemu proudu na snimaci prvku v mA
#define	MADARSKA_KONSTANTA_CURR_POE_PAS (float)32.5
#define	MADARSKA_KONSTANTA_CURR_USB_PWR (float)325.0
#define	MADARSKA_KONSTANTA_CURR_EXT_PWR (float)32.5

class TK3G {

	public:

		TK3G();
		~TK3G();
		int init();

		void measure_pins(char* resp);

		void measure_pwr(char* resp);


		void measure_poe_act(char* resp);
		void measure_poe_pas(char* resp);
		void measure_usb_pwr(char* resp);
		void measure_ext_pwr(char* resp);

		void cntrl_poe_act(bool enable);
		void cntrl_poe_pas(bool enable);
		void cntrl_usb_pwr(bool enable);
		void cntrl_ext_pwr(bool enable);

		void read_dip(char* resp);

		void set_leds(char* vals);

		/*
		 * restart tested ioda to bootloader
		 */
		void ioda_bootloader(void);

		void ioda_restart(void);


		float _meas_vbus_volt(void);
		float _meas_3v3_volt(void);
		float _meas_poe_act_curr();
		float _meas_poe_pas_curr();
		float _meas_usb_pwr_curr();
		float _meas_ext_pwr_curr();
	protected:

		unsigned char	_reverse(unsigned char b);



		void debug_wait(const char * txt);
		void powerup_wait(uint32_t ms);


		AnalogIn* _meas_vbus;
		AnalogIn* _meas_3v3;

		AnalogIn* _meas_poe_act;
		AnalogIn* _meas_poe_pas;
		AnalogIn* _meas_usb_pwr;
		AnalogIn* _meas_ext_pwr;

		DigitalOut* _pwr_poe_act_en;
		DigitalOut* _pwr_poe_pas_en;
		DigitalOut* _pwr_usb_pwr_en;
		DigitalOut* _pwr_ext_pwr_en;

		DigitalIn*	_dip[6];
		DigitalOut*	_led[6];

		DigitalOut* _dut_rst;
		DigitalOut* _dut_usr;


		/*
		 * I2C expanders
		 */
		TCA6424A* _exp[2];

	private:

};

#endif /* TK3G_H */
