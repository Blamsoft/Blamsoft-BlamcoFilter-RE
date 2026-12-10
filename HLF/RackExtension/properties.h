// Blamco Filter Properties
// Copyright 2019 Blamsoft, Inc.
#define my_fabs(a) (((a) < 0) ? -(a) : (a))
#define AUDIO_IN_L 0
#define AUDIO_IN_R 1
#define AUDIO_OUT_L 0
#define AUDIO_OUT_R 1
#define ONOFFBYPASS_MIN 0
#define ONOFFBYPASS_MAX 2
#define ONOFFBYPASS_OFF 0
#define ONOFFBYPASS_ON 1
#define ONOFFBYPASS_BYPASS 2
#define LF_FREQUENCY_MIN 0
#define LF_FREQUENCY_MAX 10
#define LF_FREQUENCY_OFF 0
#define LF_FREQUENCY_50_HZ 1
#define LF_FREQUENCY_80_HZ 2
#define LF_FREQUENCY_100_HZ 3
#define LF_FREQUENCY_150_HZ 4
#define LF_FREQUENCY_250_HZ 5
#define LF_FREQUENCY_500_HZ 6
#define LF_FREQUENCY_750_HZ 7
#define LF_FREQUENCY_1000_HZ 8
#define LF_FREQUENCY_1500_HZ 9
#define LF_FREQUENCY_2000_HZ 10
#define HF_FREQUENCY_MIN 0
#define HF_FREQUENCY_MAX 10
#define HF_FREQUENCY_1_5_KHZ 0
#define HF_FREQUENCY_2_KHZ 1
#define HF_FREQUENCY_3_KHZ 2
#define HF_FREQUENCY_4_KHZ 3
#define HF_FREQUENCY_5_KHZ 4
#define HF_FREQUENCY_6_KHZ 5
#define HF_FREQUENCY_8_KHZ 6
#define HF_FREQUENCY_10_KHZ 7
#define HF_FREQUENCY_12_KHZ 8
#define HF_FREQUENCY_15_KHZ 9
#define HF_FREQUENCY_OFF 10
#define DRIVE_PRE_MIN 0
#define DRIVE_PRE_MAX 1
#define DRIVE_PRE_POST 0
#define DRIVE_PRE_PRE 1
#define DRIVE_MAX 10
#define GAIN_MIN -12
#define GAIN_MAX 12

enum tagIndex {
    // custom_properties
    instance_index,
    lf_frequency_index,
    hf_frequency_index,
    drive_pre_index,
    drive_index,
    gain_index,
    lamp_index,
    native_object_index,
    sizeofTags,
};

class data_t {
private:
    int counter;
public:
    // changes
    bool changes[sizeofTags];
    // environment
    int master_tune;
    TJBox_Float32 master_tune_value;
    int system_sample_rate;
    // transport
    TJBox_Float32 tempo;
    TJBox_Float32 play_pos;
    // custom_properties
    int onoffbypass;
    int lf_frequency;
    int hf_frequency;
    int drive_pre;
    TJBox_Float32 drive;
    TJBox_Float32 gain;
    const void * native_object;
    // connections
    bool audio_in_l_connected;
    bool audio_in_r_connected;
    bool audio_out_l_connected;
    bool audio_out_r_connected;
    // cv in values
    // processed values
    TJBox_Float32 drive_filtered;
    TJBox_Float32 drive_value;
    TJBox_Float32 gain_filtered;
    TJBox_Float32 gain_value;
    // constructor
    data_t(void) :
        counter(0),
        // environment
        master_tune(0),
        master_tune_value(0.0),
        system_sample_rate(44100),
        // transport
        tempo(128.0),
        play_pos(0.0),
        // custom_properties
        onoffbypass(0),
        lf_frequency(0),
        hf_frequency(0),
        drive_pre(0),
        drive((0 - 0)/10.000000),
        gain((0 - -12)/24.000000),
        native_object(0),
        // connections
        audio_in_l_connected(false),
        audio_in_r_connected(false),
        audio_out_l_connected(false),
        audio_out_r_connected(false),
        // cv in values
        // processed values
        drive_filtered((0 - 0)/10.000000),
        drive_value(0),
        gain_filtered((0 - -12)/24.000000),
        gain_value(0) {
        for (int i = 0; i < sizeofTags; i++) {
            changes[i] = false;
        }
        for (int i = 0; i < 1024; i++) {
        }
    }

    // copy
    void copy(data_t *newData) {
        master_tune = newData->master_tune;
        master_tune_value = newData->master_tune_value;
        system_sample_rate = newData->system_sample_rate;
        tempo = newData->tempo;
        play_pos = newData->play_pos;
        onoffbypass = newData->onoffbypass;
        lf_frequency = newData->lf_frequency;
        hf_frequency = newData->hf_frequency;
        drive_pre = newData->drive_pre;
        drive = newData->drive;
        gain = newData->gain;
        native_object = newData->native_object;
        audio_in_l_connected = newData->audio_in_l_connected;
        audio_in_r_connected = newData->audio_in_r_connected;
        audio_out_l_connected = newData->audio_out_l_connected;
        audio_out_r_connected = newData->audio_out_r_connected;
        drive_filtered = newData->drive_filtered;
        drive_value = newData->drive_value;
        gain_filtered = newData->gain_filtered;
        gain_value = newData->gain_value;
    }
    // tick
    void tick(int divider, TJBox_Float32 oversample_factor=1.0f) {
        if (counter == 0) {
            counter = divider;
            counter--;
        }
        else {
            counter--;
            return;
        }
        // Calculate filtered properties and ranged values
        if (my_fabs(*(int*)&drive_filtered - *(int*)&drive) > 300) {
            if (drive_filtered < 1e-12 && drive == 0.0) {
                drive_filtered = 0.0;
            }
            drive_filtered = 0.01f*drive/oversample_factor + (1.0f - 0.01f/oversample_factor)*drive_filtered;
        }
        if (my_fabs(*(int*)&gain_filtered - *(int*)&gain) > 300) {
            if (gain_filtered < 1e-12 && gain == 0.0) {
                gain_filtered = 0.0;
            }
            gain_filtered = 0.01f*gain/oversample_factor + (1.0f - 0.01f/oversample_factor)*gain_filtered;
        }
        drive_value = 0 + 10*drive_filtered;
        gain_value = -12 + 24*gain_filtered;
    }
};


