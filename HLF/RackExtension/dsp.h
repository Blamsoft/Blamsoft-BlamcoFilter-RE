#include "JukeboxTypes.h"
#include <math.h>

#define BATCH_SIZE 64
#define PI 3.14159265358979323846f
typedef float float32x2 __attribute__((__vector_size__(8)));

inline TJBox_Float32 clip(TJBox_Float32 num) {
	num = (num < 0) ? 0 : num;
	num = (num > 1) ? 1 : num;
	return num;
}

class pow_opt_t {
  private:
	float x_prev;
	float y_prev;
	float r_prev;

  public:
	inline float pow_opt(float x, float y) {
		if (x == x_prev && y == y_prev) {
			return r_prev;
		} else {
			x_prev = x;
			y_prev = y;
			r_prev = powf(x, y);
			return r_prev;
		}
	}
	pow_opt_t(void)
		: x_prev(0), y_prev(0), r_prev(0) {
	}
};

class meter_t {
  private:
	float lambda;

  public:
	meter_t(void)
		: lambda(1e-3) {
	}
	float tick(int system_sample_rate, float input) {
		float fs = system_sample_rate;
		float ta = 0.01;
		float tr = 0.25;
		if (fabs(input) > lambda) {
			lambda = lambda + (1 - expf(-1 / (ta * fs))) * (fabs(input) - lambda);
		} else {
			if (lambda > 1e-3) {
				lambda = lambda + (1 - expf(-1 / (tr * fs))) * (fabs(input) - lambda);
			}
		}
		return 2.0 * lambda;
	}
	float get_value(void) {
		return 2.0 * lambda;
	}
};

class dc_blocker_t {
  private:
	float32x2 x_1;
	float32x2 y_1;
	float32x2 R;

  public:
	dc_blocker_t(float R_float) {
		float32x2 zeros_tmp = {0.0, 0.0};
		x_1 = zeros_tmp;
		y_1 = zeros_tmp;
		float32x2 R_tmp = {R_float, R_float};
		R = R_tmp;
	}
	float32x2 tick(float32x2 x) {
		float32x2 y = x - x_1 + R * y_1;
		x_1 = x;
		y_1 = y;
		return y;
	}
};

class dsp_t {
  private:
	class circular_buffer_t *resampling_input_buffer;
	class circular_buffer_t *resampling_pre_engine_buffer;
	class circular_buffer_t *resampling_post_engine_buffer;
	class circular_buffer_t *resampling_output_buffer;
	class oversample_t *oversampler;
	class circular_buffer_t *engine_history;
	class circular_buffer_t *engine_output;
	class circular_buffer_t **engine_ola;
	class circular_buffer_t **engine_cola;
	bool channel_l_active;
	bool channel_r_active;
	TJBox_AudioSample **fft_samples;
	pow_opt_t *drive_pow_opt;
	pow_opt_t *gain_pow_opt;
	meter_t *meter;
	int fft_size_log2;
	// GUI Interface
	class data_t const *const properties;
	class outputs_t *const outputs;
	// Functions
	void convolution(float *impulse_response, circular_buffer_t *history, circular_buffer_t *output);
	float32x2 drive_and_gain(float32x2 input_sample);

  public:
	// Public Interface
	dsp_t(data_t const *const properties_init, outputs_t *const outputs_init);
	static void *create_native_object(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iParamCount);
	void reset(void);
	void init(dsp_t const *const prev);
	void process(TJBox_AudioSample **input_buffers, TJBox_AudioSample **output_buffers, int batch_size);
	void transport(double play_position);
};
