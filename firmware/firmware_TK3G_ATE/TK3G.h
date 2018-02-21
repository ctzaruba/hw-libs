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
#define	MADARSKA_KONSTANTA_VBUS_ATE 		((float)(61.0))		// Delice na VBUS vetev pro DUT
#define	MADARSKA_KONSTANTA_VBUS_DUT 		((float)(61.0))		// Delice na VBUS vetev pro ATE
#define	MADARSKA_KONSTANTA_3V3 				((float)(3.25 * 2))	// 2x ptz delic na PCB je 1:2
#define	MADARSKA_KONSTANTA_CURR_USB_PWR 	((float)(325.0))	// Plny rozsah ADC odpovida uvedenemu proudu na snimaci prvku v mA

#define	PIEZO_PERIOD_OK						(400)
#define	PIEZO_PERIOD_ERROR					(1200)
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
		void beep(uint32_t ms, uint32_t period);
		void ioda_bootloader(void);
		void ioda_restart(void);


	private:
		unsigned char	_reverse(unsigned char b);

		void debug_wait(const char * txt);
		void powerup_wait(uint32_t ms);

		AnalogIn* _meas_vbus_ate;
		AnalogIn* _meas_vbus_dut;
		AnalogIn* _meas_3v3;

		//AnalogIn* _meas_poe_act;
		//AnalogIn* _meas_poe_pas;
		//AnalogIn* _meas_ext_pwr;
		AnalogIn* _meas_usb_pwr;

		DigitalOut* _pwr_poe_act_en;
		DigitalOut* _pwr_poe_pas_en;
		DigitalOut* _pwr_usb_pwr_en;
		DigitalOut* _pwr_ext_pwr_en;

		DigitalIn*	_dip[6];
		DigitalOut*	_led[6];

		DigitalOut* _dut_rst;
		DigitalOut* _dut_usr;
		PwmOut*		_piezo;


		// I2C expanders
		TCA6424A* _exp[2];

		float _meas_vbus_volt_ate(void);
		float _meas_vbus_volt_dut(void);
		float _meas_3v3_volt(void);
		float _meas_usb_pwr_curr();
};

#endif /* TK3G_H */
