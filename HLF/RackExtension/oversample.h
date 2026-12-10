#define PI 3.14159265358979323846f
#define NUM_SYNC_POINTS 32
#define HALF_NUM_SYNC_POINTS (NUM_SYNC_POINTS / 2)
#define OVERSAMPLE_KAISER_BETA 8

const float32x2 zeros = {0.0, 0.0};
const float32x2 ones = {1.0, 1.0};
const float32x2 twos = {2.0, 2.0};
const float32x2 half = {0.5f, 0.5f};
const float32x2 quarter = {0.25f, 0.25f};
const float32x2 eighth = {0.125f, 0.125f};

class circular_buffer_t {
  private:
	float32x2 *samples;
	int buffer_size;
	int head;
	int tail;

  public:
	circular_buffer_t();
	~circular_buffer_t();
	inline void pushSample(float32x2 sample);
	inline float32x2 popSample();
	inline float32x2 readSample(int i);
	inline void writeSample(int i, float32x2);
	inline float32x2 readHistory(int i);
	inline void writeHistory(int i, float32x2);
	inline void moveTail(int i);
	inline bool isEmpty();
	inline int offset();
	inline void clear();
	inline void sync();
	inline float32x2 delayed(float d);
};

circular_buffer_t::circular_buffer_t()
	: head(0),
	  tail(0) {
	buffer_size = 16384;
	samples = new float32x2[16384];
	for (int i = 0; i < buffer_size; i++) {
		samples[i] = zeros;
	}
}

circular_buffer_t::~circular_buffer_t() {
	delete[] samples;
}

inline void circular_buffer_t::pushSample(float32x2 sample) {
	samples[head++] = sample;
	if (head >= buffer_size) {
		head %= buffer_size;
	}
}

inline float32x2 circular_buffer_t::popSample(void) {
	float32x2 sample = samples[tail++];
	if (tail >= buffer_size) {
		tail %= buffer_size;
	}
	return sample;
}

inline float32x2 circular_buffer_t::readSample(int i) {
	i += tail;
	while (i < 0) {
		i += buffer_size;
	}
	if (i >= buffer_size) {
		i %= buffer_size;
	}
	return samples[i];
}

inline void circular_buffer_t::writeSample(int i, float32x2 value) {
	i += tail;
	while (i < 0) {
		i += buffer_size;
	}
	if (i >= buffer_size) {
		i %= buffer_size;
	}
	samples[i] = value;
}

inline float32x2 circular_buffer_t::readHistory(int i) {
	int newest = head - 1;
	int historical = newest - i;
	while (historical < 0) {
		historical += buffer_size;
	}
	return samples[historical];
}

inline void circular_buffer_t::writeHistory(int i, float32x2 value) {
	int newest = head - 1;
	int historical = newest - i;
	while (historical < 0) {
		historical += buffer_size;
	}
	samples[historical] = value;
}

inline void circular_buffer_t::moveTail(int i) {
	tail += i;
	if (tail >= buffer_size) {
		tail %= buffer_size;
	}
}

inline bool circular_buffer_t::isEmpty(void) {
	return tail == head;
}

inline int circular_buffer_t::offset(void) {
	if (head < tail) {
		return head + buffer_size - tail;
	} else {
		return head - tail;
	}
}

inline void circular_buffer_t::clear(void) {
	for (int i = 0; i < buffer_size; i++) {
		samples[i] = zeros;
	}
	head = tail = 0;
}

inline void circular_buffer_t::sync(void) {
	tail = head;
}

inline float32x2 circular_buffer_t::delayed(float d) {
	// order 1
	d++;
	int i0 = (int)d;
	int i1 = i0 + 1;
	float frac = d - i0;
	float32x2 frac_vec = {frac, frac};
	return (ones - frac_vec) * readSample(-i0) + frac_vec * readSample(-i1);
	/*
	// order 2
	int i1 = (int)(d+0.5);
	int i0 = i1 - 1;
	int i2 = i1 + 1;
	float eta = d - i1;
	float delta = 1 + eta;
	return (delta-1)*(delta-2)*0.5f*readSample(-i0) - delta*(delta-2)*readSample(-i1) + delta*(delta-1)*0.5f*readSample(-i2);
	*/
}

// kaiser
static unsigned int factorial(unsigned int x) {
	unsigned int accumulator;
	if (x <= 1) {
		return 1;
	}
	accumulator = x * factorial(x - 1);
	return accumulator;
}

static float bessel(float x) {
	float y = 0;
	for (int k = 0; k < 10; k++) {
		y += pow(pow(x / 2, k) / factorial((unsigned int)k), 2);
	}
	return y;
}

static float kaiser(float x, float beta) {
	// see sasp/Kaiser_Window.html
	return bessel(beta * sqrt(1 - pow(fabs(x), 2))) / bessel((float)beta);
}

static float window(int i, int M) {
	return kaiser(2.0f * (i - M / 2 + 0.5f) / (M - 1), OVERSAMPLE_KAISER_BETA);
}

// sinc
static float sinc(float x) {
	if (x == 0) {
		return 1;
	} else {
		return sin(PI * x) / (PI * x);
	}
}

class oversample_t {
  private:
	// ************ 2x ************
	float32x2 sinc_table_2x_1[NUM_SYNC_POINTS];
	float32x2 sinc_table_2x_d[2 * NUM_SYNC_POINTS];
	// ************ 4x ************
	float32x2 sinc_table_4x_1[NUM_SYNC_POINTS];
	float32x2 sinc_table_4x_2[NUM_SYNC_POINTS];
	float32x2 sinc_table_4x_3[NUM_SYNC_POINTS];
	float32x2 sinc_table_4x_d[4 * NUM_SYNC_POINTS];
	// ************ 8x ************
	float32x2 sinc_table_8x_1[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_2[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_3[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_4[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_5[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_6[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_7[NUM_SYNC_POINTS];
	float32x2 sinc_table_8x_d[8 * NUM_SYNC_POINTS];

  public:
	oversample_t(void) {
		for (int i = 0; i < NUM_SYNC_POINTS; i++) {
			TJBox_Float32 val;
			TJBox_Float32 x;
			TJBox_Float32 w = window(i, NUM_SYNC_POINTS);
			// ************ 2x ************
			// 2x - 0.5
			x = -HALF_NUM_SYNC_POINTS + i + 0.50f;
			val = w * sinc(x);
			float32x2 val_vec_2x_1 = {val, val};
			sinc_table_2x_1[i] = val_vec_2x_1;
			// ************ 4x ************
			// 4x - 0.25
			x = -HALF_NUM_SYNC_POINTS + i + 0.25f;
			val = w * sinc(x);
			float32x2 val_vec_4x_1 = {val, val};
			sinc_table_4x_1[i] = val_vec_4x_1;
			// 4x - 0.50
			x = -HALF_NUM_SYNC_POINTS + i + 0.50f;
			val = w * sinc(x);
			float32x2 val_vec_4x_2 = {val, val};
			sinc_table_4x_2[i] = val_vec_4x_2;
			// 4x - 0.75
			x = -HALF_NUM_SYNC_POINTS + i + 0.75f;
			val = w * sinc(x);
			float32x2 val_vec_4x_3 = {val, val};
			sinc_table_4x_3[i] = val_vec_4x_3;
			// ************ 8x ************
			// 8x - 0.125
			x = -HALF_NUM_SYNC_POINTS + i + 0.125f;
			val = w * sinc(x);
			float32x2 val_vec_8x_1 = {val, val};
			sinc_table_8x_1[i] = val_vec_8x_1;
			// 8x - 0.250
			x = -HALF_NUM_SYNC_POINTS + i + 0.250f;
			val = w * sinc(x);
			float32x2 val_vec_8x_2 = {val, val};
			sinc_table_8x_2[i] = val_vec_8x_2;
			// 8x - 0.375
			x = -HALF_NUM_SYNC_POINTS + i + 0.375f;
			val = w * sinc(x);
			float32x2 val_vec_8x_3 = {val, val};
			sinc_table_8x_3[i] = val_vec_8x_3;
			// 8x - 0.500
			x = -HALF_NUM_SYNC_POINTS + i + 0.500f;
			val = w * sinc(x);
			float32x2 val_vec_8x_4 = {val, val};
			sinc_table_8x_4[i] = val_vec_8x_4;
			// 8x - 0.625
			x = -HALF_NUM_SYNC_POINTS + i + 0.625f;
			val = w * sinc(x);
			float32x2 val_vec_8x_5 = {val, val};
			sinc_table_8x_5[i] = val_vec_8x_5;
			// 8x - 0.750
			x = -HALF_NUM_SYNC_POINTS + i + 0.750f;
			val = w * sinc(x);
			float32x2 val_vec_8x_6 = {val, val};
			sinc_table_8x_6[i] = val_vec_8x_6;
			// 8x - 0.875
			x = -HALF_NUM_SYNC_POINTS + i + 0.875f;
			val = w * sinc(x);
			float32x2 val_vec_8x_7 = {val, val};
			sinc_table_8x_7[i] = val_vec_8x_7;
		}
		for (int i = 0; i < 2 * NUM_SYNC_POINTS; i++) {
			TJBox_Float32 val;
			TJBox_Float32 x;
			TJBox_Float32 w = window(i, 2 * NUM_SYNC_POINTS);
			// ************ 2x ************
			// 2x - down
			x = -NUM_SYNC_POINTS + i + 0.50f;
			val = w * sinc(x / 2);
			float32x2 val_vec_2x_d = {val, val};
			sinc_table_2x_d[i] = val_vec_2x_d;
		}
		for (int i = 0; i < 4 * NUM_SYNC_POINTS; i++) {
			TJBox_Float32 val;
			TJBox_Float32 x;
			TJBox_Float32 w = window(i, 4 * NUM_SYNC_POINTS);
			// ************ 4x ************
			// 4x - down
			x = -2 * NUM_SYNC_POINTS + i + 0.50f;
			val = w * sinc(x / 4);
			float32x2 val_vec_4x_d = {val, val};
			sinc_table_4x_d[i] = val_vec_4x_d;
		}
		for (int i = 0; i < 8 * NUM_SYNC_POINTS; i++) {
			TJBox_Float32 val;
			TJBox_Float32 x;
			TJBox_Float32 w = window(i, 8 * NUM_SYNC_POINTS);
			// ************ 8x ************
			// 8x - down
			x = -4 * NUM_SYNC_POINTS + i + 0.50f;
			val = w * sinc(x / 8);
			float32x2 val_vec_8x_d = {val, val};
			sinc_table_8x_d[i] = val_vec_8x_d;
		}
	}

	void upsample(circular_buffer_t *input, circular_buffer_t *output, int factor) {
		while (input->offset() > 0) {
			if (factor == 1) {
				output->pushSample(input->popSample());
				continue;
			}
			if (factor == 2) {
				float32x2 sample = input->readSample(-HALF_NUM_SYNC_POINTS); // current is 0 and negative
				output->pushSample(sample);
				// 0.50
				float32x2 sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_2x_1[i];
				}
				output->pushSample(sum);
				/*
                float32x2 sum = input->readSample(-NUM_SYNC_POINTS/2) + input->readSample(-NUM_SYNC_POINTS/2+1);
                const float32x2 half = {0.5f, 0.5f, 0.5f, 0.5f};
                output->pushSample(half*sum);
                */
			} else if (factor == 4) {
				float32x2 sample = input->readSample(-HALF_NUM_SYNC_POINTS); // current is 0 and negative
				output->pushSample(sample);
				/*
                float32x2 sum;
                // 0.25
                sum = zeros;
                for (int i = 0; i < NUM_SYNC_POINTS; i++) {
                    sum += input->readSample(-i)*sinc_table_4x_1[i];
                }
                output->pushSample(sum);
                // 0.50
                sum = zeros;
                for (int i = 0; i < NUM_SYNC_POINTS; i++) {
                    sum += input->readSample(-i)*sinc_table_4x_2[i];
                }
                output->pushSample(sum);
                // 0.75
                sum = zeros;
                for (int i = 0; i < NUM_SYNC_POINTS; i++) {
                    sum += input->readSample(-i)*sinc_table_4x_3[i];
                }
                output->pushSample(sum);
                */
				float32x2 sum1, sum2, sum3;
				// 0.25
				sum1 = zeros;
				sum2 = zeros;
				sum3 = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					float32x2 read_sample = input->readSample(-i);
					// 0.25
					sum1 += read_sample * sinc_table_4x_1[i];
					// 0.50
					sum2 += read_sample * sinc_table_4x_2[i];
					// 0.75
					sum3 += read_sample * sinc_table_4x_3[i];
				}
				output->pushSample(sum1);
				output->pushSample(sum2);
				output->pushSample(sum3);
				/*
                const float32x2 one_quarter = {0.25f, 0.25f, 0.25f, 0.25f};
                const float32x2 half = {0.5f, 0.5f, 0.5f, 0.5f};
                const float32x2 three_quarters = {0.75f, 0.75f, 0.75f, 0.75f};
                float32x2 sum;
                sum = three_quarters*input->readSample(-NUM_SYNC_POINTS/2) + one_quarter*input->readSample(-NUM_SYNC_POINTS/2+1);
                output->pushSample(sum);
                sum = half*input->readSample(-NUM_SYNC_POINTS/2) + half*input->readSample(-NUM_SYNC_POINTS/2+1);
                output->pushSample(sum);
                sum = one_quarter*input->readSample(-NUM_SYNC_POINTS/2) + three_quarters*input->readSample(-NUM_SYNC_POINTS/2+1);
                output->pushSample(sum);
                */
			} else if (factor == 8) {
				float32x2 sample = input->readSample(-HALF_NUM_SYNC_POINTS); // current is 0 and negative
				output->pushSample(sample);
				float32x2 sum;
				// 0.125
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_1[i];
				}
				output->pushSample(sum);
				// 0.250
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_2[i];
				}
				output->pushSample(sum);
				// 0.375
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_3[i];
				}
				output->pushSample(sum);
				// 0.500
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_4[i];
				}
				output->pushSample(sum);
				// 0.625
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_5[i];
				}
				output->pushSample(sum);
				// 0.750
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_6[i];
				}
				output->pushSample(sum);
				// 0.875
				sum = zeros;
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-i) * sinc_table_8x_7[i];
				}
				output->pushSample(sum);
			}
			input->popSample();
		}
	}

	void downsample(circular_buffer_t *input, circular_buffer_t *output, int factor) {
		//output->pushSample(input->readSample(0));
		//input->moveTail(factor);
		//return;
		while (input->offset() >= factor) {
			float32x2 sum = zeros;
			if (factor == 1) {
				output->pushSample(input->popSample());
				continue;
			} else if (factor == 2) {
				/*
                    for (int i = 0; i < 2*NUM_SYNC_POINTS; i++) {
                        if (sinc_table_2x_d[i][0] != 0.0) {
                            sum += input->readSample(-i)*sinc_table_2x_d[i];
                        }
                    }
                    */
				for (int i = 0; i < NUM_SYNC_POINTS; i++) {
					sum += input->readSample(-2 * i) * sinc_table_2x_1[i];
				}
				sum += input->readSample(-NUM_SYNC_POINTS + 1);
				sum *= half;
			} else if (factor == 4) {
				for (int i = 0; i < 4 * NUM_SYNC_POINTS; i++) {
					//if (sinc_table_4x_d[i][0] != 0.0) {
					sum += input->readSample(-i) * sinc_table_4x_d[i];
					//}
				}
				sum *= quarter;
			} else if (factor == 8) {
				for (int i = 0; i < 8 * NUM_SYNC_POINTS; i++) {
					//if (sinc_table_8x_d[i][0] != 0.0) {
					sum += input->readSample(-i) * sinc_table_8x_d[i];
					//}
				}
				sum *= eighth;
			}
			output->pushSample(sum);
			input->moveTail(factor);
		}
	}

	void test(circular_buffer_t *input, circular_buffer_t *output) {
		while (input->offset() > 0) {
			float32x2 sample = input->readSample(-NUM_SYNC_POINTS); // current is 0 and negative
			output->pushSample(sample);
			input->popSample();
		}
	}
};
