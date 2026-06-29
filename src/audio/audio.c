#include "audio.h"

static int pa_mic_callback( const void *inputBuffer, void *outputBuffer,
                           unsigned long framesPerBuffer,
                           const PaStreamCallbackTimeInfo* timeInfo,
                           PaStreamCallbackFlags statusFlags,
                           void *userData);

PaError audio_init(AudioConfig *audio_conf, char *input_device_list, char *output_device_list) {
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        return err;
    }

    PaHostApiIndex wasapi_idx = Pa_HostApiTypeIdToHostApiIndex(paWASAPI);
    if (wasapi_idx != paHostApiNotFound) {
        audio_conf->host_api = wasapi_idx;
    } else {
        audio_conf->host_api = Pa_GetDefaultHostApi();
    }

    const PaHostApiInfo* host_api_info = Pa_GetHostApiInfo(audio_conf->host_api);
    PaDeviceIndex i;
    input_device_list[0] = '\0';
    output_device_list[0] = '\0';
    audio_conf->input_devices_count = 0;
    audio_conf->output_devices_count = 0;

    for (i = 0; i < host_api_info->deviceCount; i++) {
        PaDeviceIndex global_idx = Pa_HostApiDeviceIndexToDeviceIndex(audio_conf->host_api, i);
        const PaDeviceInfo* info = Pa_GetDeviceInfo(global_idx);

        if (info->maxInputChannels > 0 && strstr(info->name, "Loopback") == NULL) {
            if (input_device_list[0] != '\0'){
                strcat(input_device_list, ";");
            }
            strcat(input_device_list, info->name);
            audio_conf->input_device_map[audio_conf->input_devices_count] = global_idx;
            audio_conf->input_devices_count++;
        }
        if (info->maxOutputChannels > 0) {
            if (output_device_list[0] != '\0') {
                strcat(output_device_list, ";");
            }
            strcat(output_device_list, info->name);
            audio_conf->output_device_map[audio_conf->output_devices_count] = global_idx;
            audio_conf->output_devices_count++;
        }
    }

    audio_conf->inputParameters.device = host_api_info->defaultInputDevice;
    audio_conf->outputParameters.device = host_api_info->defaultOutputDevice;
    setup_stream_params(audio_conf);

    const PaDeviceInfo* input_info = Pa_GetDeviceInfo(audio_conf->inputParameters.device);
    const PaDeviceInfo* output_info = Pa_GetDeviceInfo(audio_conf->outputParameters.device);
    printf("Input Device: %s\n", input_info->name);
    printf("Max input channels: %d\n", input_info->maxInputChannels);
    printf("Requested channels: %d\n", audio_conf->inputParameters.channelCount);
    
    printf("Output Device: %s\n", output_info->name);
    printf("Max output channels: %d\n", output_info->maxOutputChannels);
    printf("Requested channels: %d\n", audio_conf->outputParameters.channelCount);

    err = Pa_IsFormatSupported(
        &audio_conf->inputParameters,
        &audio_conf->outputParameters,
        SAMPLE_RATE);

    if (err != paNoError) {
        return err;
    }

    err = Pa_OpenStream(&audio_conf->stream,
                        &audio_conf->inputParameters,
                        &audio_conf->outputParameters,
                        SAMPLE_RATE,
                        FRAMES_PER_BUFFER,
                        paNoFlag,
                        pa_mic_callback,
                        audio_conf);

    if (err != paNoError) {
        return err;
    }
    err = Pa_StartStream(audio_conf->stream);
    if (err != paNoError) {
        return err;
    }

    return 0;
}


int audio_terminate(PaError err) {
    Pa_Terminate();
    if (err != paNoError) {
    fprintf(stderr, "Error number: %d\n", err);
    fprintf(stderr, "Error message: %s\n", Pa_GetErrorText(err));
    }
    return 0;
}


static int pa_mic_callback( const void *inputBuffer, void *outputBuffer,
                           unsigned long framesPerBuffer,
                           const PaStreamCallbackTimeInfo* timeInfo,
                           PaStreamCallbackFlags statusFlags,
                           void *userData) {

    (void)timeInfo;
    (void)statusFlags;

    const float *in = (const float*)inputBuffer;
    float *out = (float*)outputBuffer;
        if (!in) {
        memset(out, 0, framesPerBuffer * sizeof(float));
        return paContinue;
    }
    AudioConfig *data = (AudioConfig*) userData;
    unsigned long samples = framesPerBuffer * data->numChannels;

    for (unsigned long i = 0; i < samples; i++) {
        out[i] = in[i];
    }
    ring_buffer_write(&data->ring_buffer, in, framesPerBuffer, data->numChannels);
    return paContinue;
}


PaError change_device(AudioConfig *audio_conf, int newIn, int newOut) {
    if (newIn) {
        audio_conf->inputParameters.device = newIn;
    }
    if (newOut) {
        audio_conf->outputParameters.device = newOut;
    }
    return 0;
    
}


int setup_stream_params(AudioConfig *audio_conf) {
    const PaDeviceInfo *inputInfo, *outputInfo;

    inputInfo = Pa_GetDeviceInfo( audio_conf->inputParameters.device );
    outputInfo = Pa_GetDeviceInfo( audio_conf->outputParameters.device );

    audio_conf->numChannels = inputInfo->maxInputChannels < outputInfo->maxOutputChannels
            ? inputInfo->maxInputChannels : outputInfo->maxOutputChannels;
    
    audio_conf->inputParameters.channelCount = audio_conf->numChannels;
    audio_conf->inputParameters.sampleFormat = PA_SAMPLE_TYPE;
    audio_conf->inputParameters.suggestedLatency = inputInfo->defaultHighInputLatency;
    audio_conf->inputParameters.hostApiSpecificStreamInfo = NULL;
 
    audio_conf->outputParameters.channelCount = audio_conf->numChannels;
    audio_conf->outputParameters.sampleFormat = PA_SAMPLE_TYPE;
    audio_conf->outputParameters.suggestedLatency = outputInfo->defaultHighOutputLatency;
    audio_conf->outputParameters.hostApiSpecificStreamInfo = NULL;

    return 0;                        
}


PaError restart_stream(AudioConfig *audio_conf) {
    PaError err = Pa_StopStream(audio_conf->stream);
    if(err != paNoError) return err;

    err = Pa_CloseStream(audio_conf->stream);
    if (err != paNoError) {
        return err;
    }
    err = Pa_OpenStream(&audio_conf->stream,
                        &audio_conf->inputParameters,
                        &audio_conf->outputParameters,
                        SAMPLE_RATE,
                        FRAMES_PER_BUFFER,
                        paNoFlag,
                        pa_mic_callback,
                        audio_conf);

    if (err != paNoError) {
        return err;
    }
    err = Pa_StartStream(audio_conf->stream);
    if (err != paNoError) {
        return err;
    }
    return 0;
}


PaError mute_stream(AudioConfig *audio_conf) {
    PaError err = 0;
    if(Pa_IsStreamActive(audio_conf->stream)) {
        err = Pa_StopStream(audio_conf->stream);
    }
    return err;
}


PaError unmute_stream(AudioConfig *audio_conf){
    PaError err = 0;
    if(Pa_IsStreamActive(audio_conf->stream) == 0) {
        err = Pa_StartStream(audio_conf->stream);
    }
    return err;
}


void ring_buffer_write(RingBuffer *ring_buffer, const float *input_buffer, unsigned long frames, size_t channels) {
    //printf("ring bf head: %zu, RING_SIZE:%d, framesPerBuffer:%lu\n", ring_buffer->head, RING_SIZE, frames);
    //fflush(stdout);
    for(size_t i = 0; i < frames * channels; i++) {
        ring_buffer->buffer[(ring_buffer->head + i) & (RING_SIZE - 1)] = input_buffer[i];
    }
    ring_buffer->head = (ring_buffer->head + frames * channels) & (RING_SIZE - 1);
}


void ring_buffer_read(RingBuffer *ring_buffer, float *output_buffer, size_t channels, size_t block_size) { 
    size_t start = (ring_buffer->head + RING_SIZE - block_size) & (RING_SIZE - 1);
    //printf("ring bf read start: %zu, block_size: %zu\n", start, block_size);
    if (channels == 2) {
        float left = 0.0f, right = 0.0f;
        for(size_t i = 0; i < block_size; i++) {
            left = ring_buffer->buffer[(start + i * channels) & (RING_SIZE - 1)];
            right = ring_buffer->buffer[(start + i * channels + 1) & (RING_SIZE - 1)];
            output_buffer[i] = (left + right) * 0.5f;
        }
    } else {
        for(size_t i = 0; i < block_size; i++) {
            output_buffer[i] = ring_buffer->buffer[(start + i * channels) & (RING_SIZE - 1)];
        }
    }

    //fflush(stdout);
}
