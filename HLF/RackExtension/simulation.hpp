class simulation_t {
private:
    // data
    float w[34];
	float w_prev[34];
public:
    // **** Elements ****
    float R2;
    float R3;
    float C2;
    float C1;
    float R5;
    float L2;
    float R6;
    float L1;
    float C3;
    float R1;
    float R4;
    float L3;
    // functions
	float tick(int system_sample_rate, float input);
	void step(float *w, float *w_prev, float T, float input);
	simulation_t(void);
};
