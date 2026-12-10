#include "dsp.h"
#include "../Simulation/simulation.hpp"
#include "Jukebox.h"
#include "JukeboxTypes.h"
#include "debug.h"
#include "outputs.h"
#include "oversample.h"
#include "properties.h"
#include <memory>

inline int oversample_factor(int system_sample_rate) {
	if (system_sample_rate == 192000) {
		return 2;
	} else if (system_sample_rate == 96000) {
		return 2;
	} else if (system_sample_rate == 88200) {
		return 2;
	} else if (system_sample_rate == 48000) {
		return 2;
	} else {
		return 2;
	}
}

inline int impulse_response_length(int system_sample_rate) {
	if (system_sample_rate == 192000) {
		return 2049;
	} else if (system_sample_rate == 96000) {
		return 1025;
	} else if (system_sample_rate == 88200) {
		return 1025;
	} else if (system_sample_rate == 48000) {
		return 513;
	} else {
		return 513;
	}
}

inline int conv_buffer_length(int system_sample_rate) {
	if (system_sample_rate == 192000) {
		return 4096;
	} else if (system_sample_rate == 96000) {
		return 2048;
	} else if (system_sample_rate == 88200) {
		return 2048;
	} else if (system_sample_rate == 48000) {
		return 1024;
	} else {
		return 1024;
	}
}

#define TIME_DOMAIN false
#define NUM_CHANNELS 2
#define BLOCK_LENGTH 128
#define CONV_BUFFER_LENGTH_MAX 4096
#define CONV_BUFFER_LENGTH conv_buffer_length(properties->system_sample_rate)
#define CONV_BUFFER_LENGTH_NO conv_buffer_length(system_sample_rate)
#define IMPULSE_RESPONSE_LENGTH impulse_response_length(properties->system_sample_rate)
#define IMPULSE_RESPONSE_LENGTH_NO impulse_response_length(system_sample_rate)
#define OVERSAMPLE_FACTOR oversample_factor(properties->system_sample_rate)
#define OVERSAMPLE_FACTOR_NO oversample_factor(system_sample_rate)
#define INTERNAL_SAMPLE_RATE (OVERSAMPLE_FACTOR * properties->system_sample_rate)
#define INTERNAL_SAMPLE_RATE_NO (OVERSAMPLE_FACTOR_NO * system_sample_rate)

// --- Public ---
dsp_t::dsp_t(data_t const *const properties_init, outputs_t *const outputs_init)
	: properties(properties_init), outputs(outputs_init) {
	channel_l_active = false;
	channel_r_active = false;

	// Resampling
	resampling_input_buffer = new circular_buffer_t;
	resampling_pre_engine_buffer = new circular_buffer_t;
	resampling_post_engine_buffer = new circular_buffer_t;
	resampling_output_buffer = new circular_buffer_t;
	oversampler = new oversample_t();

	// Create engine buffers
	engine_history = new circular_buffer_t;
	engine_output = new circular_buffer_t;

	engine_ola = new circular_buffer_t *[2];
	engine_ola[0] = new circular_buffer_t;
	engine_ola[1] = new circular_buffer_t;

	engine_cola = new circular_buffer_t *[2];
	engine_cola[0] = new circular_buffer_t;
	engine_cola[1] = new circular_buffer_t;

	drive_pow_opt = new pow_opt_t;
	gain_pow_opt = new pow_opt_t;
	meter = new meter_t;

	// Calculate fft_size_log2
	size_t n = CONV_BUFFER_LENGTH_MAX;
	fft_size_log2 = 0;
	while (n >>= 1)
		++fft_size_log2;

	// Create FFT buffers
	//size_t alignment = JBox_GetOptimalFFTAlignment();
	size_t floats_size = sizeof(float) * CONV_BUFFER_LENGTH_MAX;
	size_t buffer_size = floats_size; //+ alignment;

	fft_samples = new float *[2];

	for (int i = 0; i < 2; i++) {
		char *raw_buffer = new char[buffer_size];
		void *buffer = raw_buffer;
		void *aligned = buffer; //std::align(alignment, floats_size, buffer, buffer_size);
		float *aligned_buffer = static_cast<float *>(aligned);
		fft_samples[i] = aligned_buffer;
	}
}

void dsp_t::reset(void) {
}

void dsp_t::init(dsp_t const *const prev) {
	if (!prev->channel_l_active && !prev->channel_r_active) {
		prev->resampling_input_buffer->clear();
		prev->resampling_pre_engine_buffer->clear();
		prev->resampling_post_engine_buffer->clear();
		prev->resampling_output_buffer->clear();
		prev->engine_history->clear();
		prev->engine_output->clear();
		prev->engine_ola[0]->clear();
		prev->engine_ola[1]->clear();
		prev->engine_cola[0]->clear();
		prev->engine_cola[1]->clear();
		resampling_input_buffer->clear();
		resampling_pre_engine_buffer->clear();
		resampling_post_engine_buffer->clear();
		resampling_output_buffer->clear();
		engine_history->clear();
		engine_output->clear();
		engine_ola[0]->clear();
		engine_ola[1]->clear();
		engine_cola[0]->clear();
		engine_cola[1]->clear();
		channel_l_active = true;
		channel_r_active = true;
	}
}

void dsp_t::transport(double play_position) {
	if (play_position == 0.0) {
	}
}

float32x2 dsp_t::drive_and_gain(float32x2 input_sample) {
	float32x2 output_sample = input_sample;
	// Soft Clipper
	if ((true)) {
		// Gain
		float drive_gain = drive_pow_opt->pow_opt(10, 12 * properties->drive_filtered / 20);
		float32x2 drive_gain_simd = {drive_gain, drive_gain};
		output_sample *= drive_gain_simd;
		// soft clip 1
		float multiplier = 0.1f + 3.0f * properties->drive_filtered;
		float gain_correction = 0.7f / multiplier;
		float p4 = 0.1797f;
		float p3 = -0.4437f;
		float p2 = -0.3875f;
		float p1 = 1.4223;
		float s1, s2, s3, s4;
		// scale
		output_sample[AUDIO_OUT_L] *= multiplier;
		output_sample[AUDIO_OUT_R] *= multiplier;
		// limit left
		if (output_sample[AUDIO_OUT_L] > 1.03f) {
			output_sample[AUDIO_OUT_L] = 1.03f;
		} else if (output_sample[AUDIO_OUT_L] < -1.03f) {
			output_sample[AUDIO_OUT_L] = -1.03f;
		}
		// limit right
		if (output_sample[AUDIO_OUT_R] > 1.03f) {
			output_sample[AUDIO_OUT_R] = 1.03f;
		} else if (output_sample[AUDIO_OUT_R] < -1.03f) {
			output_sample[AUDIO_OUT_R] = -1.03f;
		}

		// soft clip left
		s1 = output_sample[AUDIO_OUT_L];
		// limit
		if (s1 > 1.0f) {
			s1 = 1.0f;
		} else if (s1 < -1.0f) {
			s1 = -1.0f;
		}
		s2 = s1 * s1;
		s3 = s2 * s1;
		s4 = s3 * s1;
		output_sample[AUDIO_OUT_L] = properties->drive_filtered * ((p4 * s4) + (p3 * s3) + (p2 * s2) + (p1 * s1)) + (1 - properties->drive_filtered) * output_sample[AUDIO_OUT_L];

		// soft clip right
		s1 = output_sample[AUDIO_OUT_R];
		// limit
		if (s1 > 1.0f) {
			s1 = 1.0f;
		} else if (s1 < -1.0f) {
			s1 = -1.0f;
		}
		s2 = s1 * s1;
		s3 = s2 * s1;
		s4 = s3 * s1;
		output_sample[AUDIO_OUT_R] = properties->drive_filtered * ((p4 * s4) + (p3 * s3) + (p2 * s2) + (p1 * s1)) + (1 - properties->drive_filtered) * output_sample[AUDIO_OUT_R];

		// scale
		output_sample[AUDIO_OUT_L] *= gain_correction;
		output_sample[AUDIO_OUT_R] *= gain_correction;

		// soft clip 2
		multiplier = 0.1f + 4.0f * properties->drive_filtered;
		gain_correction = 1.0f / multiplier;
		// scale
		output_sample[AUDIO_OUT_L] *= multiplier;
		output_sample[AUDIO_OUT_R] *= multiplier;
		if (output_sample[AUDIO_OUT_L] < 0) {
			if (output_sample[AUDIO_OUT_L] < -1.0f) {
				output_sample[AUDIO_OUT_L] = -1.0f;
			} else {
				//output_sample[AUDIO_OUT_L] = -powf(sinf(0.5f * PI * (-output_sample[AUDIO_OUT_L])), power);
				output_sample[AUDIO_OUT_L] = -sinf(0.5f * PI * (-output_sample[AUDIO_OUT_L]));
			}
		} else {
			if (output_sample[AUDIO_OUT_L] > 1.0f) {
				output_sample[AUDIO_OUT_L] = 1.0f;
			} else {
				//output_sample[AUDIO_OUT_L] = powf(sinf(0.5f * PI * output_sample[AUDIO_OUT_L]), power);
				output_sample[AUDIO_OUT_L] = sinf(0.5f * PI * output_sample[AUDIO_OUT_L]);
			}
		}
		if (output_sample[AUDIO_OUT_R] < 0) {
			if (output_sample[AUDIO_OUT_R] < -1.0f) {
				output_sample[AUDIO_OUT_R] = -1.0f;
			} else {
				//output_sample[AUDIO_OUT_R] = -powf(sinf(0.5f * PI * (-output_sample[AUDIO_OUT_R])), power);
				output_sample[AUDIO_OUT_R] = -sinf(0.5f * PI * (-output_sample[AUDIO_OUT_R]));
			}
		} else {
			if (output_sample[AUDIO_OUT_R] > 1.0f) {
				output_sample[AUDIO_OUT_R] = 1.0f;
			} else {
				//output_sample[AUDIO_OUT_R] = powf(sinf(0.5f * PI * output_sample[AUDIO_OUT_R]), power);
				output_sample[AUDIO_OUT_R] = sinf(0.5f * PI * output_sample[AUDIO_OUT_R]);
			}
		}
		gain_correction /= 1.3f - 0.5f * fabs(properties->drive_filtered - 0.5f) + logf(1.0f + 1.0f * properties->drive_filtered);
		// scale
		output_sample[AUDIO_OUT_L] *= gain_correction;
		output_sample[AUDIO_OUT_R] *= gain_correction;
	}
	// Gain
	float output_gain = gain_pow_opt->pow_opt(10, properties->gain_value / 20);
	float32x2 output_gain_simd = {output_gain, output_gain};
	output_sample *= output_gain_simd;
	return output_sample;
}

void dsp_t::process(TJBox_AudioSample **input_buffers, TJBox_AudioSample **output_buffers, int batch_size) {
	// Calculate fft_size_log2
	size_t n = CONV_BUFFER_LENGTH;
	fft_size_log2 = 0;
	while (n >>= 1)
		++fft_size_log2;
	// Clear input if unhooked
	if (properties->audio_in_l_connected && properties->audio_out_l_connected) {
	} else {
		for (int i = 0; i < batch_size; i++) {
			input_buffers[AUDIO_OUT_L][i] = 0.0;
			output_buffers[AUDIO_OUT_L][i] = 0.0;
		}
	}
	if (properties->audio_in_r_connected && properties->audio_out_r_connected) {
	} else {
		for (int i = 0; i < batch_size; i++) {
			input_buffers[AUDIO_OUT_R][i] = 0.0;
			output_buffers[AUDIO_OUT_R][i] = 0.0;
		}
	}
	// Silence detection
	for (int i = 0; i < batch_size; i++) {
		if (input_buffers[AUDIO_IN_L][i] > kJBox_SilentThreshold || input_buffers[AUDIO_IN_L][i] < -kJBox_SilentThreshold)
			channel_l_active = true;
		if (input_buffers[AUDIO_IN_R][i] > kJBox_SilentThreshold || input_buffers[AUDIO_IN_R][i] < -kJBox_SilentThreshold)
			channel_r_active = true;
	}
	// Check bypass status
	if (properties->onoffbypass == ONOFFBYPASS_BYPASS) {
		for (int i = 0; i < batch_size; i++) {
			float32x2 frame = {input_buffers[AUDIO_OUT_L][i], input_buffers[AUDIO_OUT_R][i]};
			resampling_input_buffer->pushSample(frame);
			frame = resampling_input_buffer->readHistory(95);
			resampling_input_buffer->popSample();
			if (channel_l_active) {
				output_buffers[AUDIO_OUT_L][i] = frame[AUDIO_OUT_L];
			}
			if (channel_r_active) {
				output_buffers[AUDIO_OUT_R][i] = frame[AUDIO_OUT_R];
			}
			meter->tick(properties->system_sample_rate, 0.0);
		}
	} else if (properties->onoffbypass == ONOFFBYPASS_OFF) {
		for (int i = 0; i < batch_size; i++) {
			if (channel_l_active) {
				output_buffers[AUDIO_OUT_L][i] = 0.0;
			}
			if (channel_r_active) {
				output_buffers[AUDIO_OUT_R][i] = 0.0;
			}
			meter->tick(properties->system_sample_rate, 0.0);
		}
	} else if (properties->onoffbypass == ONOFFBYPASS_ON) {
		float *impulse_response = (TJBox_Float32 *)properties->native_object;
		if (impulse_response) {
			if (channel_l_active || channel_r_active) {
				// Convolution
				if ((TIME_DOMAIN)) {
					// Time domain
					for (int i = 0; i < batch_size; i++) {
						float32x2 output_sample = {0.0, 0.0};
						for (int k = 0; k < IMPULSE_RESPONSE_LENGTH; k++) {
							float32x2 ir_vec = {impulse_response[k], impulse_response[k]};
							output_sample += ir_vec * engine_history->readHistory(k);
						}
						output_buffers[AUDIO_OUT_L][i] = output_sample[0];
						output_buffers[AUDIO_OUT_R][i] = output_sample[1];
						float32x2 input_sample = {input_buffers[AUDIO_IN_L][i], input_buffers[AUDIO_IN_R][i]};
						engine_history->pushSample(input_sample);
						engine_history->popSample();
						((data_t *const)properties)->tick(6, INTERNAL_SAMPLE_RATE / 44100.0f);
						float output_gain = gain_pow_opt->pow_opt(10, properties->gain_value / 20);
						output_buffers[AUDIO_OUT_L][i] *= output_gain;
						output_buffers[AUDIO_OUT_R][i] *= output_gain;
					}
				} else {
					// Frequency domain
					for (int i = 0; i < batch_size; i++) {
						float32x2 frame = {input_buffers[AUDIO_IN_L][i], input_buffers[AUDIO_IN_R][i]};
						resampling_input_buffer->pushSample(frame);
					}
					oversampler->upsample(resampling_input_buffer, resampling_pre_engine_buffer, OVERSAMPLE_FACTOR);
					while (resampling_pre_engine_buffer->offset() > 0) {
						float32x2 input_sample = resampling_pre_engine_buffer->popSample();
						if (properties->drive_pre) {
							input_sample = drive_and_gain(input_sample);
						}
						engine_history->pushSample(input_sample);
						convolution(impulse_response, engine_history, engine_output);
						while (engine_output->offset() > 0) {
							((data_t *const)properties)->tick(6, INTERNAL_SAMPLE_RATE / 44100.0f);
							float32x2 output_sample = engine_output->popSample();
							if (!properties->drive_pre) {
								output_sample = drive_and_gain(output_sample);
							}
							resampling_post_engine_buffer->pushSample(output_sample);
						}
					}
					oversampler->downsample(resampling_post_engine_buffer, resampling_output_buffer, OVERSAMPLE_FACTOR);
					// Store output
					for (int i = 0; i < batch_size; i++) {
						if (resampling_output_buffer->offset() > 0) {
							float32x2 frame = resampling_output_buffer->popSample();
							float meter_input = 0.0;
							if (channel_l_active) {
								output_buffers[AUDIO_OUT_L][i] = frame[AUDIO_OUT_L];
								meter_input += frame[AUDIO_OUT_L];
							}
							if (channel_r_active) {
								output_buffers[AUDIO_OUT_R][i] = frame[AUDIO_OUT_R];
								meter_input += frame[AUDIO_OUT_R];
							}
							if (channel_l_active && channel_r_active) {
								meter_input /= 2.0f;
							}
							meter->tick(properties->system_sample_rate, meter_input);
						} else {
							if (channel_l_active) {
								output_buffers[AUDIO_OUT_L][i] = 0.0;
							}
							if (channel_r_active) {
								output_buffers[AUDIO_OUT_R][i] = 0.0;
							}
							meter->tick(properties->system_sample_rate, 0.0);
						}
					}
				}
			} else {
				for (int i = 0; i < batch_size; i++) {
					meter->tick(properties->system_sample_rate, 0.0);
				}
			}
		} else {
			for (int i = 0; i < batch_size; i++) {
				if (channel_l_active) {
					output_buffers[AUDIO_OUT_L][i] = 0.0;
				}
				if (channel_r_active) {
					output_buffers[AUDIO_OUT_R][i] = 0.0;
				}
			}
		}
		impulse_response = 0;
	}
	// Silence detection
	channel_l_active = false;
	channel_r_active = false;
	for (int i = 0; i < batch_size; i++) {
		if (output_buffers[AUDIO_IN_L][i] > kJBox_SilentThreshold || output_buffers[AUDIO_IN_L][i] < -kJBox_SilentThreshold)
			channel_l_active = true;
		if (output_buffers[AUDIO_IN_R][i] > kJBox_SilentThreshold || output_buffers[AUDIO_IN_R][i] < -kJBox_SilentThreshold)
			channel_r_active = true;
	}
	// Bad value detection
	for (int i = 0; i < batch_size; i++) {
		if (output_buffers[AUDIO_OUT_L][i] == output_buffers[AUDIO_OUT_L][i]) {
		} else {
			output_buffers[AUDIO_OUT_L][i] = 0.0;
		}
		if (output_buffers[AUDIO_OUT_R][i] == output_buffers[AUDIO_OUT_R][i]) {
		} else {
			output_buffers[AUDIO_OUT_R][i] = 0.0;
		}
	}
	// Lamp
	outputs->lamp = 4 * meter->get_value();
	if (outputs->lamp == outputs->lamp) {
		if (outputs->lamp < 0) {
			outputs->lamp = 0;
		} else if (outputs->lamp > 1) {
			outputs->lamp = 1;
		}
	} else {
		outputs->lamp = 0;
	}
}

void dsp_t::convolution(float *impulse_response, circular_buffer_t *engine_history, circular_buffer_t *engine_output) {
	if (engine_history->offset() == BLOCK_LENGTH + BLOCK_LENGTH / 2) {
		for (int k = 0; k < 2; k++) {
			// Load
			for (int i = 0; i < BLOCK_LENGTH; i++) {
				float32x2 history_sample;
				if (i < BLOCK_LENGTH / 2) {
					history_sample = engine_history->popSample();
				} else {
					history_sample = engine_history->readSample(i - BLOCK_LENGTH / 2);
				}
				fft_samples[AUDIO_IN_L][i] = history_sample[AUDIO_IN_L];
				fft_samples[AUDIO_IN_R][i] = history_sample[AUDIO_IN_R];
			}
			// Zero padding
			for (int i = BLOCK_LENGTH; i < CONV_BUFFER_LENGTH; i++) {
				fft_samples[AUDIO_IN_L][i] = 0.0;
				fft_samples[AUDIO_IN_R][i] = 0.0;
			}
			// FFT
			JBox_FFTRealForward(fft_size_log2, fft_samples[AUDIO_IN_L]);
			JBox_FFTRealForward(fft_size_log2, fft_samples[AUDIO_IN_R]);
			// Multiplication
			for (int i = 0; i < CONV_BUFFER_LENGTH; i += 2) {
				// (a+bi)(c+di) = (ac−bd) + (ad+bc)i
				float real_part_l = impulse_response[i + 0] * fft_samples[AUDIO_IN_L][i + 0] - impulse_response[i + 1] * fft_samples[AUDIO_IN_L][i + 1];			  // (ac−bd)
				fft_samples[AUDIO_IN_L][i + 1] = impulse_response[i + 0] * fft_samples[AUDIO_IN_L][i + 1] + impulse_response[i + 1] * fft_samples[AUDIO_IN_L][i + 0]; // (ad+bc)
				fft_samples[AUDIO_IN_L][i + 0] = real_part_l;

				float real_part_r = impulse_response[i + 0] * fft_samples[AUDIO_IN_R][i + 0] - impulse_response[i + 1] * fft_samples[AUDIO_IN_R][i + 1];			  // (ac−bd)
				fft_samples[AUDIO_IN_R][i + 1] = impulse_response[i + 0] * fft_samples[AUDIO_IN_R][i + 1] + impulse_response[i + 1] * fft_samples[AUDIO_IN_R][i + 0]; // (ad+bc)
				fft_samples[AUDIO_IN_R][i + 0] = real_part_r;
			}
			// IFFT
			JBox_FFTRealInverse(fft_size_log2, fft_samples[AUDIO_IN_L]);
			JBox_FFTRealInverse(fft_size_log2, fft_samples[AUDIO_IN_R]);
			// OLA
			for (int i = 0; i < BLOCK_LENGTH; i++) {
				float32x2 output_sample = {fft_samples[AUDIO_IN_L][i], fft_samples[AUDIO_IN_R][i]};
				if (i < engine_ola[k]->offset()) {
					output_sample += engine_ola[k]->popSample();
				}
				engine_cola[k]->pushSample(output_sample);
			}
			for (int i = 0; i < IMPULSE_RESPONSE_LENGTH - 1; i++) {
				float32x2 overlap_sample = {fft_samples[AUDIO_IN_L][BLOCK_LENGTH + i], fft_samples[AUDIO_IN_R][BLOCK_LENGTH + i]};
				if (i < engine_ola[k]->offset()) {
					engine_ola[k]->writeSample(i, overlap_sample + engine_ola[k]->readSample(i));
				} else {
					engine_ola[k]->pushSample(overlap_sample);
				}
			}
		}
		for (int i = 0; i < BLOCK_LENGTH / 2; i++) {
			float triangle_up = 1.0f * i / (BLOCK_LENGTH / 2 - 1);
			float triangle_down = 1.0f * (BLOCK_LENGTH / 2 - i - 1) / (BLOCK_LENGTH / 2 - 1);
			float32x2 output_sample = triangle_up * engine_cola[0]->readHistory(BLOCK_LENGTH - i - 1) + triangle_down * engine_cola[1]->readHistory(BLOCK_LENGTH + BLOCK_LENGTH / 2 - i - 1);
			engine_output->pushSample(output_sample);
		}
		for (int i = 0; i < BLOCK_LENGTH / 2; i++) {
			float triangle_up = 1.0f * i / (BLOCK_LENGTH / 2 - 1);
			float triangle_down = 1.0f * (BLOCK_LENGTH / 2 - i - 1) / (BLOCK_LENGTH / 2 - 1);
			float32x2 output_sample = triangle_down * engine_cola[0]->readHistory(BLOCK_LENGTH / 2 - i - 1) + triangle_up * engine_cola[1]->readHistory(BLOCK_LENGTH - i - 1);
			engine_output->pushSample(output_sample);
		}
	}
}

#define system_sample_rate_index 0
#define lf_frequency_index 1
#define hf_frequency_index 2

void *dsp_t::create_native_object(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iParamCount) {
	if (iOperation) {
	}
	if (iParamCount) {
	}

	simulation_t *simulation = new simulation_t;

	// Set component values

	int lf_frequency = (int)JBox_GetNumber(iParams[lf_frequency_index]);
	switch (lf_frequency) {
	case LF_FREQUENCY_OFF:
		simulation->C1 = 1e-14;
		simulation->C2 = 1e-14;
		simulation->L1 = 1e-14;
		simulation->R3 = 1e-14;
		simulation->R5 = 1e14;
		break;
	case LF_FREQUENCY_50_HZ:
		simulation->C1 = 5.13e-6;
		simulation->C2 = 5.13e-6;
		simulation->L1 = 800e-3;
		break;
	case LF_FREQUENCY_80_HZ:
		simulation->C1 = 4.13E-6;
		simulation->C2 = 4.13e-6;
		simulation->L1 = 500e-3;
		break;
	case LF_FREQUENCY_100_HZ:
		simulation->C1 = 3.13e-6;
		simulation->C2 = 3.13e-6;
		simulation->L1 = 390e-3;
		break;
	case LF_FREQUENCY_150_HZ:
		simulation->C1 = 2.13e-6;
		simulation->C2 = 2.13e-6;
		simulation->L1 = 260e-3;
		break;
	case LF_FREQUENCY_250_HZ:
		simulation->C1 = 1.13e-6;
		simulation->C2 = 1.13e-6;
		simulation->L1 = 160e-3;
		break;
	case LF_FREQUENCY_500_HZ:
		simulation->C1 = 0.63e-6;
		simulation->C2 = 0.63e-6;
		simulation->L1 = 80e-3;
		break;
	case LF_FREQUENCY_750_HZ:
		simulation->C1 = 0.38e-6;
		simulation->C2 = 0.38e-6;
		simulation->L1 = 52e-3;
		break;
	case LF_FREQUENCY_1000_HZ:
		simulation->C1 = 0.26e-6;
		simulation->C2 = 0.26e-6;
		simulation->L1 = 39e-3;
		break;
	case LF_FREQUENCY_1500_HZ:
		simulation->C1 = 0.19e-6;
		simulation->C2 = 0.19e-6;
		simulation->L1 = 26e-3;
		break;
	case LF_FREQUENCY_2000_HZ:
		simulation->C1 = 0.13e-6;
		simulation->C2 = 0.13e-6;
		simulation->L1 = 20e-3;
		break;
	default:
		break;
	}

	int hf_frequency = (int)JBox_GetNumber(iParams[hf_frequency_index]);
	switch (hf_frequency) {
	case HF_FREQUENCY_1_5_KHZ:
		simulation->C3 = 0.4e-6;
		simulation->L2 = 52e-3;
		simulation->L3 = 52e-3;
		break;
	case HF_FREQUENCY_2_KHZ:
		simulation->C3 = 0.33e-6;
		simulation->L2 = 39e-3;
		simulation->L3 = 39e-3;
		break;
	case HF_FREQUENCY_3_KHZ:
		simulation->C3 = 0.22e-6;
		simulation->L2 = 25e-3;
		simulation->L3 = 25e-3;
		break;
	case HF_FREQUENCY_4_KHZ:
		simulation->C3 = 0.15e-6;
		simulation->L2 = 20e-3;
		simulation->L3 = 20e-3;
		break;
	case HF_FREQUENCY_5_KHZ:
		simulation->C3 = 0.1066e-6;
		simulation->L2 = 16e-3;
		simulation->L3 = 16e-3;
		break;
	case HF_FREQUENCY_6_KHZ:
		simulation->C3 = 0.1e-6;
		simulation->L2 = 13e-3;
		simulation->L3 = 13e-3;
		break;
	case HF_FREQUENCY_8_KHZ:
		simulation->C3 = 0.075e-6;
		simulation->L2 = 10e-3;
		simulation->L3 = 10e-3;
		break;
	case HF_FREQUENCY_10_KHZ:
		simulation->C3 = 0.068e-6;
		simulation->L2 = 8e-3;
		simulation->L3 = 8e-3;
		break;
	case HF_FREQUENCY_12_KHZ:
		simulation->C3 = 0.05e-6;
		simulation->L2 = 6.5e-3;
		simulation->L3 = 6.5e-3;
		break;
	case HF_FREQUENCY_15_KHZ:
		simulation->C3 = 0.039e-6;
		simulation->L2 = 5e-3;
		simulation->L3 = 5e-3;
		break;
	case HF_FREQUENCY_OFF:
		simulation->C3 = 1e-14;
		simulation->L2 = 1e-14;
		simulation->L3 = 1e-14;
		simulation->R4 = 1e-14;
		simulation->R6 = 2.2e6;
		break;
	default:
		break;
	}

	int system_sample_rate = (int)JBox_GetNumber(iParams[system_sample_rate_index]);

	// Calculate fft_size_log2
	size_t n = CONV_BUFFER_LENGTH_NO;
	int fft_size_log2 = 0;
	while (n >>= 1)
		++fft_size_log2;

	// Create FFT buffer
	//size_t alignment = JBox_GetOptimalFFTAlignment();
	size_t floats_size = sizeof(float) * CONV_BUFFER_LENGTH_NO;
	size_t buffer_size = floats_size; //+ alignment;
	char *raw_buffer = new char[buffer_size];
	void *buffer = raw_buffer;
	void *aligned = buffer; //std::align(alignment, floats_size, buffer, buffer_size);
	float *aligned_buffer = static_cast<float *>(aligned);
	TJBox_Float32 *impulse_response = aligned_buffer;

	// Settle
	for (int i = 0; i < 1024; i++) {
		simulation->tick(i + 256, 0.0f);
	}

	// Take measurement
	if ((TIME_DOMAIN)) {
		// Time domain
		for (int i = 0; i < IMPULSE_RESPONSE_LENGTH_NO; i++) {
			if (i == 0) {
				impulse_response[i] = simulation->tick(system_sample_rate, 1.0f);
			} else {
				impulse_response[i] = simulation->tick(system_sample_rate, 0.0f);
			}
		}
		// Zero pad
		for (int i = IMPULSE_RESPONSE_LENGTH_NO; i < CONV_BUFFER_LENGTH_NO; i++) {
			impulse_response[i] = 0;
		}
	} else {
		// Frequency domain
		for (int i = 0; i < IMPULSE_RESPONSE_LENGTH_NO; i++) {
			if (i == 0) {
				impulse_response[i] = simulation->tick(INTERNAL_SAMPLE_RATE_NO, 1.0f);
			} else {
				impulse_response[i] = simulation->tick(INTERNAL_SAMPLE_RATE_NO, 0.0f);
			}
			float w = powf(cosf(0.5f * i * PI / IMPULSE_RESPONSE_LENGTH_NO), 2);
			impulse_response[i] *= w;
		}
		// Zero pad
		for (int i = IMPULSE_RESPONSE_LENGTH_NO; i < CONV_BUFFER_LENGTH_NO; i++) {
			impulse_response[i] = 0;
		}
		// // Create linear phase impulse response
		// // FFT
		// JBox_FFTRealForward(fft_size_log2, impulse_response);
		// // Remove DC
		// impulse_response[0] = 0;
		// impulse_response[1] = 0;
		// // Use abs to create a magnitude response
		// for (int i = 2; i < IR_BUFFER_LENGTH; i += 2) {
		// 	// abs
		// 	impulse_response[i + 0] = sqrtf(impulse_response[i + 0] * impulse_response[i + 0] + impulse_response[i + 1] * impulse_response[i + 1]);
		// 	impulse_response[i + 1] = 0;
		// }
		// // IFFT
		// JBox_FFTRealInverse(fft_size_log2, impulse_response);
		// // Impulse response is now linear phase
		// // Put the impulse response in the center
		// for (int i = 0; i < IMPULSE_RESPONSE_LENGTH / 2; i++) {
		// 	int j = i + IMPULSE_RESPONSE_LENGTH / 2;
		// 	int k = i + IR_BUFFER_LENGTH - IMPULSE_RESPONSE_LENGTH / 2;
		// 	impulse_response[j] = impulse_response[i];
		// 	impulse_response[i] = impulse_response[k];
		// }
		// // Zero pad
		// for (int i = IMPULSE_RESPONSE_LENGTH; i < CONV_BUFFER_LENGTH; i++) {
		//  	impulse_response[i] = 0;
		// }
		// // Calculate fft_size_log2
		// size_t n = CONV_BUFFER_LENGTH;
		// int fft_size_log2 = 0;
		// while (n >>= 1)
		// 	++fft_size_log2;
		// FFT
		JBox_FFTRealForward(fft_size_log2, impulse_response);
	}
	return impulse_response;
}
