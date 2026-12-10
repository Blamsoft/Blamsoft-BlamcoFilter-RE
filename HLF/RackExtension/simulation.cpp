#include <math.h>
//#include <stdio.h>
#include "simulation.hpp"
#include "step.h"
#include "init.h"

simulation_t::simulation_t(void) {
    // initialization
	for (int i = 0; i < 34; i++) {
        w[i] = w_init[i];
        w_prev[i] = w_init[i];
    }
    R2 = 550;
    R3 = 2.2e6;
    C2 = 0.63e-6;
    C1 = 0.63e-6;
    R5 = 1;
    L2 = 20e-3;
    R6 = 1;
    L1 = 80e-3;
    C3 = 0.15e-6;
    R1 = 2.2e6;
    R4 = 2.2e6;
    L3 = 20e-3;
}

float simulation_t::tick(int system_sample_rate, float input) {
    float T = 1.0/system_sample_rate;

    for (int i = 0; i < 2; i++) {
        step(w, w_prev, T, input);
    }
    for (int i = 0; i < 34; i++) {
        w_prev[i] = w[i];
    }
    float output = w[18];
    
    //for (int i = 0; i < 34; i++) {
    //    printf("%.2f, ", w[i]);
    //}
    //printf("\n");
    //printf("Input: %.4f, Output: %.4f\n", input, output);
    return 0.94*output;
}
