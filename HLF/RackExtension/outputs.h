// Blamco Filter Outputs
// Copyright 2019 Blamsoft, Inc.
class outputs_t {
public:
    // custom_properties
    TJBox_Float32 lamp;
    // cv out values
    // constructor
    outputs_t(void) :
        lamp(0.0)
    {}
    // copy
    void copy(outputs_t *newData) {
        lamp = newData->lamp;
    }
};


