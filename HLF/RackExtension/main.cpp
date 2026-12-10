// Blamco Filter Main
// Copyright 2019 Blamsoft, Inc.
#include <cmath>
#include <stdlib.h>
#include <string.h>
#include "Jukebox.h"
#include "debug.h"
#include "properties.h"
#include "outputs.h"
#include "dsp.h"
#include "simd.h"

static void CreateTagTable(int *tags) {
    // Custom Properties
    TJBox_ObjectRef customPropertiesRef = JBox_GetMotherboardObjectRef("/custom_properties");
    // Instance
    TJBox_PropertyRef propertyRef = JBox_MakePropertyRef(customPropertiesRef, "instance");
    TJBox_Tag propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[instance_index] = (int)propertyTag;
    // Low Frequency Select
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "lf_frequency");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[lf_frequency_index] = (int)propertyTag;
    // High Frequency Select
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "hf_frequency");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[hf_frequency_index] = (int)propertyTag;
    // Drive Pre-EQ
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "drive_pre");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[drive_pre_index] = (int)propertyTag;
    // Drive
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "drive");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[drive_index] = (int)propertyTag;
    // Gain
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "gain");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[gain_index] = (int)propertyTag;
    // Lamp
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "lamp");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[lamp_index] = (int)propertyTag;
    propertyRef = JBox_MakePropertyRef(customPropertiesRef, "native_object");
    propertyTag = JBox_GetPropertyTag(propertyRef);
    tags[native_object_index] = (int)propertyTag;
}

typedef struct buffers {
    // buffers
    TJBox_AudioSample *audio_in_l_samples;
    TJBox_AudioSample *audio_in_l_samples_prev;
    TJBox_AudioSample *audio_in_r_samples;
    TJBox_AudioSample *audio_in_r_samples_prev;
    TJBox_AudioSample *audio_out_l_samples;
    TJBox_AudioSample *audio_out_l_samples_prev;
    TJBox_AudioSample *audio_out_r_samples;
    TJBox_AudioSample *audio_out_r_samples_prev;
    TJBox_Value audio_in_l_buffer;
    TJBox_Value audio_in_r_buffer;
    TJBox_Value audio_out_l_buffer;
    TJBox_Value audio_out_r_buffer;
    int audio_in_l_sample_count;
    int audio_in_r_sample_count;
    int audio_out_l_sample_count;
    int audio_out_r_sample_count;
} buffers_t;

typedef struct instance {
    int tags[sizeofTags];
    data_t *data_cur;
    data_t *data_prev;
    outputs_t *outputs_cur;
    outputs_t *outputs_prev;
    buffers_t *buffers;
    dsp_t *dsp_cur;
    dsp_t *dsp_prev;
    bool crossfade;
    TJBox_Float32 crossfade_counter;
    TJBox_Float32 crossfade_increment;
} instance_t;

void *JBox_Export_CreateNativeObject(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iParamCount) {
    if (iParams) {} // unused
    if (*iOperation == 'I' && iParamCount == 0) {
        SetupDebug();
        WriteDebug("CreateNativeObject: iOperation = %s, iParamCount = %d\n", iOperation, iParamCount);
        // instance
        instance_t *myInstance = NULL;
        myInstance = new instance_t;
        CreateTagTable(myInstance->tags);
        myInstance->data_cur = new data_t();
        myInstance->data_prev = new data_t();
        myInstance->outputs_cur = new outputs_t();
        myInstance->outputs_prev = new outputs_t();
        myInstance->buffers = new buffers_t;
        #if BLAM_MALLOC
        int alignment = JBox_GetMemoryAlignment();
        #endif
        myInstance->buffers->audio_in_l_samples = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_in_l_samples, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_in_l_samples_prev = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_in_l_samples_prev, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_in_r_samples = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_in_r_samples, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_in_r_samples_prev = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_in_r_samples_prev, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_out_l_samples = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_out_l_samples, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_out_l_samples_prev = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_out_l_samples_prev, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_out_r_samples = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_out_r_samples, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->buffers->audio_out_r_samples_prev = (TJBox_AudioSample *)MALLOC(sizeof(TJBox_AudioSample)*BATCH_SIZE);
        memset(myInstance->buffers->audio_out_r_samples_prev, 0, sizeof(TJBox_AudioSample)*BATCH_SIZE);
        myInstance->dsp_cur = new dsp_t(myInstance->data_cur, myInstance->outputs_cur);
        myInstance->dsp_prev = new dsp_t(myInstance->data_prev, myInstance->outputs_cur);
        myInstance->crossfade = false;
        //WriteDebug("Created instance! myInstance @ %x\n", myInstance);
        return myInstance;
    }
    else {
        WriteDebug("CreateNativeObject: iOperation = %s, iParamCount = %d\n", iOperation, iParamCount);
        return dsp_t::create_native_object(iOperation, iParams, iParamCount);
        //return NULL;
    }
}

#if BLAM_DEBUG
const char *const bool_names[] = {
    "False",
    "True",
};
#endif

#if BLAM_DEBUG
const char* const onoffbypass_names[] = {
    "Off",
    "On",
    "Bypass",
};
#endif

#if BLAM_DEBUG
const char* const lf_frequency_names[] = {
    "Off",
    "50 Hz",
    "80 Hz",
    "100 Hz",
    "150 Hz",
    "250 Hz",
    "500 Hz",
    "750 Hz",
    "1000 Hz",
    "1500 Hz",
    "2000 Hz",
};
#endif

#if BLAM_DEBUG
const char* const hf_frequency_names[] = {
    "1.5 kHz",
    "2 kHz",
    "3 kHz",
    "4 kHz",
    "5 kHz",
    "6 kHz",
    "8 kHz",
    "10 kHz",
    "12 kHz",
    "15 kHz",
    "Off",
};
#endif

#if BLAM_DEBUG
const char* const drive_pre_names[] = {
    "Post",
    "Pre",
};
#endif

void JBox_Export_RenderRealtime(void *iInstanceData, const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
    // receive the instance struct
    instance_t *myInstance = (instance_t*)iInstanceData;
    if (!myInstance) {
        WriteDebug("myInstance @ NULL\n");
        return;
    }
    data_t *curData = myInstance->data_cur;
    data_t *prevData = myInstance->data_prev;
    outputs_t *curOutputs = myInstance->outputs_cur;
    outputs_t *prevOutputs = myInstance->outputs_prev;
    buffers_t *myBuffers = myInstance->buffers;
    dsp_t *curDSP = myInstance->dsp_cur;
    dsp_t *prevDSP = myInstance->dsp_prev;
    // Get Native Objects
    TJBox_ObjectRef customPropertiesRef = JBox_GetMotherboardObjectRef("/custom_properties");
    TJBox_Value noValue;
    noValue = JBox_LoadMOMPropertyByTag(customPropertiesRef, (TJBox_Tag)myInstance->tags[native_object_index]);
    curData->native_object = JBox_GetNativeObjectRO(noValue);
    bool play_pos_updated = false;
    // process incoming property changes
    if (iDiffCount > 0) {
        for (int i = 0; i < (int)iDiffCount; i++) {
            // update note states
            if (iPropertyDiffs[i].fPropertyRef.fObject == JBox_GetMotherboardObjectRef("/note_states")) {
                continue;
            }
            // update curData
            if (iPropertyDiffs[i].fPropertyRef.fObject == JBox_GetMotherboardObjectRef("/custom_properties")) {
                if (myInstance->tags[instance_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    WriteDebug("Instance! myInstance @ %x\n", (unsigned int)(unsigned long int)myInstance);
                    continue;
                }
                if (myInstance->tags[lf_frequency_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value lf_frequency = iPropertyDiffs[i].fCurrentValue;
                    curData->lf_frequency = (int)JBox_GetNumber(lf_frequency);
                    WriteDebug("Low Frequency Select: %s\n", lf_frequency_names[curData->lf_frequency]);
                    continue;
                }
                if (myInstance->tags[hf_frequency_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value hf_frequency = iPropertyDiffs[i].fCurrentValue;
                    curData->hf_frequency = (int)JBox_GetNumber(hf_frequency);
                    WriteDebug("High Frequency Select: %s\n", hf_frequency_names[curData->hf_frequency]);
                    continue;
                }
                if (myInstance->tags[drive_pre_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                if (!myInstance->crossfade) {
                    // Swap Data
                    data_t *swapData = prevData;
                    prevData = curData;
                    curData = swapData;
                    // Swap DSP
                    dsp_t *swapDSP = prevDSP;
                    prevDSP = curDSP;
                    curDSP = swapDSP;
                    // Initialize
                    curData->copy(prevData);
                    curDSP->init(prevDSP);
                    // Start cross fade
                    myInstance->crossfade = true;
                    myInstance->crossfade_counter = 0.0;
                    myInstance->crossfade_increment = 5;
                }
                    TJBox_Value drive_pre = iPropertyDiffs[i].fCurrentValue;
                    curData->drive_pre = (int)JBox_GetNumber(drive_pre);
                    WriteDebug("Drive Pre-EQ: %s\n", drive_pre_names[curData->drive_pre]);
                    continue;
                }
                if (myInstance->tags[drive_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value drive = iPropertyDiffs[i].fCurrentValue;
                    curData->drive = (TJBox_Float32)JBox_GetNumber(drive);
                    WriteDebug("Drive: %f\n", curData->drive);
                    continue;
                }
                if (myInstance->tags[gain_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value gain = iPropertyDiffs[i].fCurrentValue;
                    curData->gain = (TJBox_Float32)JBox_GetNumber(gain);
                    WriteDebug("Gain: %f\n", curData->gain);
                    continue;
                }
                if (myInstance->tags[lamp_index] == (int)iPropertyDiffs[i].fPropertyTag) { continue; }
                if (myInstance->tags[native_object_index] == (int)iPropertyDiffs[i].fPropertyTag) {
                    continue;
                }
            }
            // update environment
            if (iPropertyDiffs[i].fPropertyRef.fObject == JBox_GetMotherboardObjectRef("/environment")) {
                if (kJBox_EnvironmentMasterTune == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value master_tune = iPropertyDiffs[i].fCurrentValue;
                    curData->master_tune = (int)JBox_GetNumber(master_tune);
                    curData->master_tune_value = 440*powf(2, curData->master_tune/1200.0f);
                    WriteDebug("Master Tune Value: %f\n", curData->master_tune_value);
                    continue;
                }
                if (kJBox_EnvironmentSystemSampleRate == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value system_sample_rate = iPropertyDiffs[i].fCurrentValue;
                    curData->system_sample_rate = (int)JBox_GetNumber(system_sample_rate);
                    WriteDebug("System Sample Rate: %d\n", curData->system_sample_rate);
                    continue;
                }
                if (kJBox_EnvironmentInstanceID == (int)iPropertyDiffs[i].fPropertyTag) {
                    WriteDebug("Instance ID!\n");
                    continue;
                }
            }
            // update transport
            if (iPropertyDiffs[i].fPropertyRef.fObject == JBox_GetMotherboardObjectRef("/transport")) {
                if (kJBox_TransportPlayPos == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value value = iPropertyDiffs[i].fCurrentValue;
                    TJBox_Float32 play_pos = (TJBox_Float32)JBox_GetNumber(value);
                    curData->play_pos = play_pos;
                    curDSP->transport(play_pos);
                    play_pos_updated = true;
                    continue;
                }
                if (kJBox_TransportTempo == (int)iPropertyDiffs[i].fPropertyTag) {
                    TJBox_Value tempo = iPropertyDiffs[i].fCurrentValue;
                    curData->tempo = (TJBox_Float32)JBox_GetNumber(tempo);
                    WriteDebug("Tempo: %f\n", curData->tempo);
                    continue;
                }
                if (kJBox_TransportRequestResetAudio == (int)iPropertyDiffs[i].fPropertyTag) {
                    curDSP->reset();
                    continue;
                }
            }
            if (kJBox_AudioInputBuffer == iPropertyDiffs[i].fPropertyTag) {
                TJBox_ObjectRef objectRef;
                TJBox_PropertyRef propertyRef;
                objectRef = JBox_GetMotherboardObjectRef("/audio_inputs/audio_in_l");
                propertyRef = JBox_MakePropertyRef(objectRef, "buffer");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value value = JBox_LoadMOMProperty(propertyRef);
                    TJBox_DSPBufferInfo info = JBox_GetDSPBufferInfo(value);
                    WriteDebug("Audio Input Left Buffer! %d samples\n", (int)info.fSampleCount);
                    myBuffers->audio_in_l_buffer = value;
                    myBuffers->audio_in_l_sample_count = (int)info.fSampleCount;
                    continue;
                }
                objectRef = JBox_GetMotherboardObjectRef("/audio_inputs/audio_in_r");
                propertyRef = JBox_MakePropertyRef(objectRef, "buffer");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value value = JBox_LoadMOMProperty(propertyRef);
                    TJBox_DSPBufferInfo info = JBox_GetDSPBufferInfo(value);
                    WriteDebug("Audio Input Right Buffer! %d samples\n", (int)info.fSampleCount);
                    myBuffers->audio_in_r_buffer = value;
                    myBuffers->audio_in_r_sample_count = (int)info.fSampleCount;
                    continue;
                }
                WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
            }
            else if (kJBox_AudioInputConnected == iPropertyDiffs[i].fPropertyTag) {
                TJBox_ObjectRef objectRef;
                TJBox_PropertyRef propertyRef;
                objectRef = JBox_GetMotherboardObjectRef("/audio_inputs/audio_in_l");
                propertyRef = JBox_MakePropertyRef(objectRef, "connected");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value audio_in_l_connected = iPropertyDiffs[i].fCurrentValue;
                    curData->audio_in_l_connected = JBox_GetBoolean(audio_in_l_connected) != 0;
                    WriteDebug("Audio Input Left Connected: %s\n", bool_names[curData->audio_in_l_connected]);
                    continue;
                }
                objectRef = JBox_GetMotherboardObjectRef("/audio_inputs/audio_in_r");
                propertyRef = JBox_MakePropertyRef(objectRef, "connected");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value audio_in_r_connected = iPropertyDiffs[i].fCurrentValue;
                    curData->audio_in_r_connected = JBox_GetBoolean(audio_in_r_connected) != 0;
                    WriteDebug("Audio Input Right Connected: %s\n", bool_names[curData->audio_in_r_connected]);
                    continue;
                }
                WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
            }
            else if (kJBox_AudioOutputBuffer == iPropertyDiffs[i].fPropertyTag) {
                TJBox_ObjectRef objectRef;
                TJBox_PropertyRef propertyRef;
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_l");
                propertyRef = JBox_MakePropertyRef(objectRef, "buffer");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value value = JBox_LoadMOMProperty(propertyRef);
                    TJBox_DSPBufferInfo info = JBox_GetDSPBufferInfo(value);
                    WriteDebug("Audio Output Left Buffer! %d samples\n", (int)info.fSampleCount);
                    myBuffers->audio_out_l_buffer = value;
                    myBuffers->audio_out_l_sample_count = (int)info.fSampleCount;
                    continue;
                }
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_r");
                propertyRef = JBox_MakePropertyRef(objectRef, "buffer");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value value = JBox_LoadMOMProperty(propertyRef);
                    TJBox_DSPBufferInfo info = JBox_GetDSPBufferInfo(value);
                    WriteDebug("Audio Output Right Buffer! %d samples\n", (int)info.fSampleCount);
                    myBuffers->audio_out_r_buffer = value;
                    myBuffers->audio_out_r_sample_count = (int)info.fSampleCount;
                    continue;
                }
                WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
            }
            else if (kJBox_AudioOutputConnected == iPropertyDiffs[i].fPropertyTag) {
                TJBox_ObjectRef objectRef;
                TJBox_PropertyRef propertyRef;
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_l");
                propertyRef = JBox_MakePropertyRef(objectRef, "connected");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value audio_out_l_connected = iPropertyDiffs[i].fCurrentValue;
                    curData->audio_out_l_connected = JBox_GetBoolean(audio_out_l_connected) != 0;
                    WriteDebug("Audio Output Left Connected: %s\n", bool_names[curData->audio_out_l_connected]);
                    continue;
                }
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_r");
                propertyRef = JBox_MakePropertyRef(objectRef, "connected");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    TJBox_Value audio_out_r_connected = iPropertyDiffs[i].fCurrentValue;
                    curData->audio_out_r_connected = JBox_GetBoolean(audio_out_r_connected) != 0;
                    WriteDebug("Audio Output Right Connected: %s\n", bool_names[curData->audio_out_r_connected]);
                    continue;
                }
                WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
            }
            else if (kJBox_AudioOutputDSPLatency == iPropertyDiffs[i].fPropertyTag) {
                TJBox_ObjectRef objectRef;
                TJBox_PropertyRef propertyRef;
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_l");
                propertyRef = JBox_MakePropertyRef(objectRef, "dsp_latency");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    WriteDebug("Audio Output Left DSP Latency!\n");
                    continue;
                }
                objectRef = JBox_GetMotherboardObjectRef("/audio_outputs/audio_out_r");
                propertyRef = JBox_MakePropertyRef(objectRef, "dsp_latency");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    WriteDebug("Audio Output Right DSP Latency!\n");
                    continue;
                }
                WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
            }
            else if (strcmp(iPropertyDiffs[i].fPropertyRef.fKey, "devicevisible") == 0) { continue; }
            else {
                TJBox_PropertyRef propertyRef = JBox_MakePropertyRef(customPropertiesRef, "builtin_onoffbypass");
                if (JBox_IsReferencingSameProperty(propertyRef, iPropertyDiffs[i].fPropertyRef)) {
                    if (!myInstance->crossfade) {
                        // Swap Data
                        data_t *swapData = prevData;
                        prevData = curData;
                        curData = swapData;
                        // Swap DSP
                        dsp_t *swapDSP = prevDSP;
                        prevDSP = curDSP;
                        curDSP = swapDSP;
                        // Initialize
                        curData->copy(prevData);
                        curDSP->init(prevDSP);
                        // Start cross fade
                        myInstance->crossfade = true;
                        myInstance->crossfade_counter = 0.0;
                        myInstance->crossfade_increment = 5;
                    }
                    TJBox_Value onoffbypass = iPropertyDiffs[i].fCurrentValue;
                    curData->onoffbypass = (int)JBox_GetNumber(onoffbypass);
                    WriteDebug("onoffbypass: %s\n", onoffbypass_names[curData->onoffbypass]);
                }
                else {
                    WriteDebug("Error: Tag %d, Key %s\n", iPropertyDiffs[i].fPropertyTag, iPropertyDiffs[i].fPropertyRef.fKey);
                }
            }
        }
        // Apply CV In
        // Unfiltered Values
    }
    // end if (iDiffCount > 0)
    // Apply Modulation
    // Unfiltered Values
    // Play Position
    if (!play_pos_updated) {
        TJBox_Float32 beat = curData->play_pos/4/240/16;
        if (beat > 128) {
            beat -= 128;
            curData->play_pos = beat*16*240*4;
        }
        curData->play_pos += 0.375f*curData->tempo*44100/curData->system_sample_rate;
        curDSP->transport(curData->play_pos);
    }
    // Get Buffer Data
    if (curData->audio_in_l_connected && (curData->onoffbypass != 0 || myInstance->crossfade_counter != curData->system_sample_rate)) {
        JBox_GetDSPBufferData(myBuffers->audio_in_l_buffer, 0, myBuffers->audio_in_l_sample_count, (TJBox_AudioSample *)myBuffers->audio_in_l_samples);
        if (myInstance->crossfade) {
            JBox_GetDSPBufferData(myBuffers->audio_in_l_buffer, 0, myBuffers->audio_in_l_sample_count, (TJBox_AudioSample *)myBuffers->audio_in_l_samples_prev);
        }
    }
    if (curData->audio_in_r_connected && (curData->onoffbypass != 0 || myInstance->crossfade_counter != curData->system_sample_rate)) {
        JBox_GetDSPBufferData(myBuffers->audio_in_r_buffer, 0, myBuffers->audio_in_r_sample_count, (TJBox_AudioSample *)myBuffers->audio_in_r_samples);
        if (myInstance->crossfade) {
            JBox_GetDSPBufferData(myBuffers->audio_in_r_buffer, 0, myBuffers->audio_in_r_sample_count, (TJBox_AudioSample *)myBuffers->audio_in_r_samples_prev);
        }
    }
    // DSP Processing
    TJBox_AudioSample *in_samples[] = {
        myBuffers->audio_in_l_samples,
        myBuffers->audio_in_r_samples,
    };
    TJBox_AudioSample *out_samples[] = {
        myBuffers->audio_out_l_samples,
        myBuffers->audio_out_r_samples,
    };
    curDSP->process(in_samples, out_samples, BATCH_SIZE);
    if (myInstance->crossfade) {
        // cross fade
        TJBox_AudioSample *in_samples_prev[] = {
            myBuffers->audio_in_l_samples_prev,
            myBuffers->audio_in_r_samples_prev,
        };
        TJBox_AudioSample *out_samples_prev[] = {
            myBuffers->audio_out_l_samples_prev,
            myBuffers->audio_out_r_samples_prev,
        };
        prevDSP->process(in_samples_prev, out_samples_prev, BATCH_SIZE);
        for (int i = 0; i < BATCH_SIZE; i++) {
            TJBox_Float32 cross_fader = myInstance->crossfade_counter/curData->system_sample_rate;
            myBuffers->audio_out_l_samples[i] = cross_fader*myBuffers->audio_out_l_samples[i] + (1.0f-cross_fader)*myBuffers->audio_out_l_samples_prev[i];
            myBuffers->audio_out_r_samples[i] = cross_fader*myBuffers->audio_out_r_samples[i] + (1.0f-cross_fader)*myBuffers->audio_out_r_samples_prev[i];
            if (myInstance->crossfade_counter < curData->system_sample_rate) {
                myInstance->crossfade_counter += myInstance->crossfade_increment;
            }
        }
        if (myInstance->crossfade_counter >= curData->system_sample_rate) {
            myInstance->crossfade = false;
        }
    }
    // Silence Detection
    bool audio_out_l_silent = true;
    for (int i = 0; i < myBuffers->audio_out_l_sample_count; i++) {
        if (myBuffers->audio_out_l_samples[i] > kJBox_SilentThreshold || -myBuffers->audio_out_l_samples[i] > kJBox_SilentThreshold) {
            audio_out_l_silent = false;
            break;
        }
    }
    if (!audio_out_l_silent) {
        JBox_SetDSPBufferData(myBuffers->audio_out_l_buffer, 0, myBuffers->audio_out_l_sample_count, (TJBox_AudioSample *)myBuffers->audio_out_l_samples);
    }
    bool audio_out_r_silent = true;
    for (int i = 0; i < myBuffers->audio_out_r_sample_count; i++) {
        if (myBuffers->audio_out_r_samples[i] > kJBox_SilentThreshold || -myBuffers->audio_out_r_samples[i] > kJBox_SilentThreshold) {
            audio_out_r_silent = false;
            break;
        }
    }
    if (!audio_out_r_silent) {
        JBox_SetDSPBufferData(myBuffers->audio_out_r_buffer, 0, myBuffers->audio_out_r_sample_count, (TJBox_AudioSample *)myBuffers->audio_out_r_samples);
    }
    bool outDiff = false;
    // Write RT Owner
    if (curOutputs->lamp != prevOutputs->lamp) {
        TJBox_ObjectRef objectRef = JBox_GetMotherboardObjectRef("/custom_properties");
        JBox_StoreMOMPropertyAsNumber(objectRef, (TJBox_Tag)myInstance->tags[lamp_index], curOutputs->lamp);
        outDiff = true;
    }
    // Write CV Output
    if (outDiff) {
        // Update previous outputs
        prevOutputs->copy(curOutputs);
    }
    // Release Native Objects
    curData->native_object = NULL;
    // Store Data pointers
    myInstance->data_cur = curData;
    myInstance->data_prev = prevData;
    myInstance->outputs_cur = curOutputs;
    myInstance->outputs_prev = prevOutputs;
    // Store DSP pointers
    myInstance->dsp_cur = curDSP;
    myInstance->dsp_prev = prevDSP;
}


