-- Blamco Filter Properties Script
-- Copyright 2019 Blamsoft, Inc.
format_version = "1.0"

custom_properties = jbox.property_set{
    document_owner = {
        properties = {
            lf_frequency = jbox.number{
                property_tag = 0,
                default = 0,
                steps = 11,
                ui_name = jbox.ui_text("Low Frequency Select"),
                ui_type = jbox.ui_selector{
                    jbox.ui_text("Off"),
                    jbox.ui_text("50 Hz"),
                    jbox.ui_text("80 Hz"),
                    jbox.ui_text("100 Hz"),
                    jbox.ui_text("150 Hz"),
                    jbox.ui_text("250 Hz"),
                    jbox.ui_text("500 Hz"),
                    jbox.ui_text("750 Hz"),
                    jbox.ui_text("1000 Hz"),
                    jbox.ui_text("1500 Hz"),
                    jbox.ui_text("2000 Hz"),
                },
            },
            hf_frequency = jbox.number{
                property_tag = 1,
                default = 10,
                steps = 11,
                ui_name = jbox.ui_text("High Frequency Select"),
                ui_type = jbox.ui_selector{
                    jbox.ui_text("1.5 kHz"),
                    jbox.ui_text("2 kHz"),
                    jbox.ui_text("3 kHz"),
                    jbox.ui_text("4 kHz"),
                    jbox.ui_text("5 kHz"),
                    jbox.ui_text("6 kHz"),
                    jbox.ui_text("8 kHz"),
                    jbox.ui_text("10 kHz"),
                    jbox.ui_text("12 kHz"),
                    jbox.ui_text("15 kHz"),
                    jbox.ui_text("Off"),
                },
            },
            drive_pre = jbox.number{
                property_tag = 2,
                default = 0,
                steps = 2,
                ui_name = jbox.ui_text("Drive Pre-EQ"),
                ui_type = jbox.ui_selector{
                    jbox.ui_text("Post"),
                    jbox.ui_text("Pre"),
                },
            },
            drive = jbox.number{
                property_tag = 3,
                default = 0,
                ui_name = jbox.ui_text("Drive"),
                ui_type = jbox.ui_linear{
                    min = 0,
                    max = 10,
                    units = {
                        {min_value=0, unit = {template=jbox.ui_text("^0"), base=1, default=true}, decimals=1},
                    },
                },
            },
            gain = jbox.number{
                property_tag = 4,
                default = 0.5,
                ui_name = jbox.ui_text("Gain"),
                ui_type = jbox.ui_linear{
                    min = -12,
                    max = 12,
                    units = {
                        {min_value=0, unit = {template=jbox.ui_text("^0 dB"), base=1, default=true}, decimals=1},
                    },
                },
            },
        },
    },
    rtc_owner = {
        properties = {
            instance = jbox.native_object{
                property_tag = 5,
                default = {"Instance", {}}
            },
            native_object = jbox.native_object{
                property_tag = 6,
            },
        }
    },
    rt_owner = {
        properties = {
            lamp = jbox.number{
                property_tag = 7,
                default = 0,
                ui_name = jbox.ui_text("Lamp"),
                ui_type = jbox.ui_linear{
                    min = 0,
                    max = 15,
                    units = {
                        {min_value=0, unit = {template=jbox.ui_text("^0"), base=1, default=true}, decimals=0},
                    },
                },
            },
        }
    }
}

midi_implementation_chart = {
    midi_cc_chart = {
        [4] = "/custom_properties/drive_pre",
        [5] = "/custom_properties/drive",
        [7] = "/custom_properties/gain",
    }
}

remote_implementation_chart = {
    ["/custom_properties/lf_frequency"] = { internal_name = "Low Frequency Select", short_ui_name = jbox.ui_text("LFSel"), shortest_ui_name = jbox.ui_text("LFS")},
    ["/custom_properties/hf_frequency"] = { internal_name = "High Frequency Select", short_ui_name = jbox.ui_text("HFSel"), shortest_ui_name = jbox.ui_text("HFS")},
    ["/custom_properties/drive_pre"] = { internal_name = "Drive Pre-EQ", short_ui_name = jbox.ui_text("Drv Pre"), shortest_ui_name = jbox.ui_text("DrvP")},
    ["/custom_properties/drive"] = { internal_name = "Drive", short_ui_name = jbox.ui_text("Drive"), shortest_ui_name = jbox.ui_text("Driv")},
    ["/custom_properties/gain"] = { internal_name = "Gain", short_ui_name = jbox.ui_text("Gain"), shortest_ui_name = jbox.ui_text("Gain")},
}

ui_groups = {
}

audio_inputs = {
    audio_in_l = jbox.audio_input{
        ui_name = jbox.ui_text("Audio Input Left")
    },
    audio_in_r = jbox.audio_input{
        ui_name = jbox.ui_text("Audio Input Right")
    },
}

audio_outputs = {
    audio_out_l = jbox.audio_output{
        ui_name = jbox.ui_text("Audio Output Left")
    },
    audio_out_r = jbox.audio_output{
        ui_name = jbox.ui_text("Audio Output Right")
    },
}

cv_inputs = {
}

cv_outputs = {
}

jbox.add_stereo_audio_routing_pair{
    left = "/audio_inputs/audio_in_l",
    right = "/audio_inputs/audio_in_r",
}

jbox.add_stereo_audio_routing_pair{
    left = "/audio_outputs/audio_out_l",
    right = "/audio_outputs/audio_out_r",
}

jbox.add_stereo_effect_routing_hint{
    type = "true_stereo",
    left_input = "/audio_inputs/audio_in_l",
    right_input = "/audio_inputs/audio_in_r",
    left_output = "/audio_outputs/audio_out_l",
    right_output = "/audio_outputs/audio_out_r",
}

jbox.add_stereo_audio_routing_target{
    signal_type = "normal",
    left = "/audio_inputs/audio_in_l",
    right = "/audio_inputs/audio_in_r",
    auto_route_enable = true,
}

jbox.add_stereo_audio_routing_target{
    signal_type = "normal",
    left = "/audio_outputs/audio_out_l",
    right = "/audio_outputs/audio_out_r",
    auto_route_enable = true,
}

jbox.set_effect_auto_bypass_routing {
    {"/audio_inputs/audio_in_l", "/audio_outputs/audio_out_l"},
    {"/audio_inputs/audio_in_r", "/audio_outputs/audio_out_r"},
}


