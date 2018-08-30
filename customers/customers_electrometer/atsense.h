#ifndef ATSENSE_H_
#define ATSENSE_H_

#include "mbed.h"

/*
 * COMMON SETTINGS
 */

#define NEGATE_CURRENT 1
#define PHASE_SHIFT_PERIOD_OFFSET	0

#define VOLTAGE_THRESHOLD			1.0
#define	CURRENT_THRESHOLD			0.008

#define ATSENSE_WRITE				((uint8_t) 0b00000000)
#define ATSENSE_READ				((uint8_t) 0b10000000)

// MSB mode == 16bit
#define ATSENSE_MSB_MODE			0

#define SINGLE_PHASE				0
#if SINGLE_PHASE
	#define ATSENSE_READ_LEN 		((uint8_t) 24/3)
	#define ATSENSE_PHASES			((uint8_t) 1)
	#define ATSENSE_BUFF_SIZE		(ATSENSE_PHASES * 2)
#else
	#define ATSENSE_READ_LEN 		((uint8_t) 24)
	#define ATSENSE_PHASES			((uint8_t) 3)
	#define ATSENSE_BUFF_SIZE		(ATSENSE_PHASES * 2)
#endif

/*
 * ATSENSE REGISTERS
 */
#if !ATSENSE_MSB_MODE
#define ATSENSE_ADCI0_TAG			((uint8_t) 0x00)
#define ATSENSE_ADCI0_23_16			((uint8_t) 0x01)
#define ATSENSE_ADCI0_15_8			((uint8_t) 0x02)
#define ATSENSE_ADCI0_7_0			((uint8_t) 0x03)

#define ATSENSE_ADCI1_TAG			((uint8_t) 0x04)
#define ATSENSE_ADCI1_23_16			((uint8_t) 0x05)
#define ATSENSE_ADCI1_15_8			((uint8_t) 0x06)
#define ATSENSE_ADCI1_7_0			((uint8_t) 0x07)

#define ATSENSE_ADCV1_TAG			((uint8_t) 0x08)
#define ATSENSE_ADCV1_23_16			((uint8_t) 0x09)
#define ATSENSE_ADCV1_15_8			((uint8_t) 0x0A)
#define ATSENSE_ADCV1_7_0			((uint8_t) 0x0B)

#define ATSENSE_ADCI2_TAG			((uint8_t) 0x0C)
#define ATSENSE_ADCI2_23_16			((uint8_t) 0x0D)
#define ATSENSE_ADCI2_15_8			((uint8_t) 0x0E)
#define ATSENSE_ADCI2_7_0			((uint8_t) 0x0F)

#define ATSENSE_ADCV2_TAG			((uint8_t) 0x10)
#define ATSENSE_ADCV2_23_16			((uint8_t) 0x11)
#define ATSENSE_ADCV2_15_8			((uint8_t) 0x12)
#define ATSENSE_ADCV2_7_0			((uint8_t) 0x13)

#define ATSENSE_ADCI3_TAG			((uint8_t) 0x14)
#define ATSENSE_ADCI3_23_16			((uint8_t) 0x15)
#define ATSENSE_ADCI3_15_8			((uint8_t) 0x16)
#define ATSENSE_ADCI3_7_0			((uint8_t) 0x17)

#define ATSENSE_ADCV3_TAG			((uint8_t) 0x18)
#define ATSENSE_ADCV3_23_16			((uint8_t) 0x19)
#define ATSENSE_ADCV3_15_8			((uint8_t) 0x1A)
#define ATSENSE_ADCV3_7_0			((uint8_t) 0x1B)

#else

#define ATSENSE_ADCI0_23_16			((uint8_t) 0x00)
#define ATSENSE_ADCI0_15_8			((uint8_t) 0x01)
#define ATSENSE_ADCI1_23_16			((uint8_t) 0x02)
#define ATSENSE_ADCI1_15_8			((uint8_t) 0x03)
#define ATSENSE_ADCV1_23_16			((uint8_t) 0x04)
#define ATSENSE_ADCV1_15_8			((uint8_t) 0x05)
#define ATSENSE_ADCI2_23_16			((uint8_t) 0x06)
#define ATSENSE_ADCI2_15_8			((uint8_t) 0x07)
#define ATSENSE_ADCV2_23_16			((uint8_t) 0x08)
#define ATSENSE_ADCV2_15_8			((uint8_t) 0x09)
#define ATSENSE_ADCI3_23_16			((uint8_t) 0x0A)
#define ATSENSE_ADCI3_15_8			((uint8_t) 0x0B)
#define ATSENSE_ADCV3_23_16			((uint8_t) 0x0C)
#define ATSENSE_ADCV3_15_8			((uint8_t) 0x0D)

#endif

/***************************************************
 * ADCI0 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDI0				((uint8_t) 0x20)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDI0_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDI0_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

// This register must not be modified as long as the DATA_VALID bit is low.
#define ATSENSE_SDI0_TEMPMEAS_EXT		((uint8_t) 0<<1) // The external input of the TAMPER ADC is measured.
#define ATSENSE_SDI0_TEMPMEAS_SENS		((uint8_t) 1<<1) // The temperature sensor input of the TAMPER ADC is measured.

#define ATSENSE_SDI0_ADC_GAINX1			((uint8_t) 0<<4) // Input stage of the ADC has a gain of 1
#define ATSENSE_SDI0_ADC_GAINX2			((uint8_t) 1<<4) // Input stage of the ADC has a gain of 2
#define ATSENSE_SDI0_ADC_GAINX4			((uint8_t) 2<<4) // Input stage of the ADC has a gain of 4
#define ATSENSE_SDI0_ADC_GAINX8			((uint8_t) 3<<4) // Input stage of the ADC has a gain of 8

/***************************************************
 * ADCI2 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDI1					((uint8_t) 0x21)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDI1_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDI1_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

#define ATSENSE_SDI1_ADC_GAINX1			((uint8_t) 0<<4) // Input stage of the ADC has a gain of 1
#define ATSENSE_SDI1_ADC_GAINX2			((uint8_t) 1<<4) // Input stage of the ADC has a gain of 2
#define ATSENSE_SDI1_ADC_GAINX4			((uint8_t) 2<<4) // Input stage of the ADC has a gain of 4
#define ATSENSE_SDI1_ADC_GAINX8			((uint8_t) 3<<4) // Input stage of the ADC has a gain of 8

/***************************************************
 * ADCI2 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDV1					((uint8_t) 0x22)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDV1_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDV1_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

/***************************************************
 * ADCI2 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDI2					((uint8_t) 0x23)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDI2_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDI2_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

#define ATSENSE_SDI2_ADC_GAINX1			((uint8_t) 0<<4) // Input stage of the ADC has a gain of 1
#define ATSENSE_SDI2_ADC_GAINX2			((uint8_t) 1<<4) // Input stage of the ADC has a gain of 2
#define ATSENSE_SDI2_ADC_GAINX4			((uint8_t) 2<<4) // Input stage of the ADC has a gain of 4
#define ATSENSE_SDI2_ADC_GAINX8			((uint8_t) 3<<4) // Input stage of the ADC has a gain of 8

/***************************************************
 * ADCV2 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDV2				((uint8_t) 0x24)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDV2_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDV2_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

/***************************************************
 * ADCI3 Controls Register
 * Access: Read/Write
 ***************************************************/
#define ATSENSE_SDI3					((uint8_t) 0x25)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDI3_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDI3_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

#define ATSENSE_SDI3_ADC_GAINX1			((uint8_t) 0<<4) // Input stage of the ADC has a gain of 1
#define ATSENSE_SDI3_ADC_GAINX2			((uint8_t) 1<<4) // Input stage of the ADC has a gain of 2
#define ATSENSE_SDI3_ADC_GAINX4			((uint8_t) 2<<4) // Input stage of the ADC has a gain of 4
#define ATSENSE_SDI3_ADC_GAINX8			((uint8_t) 3<<4) // Input stage of the ADC has a gain of 8

/**************************************************
 * ADCV3 Controls Register
 * Access: Read/Write
 **************************************************/
#define ATSENSE_SDV3					((uint8_t) 0x26)

// When set, this bit can be read at one only after 768 µs
#define ATSENSE_SDV3_ONADC_OFF			((uint8_t) 0<<0) // ADC is disabled.
#define ATSENSE_SDV3_ONADC_ON			((uint8_t) 1<<0) // ADC is enabled.

/*************************************************
 * Analog Controls Register
 * Access: Read/Write
 *************************************************/
#define ATSENSE_ANA_CTRL				((uint8_t) 0x27)

#define ATSENSE_ANA_CTRL_ONBIAS_OFF		((uint8_t) 0<<0) // The current bias generator is disabled
#define ATSENSE_ANA_CTRL_ONBIAS_ON		((uint8_t) 1<<0) // The current bias generator is enabled.

// When set, this bit can be read at one after 768 µs
#define ATSENSE_ANA_CTRL_ONREF_OFF		((uint8_t) 0<<1) // The voltage reference is disabled.
#define ATSENSE_ANA_CTRL_ONREF_ON		((uint8_t) 1<<1) // The voltage reference is enabled.

// When set, this bit can be read at one after 928 µs.
#define ATSENSE_ANA_CTRL_ONLDO_OFF		((uint8_t) 0<<2) // The LDO is disabled.
#define ATSENSE_ANA_CTRL_ONLDO_ON			((uint8_t) 1<<2) // The LDO is enabled.

/*************************************************
 * ATSENSE Configuration Register
 * Access: Read/Write
 *************************************************/
#define ATSENSE_ATCFG					((uint8_t) 0x28)
//The oversampling ratio (OSR) is the ratio between the input sampling rate FSin (ADC sampling rate, typically 1.024 MHz)
// and the output sampling rate FSout of the decimation filter
//
// FSout = FSin/OSR
//
// The OSR must be set before switching on any ADC. Its value must not be changed if any of the ADCs are operating.

#define ATSENSE_ATCFG_OSR_8				((uint8_t) 0x00)
#define ATSENSE_ATCFG_OSR_16			((uint8_t) 0x01)
#define ATSENSE_ATCFG_OSR_32			((uint8_t) 0x02)
#define ATSENSE_ATCFG_OSR_64			((uint8_t) 0x03)

// Selection Between 32-bit or 16-bit ADC Mode
#define ATSENSE_ATCFG_MSB_32			((uint8_t) 0<<4) // The interface sends an 8-bit tag followed by the 24 bits of the ADC conversion (ADCx_TAG, ADCx_23_16, ADCx_15_8 and ADCx_7_0 registers).
#define ATSENSE_ATCFG_MSB_16			((uint8_t) 1<<4) // The interface sends the 16 MSB of the ADC conversion (ADCx_23_16 and ADCx_15_8 registers). The addresses of these registers are modified while ADCx_TAG and ADCx_7_0 are no longer readable.

/*************************************************
 * ATSENSE Status Register
 * Access: Read-only
 *************************************************/
#define ATSENSE_ATSR					((uint8_t) 0x29)
// Each time a soft or a hard reset is performed, the system operates initialization operations.
// ATSR indicates the end of these operations. While ATSR is not high, no write access is possible in the registers
#define ATSENSE_ATSR_SYSRDY_NOT			((uint8_t) 0<<0)
#define ATSENSE_ATSR_SYSRDY_READY		((uint8_t) 1<<0)

/*************************************************
 * Output Interrupt Line Control Register
 * Access: Read/Write
 *************************************************/
#define ATSENSE_ITOUTCR						((uint8_t) 0x2A)
#define ATSENSE_ITOUTCR_OVRES_OUT_OFF		((uint8_t) 0<<0) // The OVRES interrupt does not activate the ITOUT output.
#define ATSENSE_ITOUTCR_OVRES_OUT_ON		((uint8_t) 1<<0) // The OVRES interrupt activates the ITOUT output.
#define ATSENSE_ITOUTCR_UNDES_OUT_OFF		((uint8_t) 0<<1) // The UNDES interrupt does not activate the ITOUT output.
#define ATSENSE_ITOUTCR_UNDES_OUT_ON		((uint8_t) 1<<1) // The UNDES interrupt activates the ITOUT output.
#define ATSENSE_ITOUTCR_ADC_RDY_OUT_OFF		((uint8_t) 0<<2) // The ADC_RDY interrupt does not activate the ITOUT output.
#define ATSENSE_ITOUTCR_ADC_RDY_OUT_ON		((uint8_t) 1<<2) // The ADC_RDY interrupt activates the ITOUT output.

/************************************************
 * Interrupt Control Register
 * Access: Read/Write
 ************************************************/
#define ATSENSE_ITCR						((uint8_t) 0x2B)

//The ovres status generation should be disabled in case of access to data registers through multiple SPI accesses
// (not simultaneously with the burst mode). In this case, the interrupt is generated as soon as the second access is performed.
#define ATSENSE_ITCR_OVRES_EN_OFF			((uint8_t) 0<<0) // The generation of the overrun interrupt is disabled.
#define ATSENSE_ITCR_OVRES_EN_ON			((uint8_t) 1<<0) // The generation of the overrun interrupt is enabled.
#define ATSENSE_ITCR_UNDES_EN_OFF			((uint8_t) 0<<1) // The generation of the underrun interrupt is disabled.
#define ATSENSE_ITCR_UNDES_EN_ON			((uint8_t) 1<<1) // The generation of the underrun interrupt is enabled
#define ATSENSE_ITCR_ADC_RDY_EN_OFF			((uint8_t) 0<<2) // The generation of the ADC ready interrupt is disabled.
#define ATSENSE_ITCR_ADC_RDY_EN_ON			((uint8_t) 1<<2) // The generation of the ADC ready interrupt is enabled

/************************************************
 * Interrupt Status Register
 * Access: Read-only
 ************************************************/
#define ATSENSE_ITSR						((uint8_t) 0x2C)

// OVRES: Overrun Status
// An overrun occurs when the host reads the data registers twice without updating the register values.
// The ovres status generation should be disabled if data registers are read by multiple SPI accesses (not at once with the burst mode). In
// this case, the interrupt will be generated as soon as the second read access is performed.
// This register is reset on read.
#define ATSENSE_ITSR_OVRES					((uint8_t) 1<<0)

// UNDES: Underrun Status
// An underrun occurs when two data register updates occur without read operation.
// This register is reset on read.
#define ATSENSE_ITSR_UNDES					((uint8_t) 1<<1)

// ADC_RDY: ADC Ready Status
// ADC ready interrupt is generated as soon as one ADC conversion is performed.
// This register is reset on read.
#define ATSENSE_ITSR_ADC_RDY				((uint8_t) 1<<2)

/***********************************************
 * Software Reset Register
 * Access: Write-only
 ***********************************************/
#define ATSENSE_SOFT_NRESET			((uint8_t) 0x2D)
#define ATSENSE_SOFT_NRESET_RESET	((uint8_t) 0<<0) // When low, the entire chip is in reset state except the SPI interface and the SOFT_NRESET register.
#define ATSENSE_SOFT_NRESET_RELEASE	((uint8_t) 1<<0) // When high, the reset state is released.

/***********************************************
 * Voltage Reference Value at TL: MSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_REF_TL_11_8			((uint8_t) 0x41) // REF_TL[11:8]: 4 MSB of REF_TL[11:0]

/***********************************************
 * Voltage Reference Value at TL: LSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_REF_TL_7_0			((uint8_t) 0x42) // REF_TL[7:0]: 8 LSB of REF_TL[11:0]

/***********************************************
 * Temperature Sensor Value at TL: MSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_TEMP_TL_11_8		((uint8_t) 0x43) // TEMP_TL[11:8]: 4 MSB of TEMP_TL[11:0]

/***********************************************
 * Temperature Sensor Value at TL: LSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_TEMP_TL_7_0			((uint8_t) 0x44) // TEMP_TL[7:0]: 8 LSB of TEMP_TL[11:0]

/***********************************************
 * Voltage Reference Value at TH: MSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_REF_TH_11_8			((uint8_t) 0x45) // REF_TH[11:8]: 4 MSB of REF_TH[11:0]

/***********************************************
 * Voltage Reference Value at TH: LSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_REF_TH_7_0			((uint8_t) 0x46) // REF_TH[7:0]: 8 LSB of REF_TH[11:0]

/***********************************************
 * Temperature Sensor Value at TH: MSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_TEMP_TH_11_8		((uint8_t) 0x47) // TEMP_TH[11:8]: 4 MSB of TEMP_TH[11:0]

/***********************************************
 * Temperature Sensor Value at TH: LSB
 * Access: Read-only
 ***********************************************/
#define ATSENSE_TEMP_TH_7_0			((uint8_t) 0x48) // TEMP_TH[7:0]: 8 LSB of TEMP_TH[11:0]

typedef enum : unsigned char {
	SIGNAL_TYPE_NONE,
	SIGNAL_TYPE_NOISE,
	SIGNAL_TYPE_AC,
	SIGNAL_TYPE_DC
} signal_type_t;

// int type
typedef struct {
	int current;
	int voltage;
} raw_phase_t;

// float type
typedef struct {
	float current;
	float voltage;
} phase_t;

typedef struct {
	float sec;		// phase shift in seconds
	float deg;		// phase shift in degrees
	float rad;		// phase shift in radians
	float cosphi;	// cosinus phi of the angle
} phase_shift_t;

// used for internal purposes (filled in interrupt)
typedef struct {
	phase_t			rms[3];					// RMS consumption (voltage and current separately)
	float			sec_power[3];			// power integrated over 1 second
	raw_phase_t		zero_cross_cnt[3];		// how many times value has crossed zero
	int				zero_cross_periods[3];	// how many periods takes phase shift between voltage and current
} partial_results_t;

// used for external purposes (for external purposes)
typedef struct {
	float			current_power[3];		// current power
	float			total_power[3];			// total integrated power
	phase_t			rms[3];					// RMS consumption (voltage and current separately)
	float			frequency[3];			// frequency
	phase_shift_t	shift[3];				// phase shift informations
	signal_type_t	type[3];				// type of signal
} results_t;

#define VOLTAGE_DIVISOR		17720
#define CURRENT_DIVISOR		620000

#define SAMPLE_FREQUENCY	15904

class Atsense{
	public:
		Atsense(void);

		void init(float* offsets, uint8_t phases);

		void results_measured(void (*function)(void));

		void get_results(results_t *results);

	private:

		void inline read_chip();

		void thread_function(void);

		void write_cmd(uint8_t reg, uint8_t val);
		void read_data(uint8_t addr, void *data, uint8_t size);

		void transfer_done(int event);

		void fix_endianity(int* data);

		void remove_offsets(int* data);

		int process_sample(raw_phase_t *results);

		// offsets measured with short circuit on voltage and current pins with averaging over 512 values @ temp e.g 35°C
		const int _offsets[6] = {-11830, -40257, -12945, -36002, -15783, -41049};

		volatile bool	_transaction_busy;

		int *_buff32;

		Mail<partial_results_t, 8> _mail_box;

		int chyba = 0;

		event_callback_t _spi_done_callback;

		static float _tot_power[3];

		Callback<void(void)>	_callback_results;

		results_t public_results;

		Mutex _lock;
};

#endif  /* ATSENSE_H_ */
