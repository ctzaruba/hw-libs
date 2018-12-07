#include "byzance.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

#define NOISE_MEMORY_SIZE	500
#define SENSITIVITY 	0.5
#define SAMPLE_LENGTH 	1000
#define PEAKS_THRESHOLD 20


enum Noise_status{
	LIBRARY,
	QUIET_URBAN,
	NOISY,
	LOUD
};

const char* getNoiseName(int status)
{
   switch (status)
   {
      case LIBRARY: return "Library";
      case QUIET_URBAN: return "Quiet_urban";
      case NOISY: return "Noisy";
      case LOUD: return "Loud";
   }
   return "None";
}


struct Noise_level {

	int status;
	Noise_level *lower_level;
	Noise_level *upper_level;
	float lower_level_value;
	float upper_level_value;

}library, quiet_urban, noisy, loud;

AnalogIn mic(X00);
Thread microphone_read;

float noise_memory[NOISE_MEMORY_SIZE];
float result = 0.0;
float average_value = 0;
float upper_peak_threshold = 1.5;
float act_peak_threshold = 0;
int upper_level_peaks = 0;
int act_level_peaks = 0;
int mem_ready = 0;

Noise_level *actual_noise_level;

ANALOG_OUTPUT(Peaks);
ANALOG_OUTPUT(Noise_average);
MESSAGE_OUTPUT(Noise_status,STRING);


void to_computer(const char* format, ...);
float comp_average_value(void);

/**
 * Function of microphone thread, which process the microphone analog input
 */
void read_mic(){

	float value;
	//float voltage_offset = 1.25;
	float read_offset = 0.38;
	float mem[NOISE_MEMORY_SIZE];
	int mem_pointer = 0;

	while(1){

		value = 0;

		/**
		 * loop take <SAMPLE_LENGTH> samples and compute quadratic difference from offset measured in quite room. Then scale this number to voltage
		 * multipling with 3.3. The value is then averaged.
		 * Samples are taken with 1 microsec wait, however the computation itself takes around 9us. So we take sample each 21us -> 45.5KHz freq.
		 */
		for(int i = 0; i < SAMPLE_LENGTH;i++){

			wait_us(1);
			value+=(3.3*sqrt(pow(mic.read()-read_offset,2)));

		}

		// Compute average - so its average noise value from and recompute to decibels
		value = value/SAMPLE_LENGTH;
		value = 12.5*log(value)+80.5;

		if(value > upper_peak_threshold){
			upper_level_peaks++;
		}

		if(value > act_peak_threshold){
			act_level_peaks++;
		}


		mem[mem_pointer] = value;

		//pc.printf("%f\n", mem[mem_pointer]);
		mem_pointer++;

		// When the memory is full, make a copy to a global memory and turn on mem_ready flag
		if(mem_pointer >= NOISE_MEMORY_SIZE){

			memcpy(noise_memory,mem, sizeof(float)*NOISE_MEMORY_SIZE);
			mem_pointer = 0;
			mem_ready = 1;

		}

	}
}

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);


}

void init(){

	// Build Info
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));


	// Noise level declaraton

	library.status = LIBRARY;
	library.lower_level = NULL;
	library.upper_level = &quiet_urban;
	library.lower_level_value = 0.0;
	library.upper_level_value = 40;

	quiet_urban.status = QUIET_URBAN;
	quiet_urban.lower_level = &library;
	quiet_urban.upper_level = &noisy;
	quiet_urban.lower_level_value = 40;
	quiet_urban.upper_level_value = 50;

	noisy.status = NOISY;
	noisy.lower_level = &quiet_urban;
	noisy.upper_level = &loud;
	noisy.lower_level_value = 50;
	noisy.upper_level_value = 60;

	loud.status = LOUD;
	loud.lower_level = &noisy;
	loud.upper_level = NULL;
	loud.lower_level_value = 60;
	loud.upper_level_value = 120;


	// Set initial state
	actual_noise_level = &library;
	average_value = (library.upper_level_value - library.lower_level_value)/2;

	pc.printf("Default noise level %s\n", getNoiseName(actual_noise_level->status));
	pc.printf("Default level upper value %f\n", actual_noise_level->upper_level_value);
	//pc.printf("Actual noise status: %s\n", actual_noise_level->status);

	microphone_read.start(read_mic);
	microphone_read.set_priority(osPriorityLow);

}

void loop(){

	if(mem_ready){

		// Analyze memory
		average_value = comp_average_value();

		if((average_value > actual_noise_level->upper_level_value) || (upper_level_peaks >= PEAKS_THRESHOLD)){

			if(actual_noise_level->upper_level != NULL){
				actual_noise_level = actual_noise_level->upper_level;
			}

		}else if((average_value < actual_noise_level->lower_level_value) && (act_level_peaks < PEAKS_THRESHOLD)){

			actual_noise_level = actual_noise_level->lower_level;

		}

		// Calculate peak threshold
		upper_peak_threshold = actual_noise_level->upper_level_value+SENSITIVITY*((actual_noise_level->upper_level_value-actual_noise_level->lower_level_value)/2);

		if(actual_noise_level->lower_level == NULL){

			act_peak_threshold = 0;

		}else{

			Noise_level *tmp_lower = actual_noise_level->lower_level;
			act_peak_threshold = tmp_lower->upper_level_value+SENSITIVITY*((tmp_lower->upper_level_value-tmp_lower->lower_level_value)/2);

		}

		pc.printf("Actual noise status: %s\n", getNoiseName(actual_noise_level->status));
		pc.printf("New average value: %f\n", average_value);
		pc.printf("Upper Peak threshold %f\n", upper_peak_threshold);
		pc.printf("Act Peak threshold %f\n", act_peak_threshold);
		pc.printf("Number of upper peaks: %i\n", upper_level_peaks);
		pc.printf("Number of actual level peaks: %i\n",act_level_peaks);
		upper_level_peaks = 0;
		act_level_peaks = 0;
		mem_ready = 0;

		Noise_status(getNoiseName(actual_noise_level->status));
		Noise_average(average_value);
		Peaks((float)upper_level_peaks);

	}

	ThisThread::sleep_for(30);

}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

float comp_average_value(){

	// Take average as adaptive threshold

	float tmp = 0.0;

	for(int i = 0;i < NOISE_MEMORY_SIZE; i++){
		tmp += noise_memory[i];
	}

	return (tmp/NOISE_MEMORY_SIZE);
}



