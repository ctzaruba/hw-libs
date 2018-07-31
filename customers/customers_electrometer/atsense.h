#ifndef ATSENSE_H_
#define ATSENSE_H_

#include "mbed.h"


#define SINGLE_PHASE				0
#if SINGLE_PHASE
	#define ATSESE_READ_LEN 		((uint8_t) 24/3)
	#define ATSESE_PHASES			((uint8_t) 1)
	#define ATSESE_BUFF_SIZE		(ATSESE_PHASES * 2)
#else
	#define ATSESE_READ_LEN 		((uint8_t) 24)
	#define ATSESE_PHASES			((uint8_t) 3)
	#define ATSESE_BUFF_SIZE		(ATSESE_PHASES * 2)
#endif

#define ATSENSE_PHASE_OFFSET		((uint8_t) 0)
#define ATSENSE_AVERAGING			((uint32_t) 1000)
#define ATSENSE_PUBLISH_PERIOD		((uint32_t) 16000)


#define ATSESE_ADCI0_TAG			((uint8_t) 0x00)
#define ATSESE_ADCI0_23_16			((uint8_t) 0x01)
#define ATSESE_ADCI0_15_8			((uint8_t) 0x02)
#define ATSESE_ADCI0_7_0			((uint8_t) 0x03)

#define ATSESE_ADCI1_TAG			((uint8_t) 0x04)
#define ATSESE_ADCI1_23_16			((uint8_t) 0x05)
#define ATSESE_ADCI1_15_8			((uint8_t) 0x06)
#define ATSESE_ADCI1_7_0			((uint8_t) 0x07)
#define ATSESE_ADCV1_TAG			((uint8_t) 0x08)
#define ATSESE_ADCV1_23_16			((uint8_t) 0x09)
#define ATSESE_ADCV1_15_8			((uint8_t) 0x0A)
#define ATSESE_ADCV1_7_0			((uint8_t) 0x0B)

#define ATSESE_ADCI2_TAG			((uint8_t) 0x0C)
#define ATSESE_ADCI2_23_16			((uint8_t) 0x0D)
#define ATSESE_ADCI2_15_8			((uint8_t) 0x0E)
#define ATSESE_ADCI2_7_0			((uint8_t) 0x0F)
#define ATSESE_ADCV2_TAG			((uint8_t) 0x10)
#define ATSESE_ADCV2_23_16			((uint8_t) 0x11)
#define ATSESE_ADCV2_15_8			((uint8_t) 0x12)
#define ATSESE_ADCV2_7_0			((uint8_t) 0x13)

#define ATSESE_ADCI3_TAG			((uint8_t) 0x14)
#define ATSESE_ADCI3_23_16			((uint8_t) 0x15)
#define ATSESE_ADCI3_15_8			((uint8_t) 0x16)
#define ATSESE_ADCI3_7_0			((uint8_t) 0x17)
#define ATSESE_ADCV3_TAG			((uint8_t) 0x18)
#define ATSESE_ADCV3_23_16			((uint8_t) 0x19)
#define ATSESE_ADCV3_15_8			((uint8_t) 0x1A)
#define ATSESE_ADCV3_7_0			((uint8_t) 0x1B)

#define ATSESE_SDI0					((uint8_t) 0x20)
#define ATSESE_SDI1					((uint8_t) 0x21)
#define ATSESE_SDV1					((uint8_t) 0x22)
#define ATSESE_SDI2					((uint8_t) 0x23)
#define ATSESE_SDV2					((uint8_t) 0x24)
#define ATSESE_SDI3					((uint8_t) 0x25)
#define ATSESE_SDV3					((uint8_t) 0x26)
#define ATSESE_ANA_CTRL				((uint8_t) 0x27)
#define ATSESE_ATCFG				((uint8_t) 0x28)
#define ATSESE_ATSR					((uint8_t) 0x29)
#define ATSESE_ITOUTCR				((uint8_t) 0x2A)
#define ATSESE_ITCR					((uint8_t) 0x2B)
#define ATSESE_ITSR					((uint8_t) 0x2C)
#define ATSESE_SOFT_NRESET			((uint8_t) 0x2D)

#define ATSESE_WRITE				((uint8_t) 0b00000000)
#define ATSESE_READ					((uint8_t) 0b10000000)





class Atsense{
	public:
		Atsense(void);
		void init(void);

		void inline read_chip(uint8_t * buff);
		void read_chip_obsolete(uint32_t * current, uint32_t * voltage);
		void inline recalc(int32_t * buffer_in, float * buffer_out);
		void inline calculate_power(float * buffer_in, float * power_out);
		void inline status(void);

		void attach_results(void (*function)(float * power, uint8_t len));
	private:

		void irq_function(void);
		void thread_function(void);

		void write_cmd(uint8_t reg, uint8_t val);

		// offsets measured with shortcut on voltage and current pins with averaging over 512 values
		const int _offsets[6] = {-11830, -40257, -12945, -36002, -15783, -41049};

};

#endif ATSENSE_H_
