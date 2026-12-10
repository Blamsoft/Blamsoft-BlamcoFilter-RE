-- Blamco Filter Controller
-- Copyright 2019 Blamsoft, Inc.
format_version = "1.0"

sample_rate_setup = {
	native = {
		22050,
		44100,
		48000,
		88200,
		96000,
		192000
	}
}

rt_input_setup = {
	notify = {
		"/environment/*",
		"/transport/play_pos",
		"/transport/tempo",
		"/transport/request_reset_audio",
		"/custom_properties/*",
        "/audio_inputs/audio_in_l/*",
        "/audio_inputs/audio_in_r/*",
        "/audio_outputs/audio_out_l/*",
        "/audio_outputs/audio_out_r/*",
	}
}

-- user_code
rtc_bindings = {
	{ source = "/custom_properties/lf_frequency", dest = "/global_rtc/update" },
	{ source = "/custom_properties/hf_frequency", dest = "/global_rtc/update" },
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/update" },
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/audio_out_latency" },
}

global_rtc = {
	audio_out_latency = function (source_property_path, new_value)
        jbox.store_property("/audio_outputs/audio_out_l/dsp_latency", 95);
		jbox.store_property("/audio_outputs/audio_out_r/dsp_latency", 95);
	end,
	update = function (source_property_path, new_value)
		local system_sample_rate = jbox.load_property("/environment/system_sample_rate")
		local lf_frequency = jbox.load_property("/custom_properties/lf_frequency")
		local hf_frequency = jbox.load_property("/custom_properties/hf_frequency")
        local new_no = jbox.make_native_object_ro("Update", {system_sample_rate, lf_frequency, hf_frequency})
        jbox.store_property("/custom_properties/native_object", new_no);
	end,
}


