#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<portaudio.h>
#define SAMPLE_RATE (48000)
#define FRAMES_PER_BUFFER (256)
#define SAMPLE_SILENCE (0.0f)
#define SAMPLE_SIZE (4)
#define PA_SAMPLE_TYPE  paFloat32
#define MAX_DEVICES 32
#define RING_SIZE 4096

typedef struct {
    float buffer[RING_SIZE];
    size_t head;
} RingBuffer;

typedef struct {
    PaStream *stream;
    PaStreamParameters inputParameters, outputParameters;
    int numChannels;
    double sampleRate;
    PaHostApiIndex host_api;
    RingBuffer ring_buffer;
    int streamStatus;
    int input_devices_count;
    int output_devices_count;
    PaDeviceIndex input_device_map[MAX_DEVICES];
    PaDeviceIndex output_device_map[MAX_DEVICES];
} AudioConfig;


PaError audio_init(AudioConfig *audio_conf, char *input_device_list, char *output_device_list);
PaError change_device(AudioConfig *audio_conf, int newIn, int newOut);
PaError restart_stream(AudioConfig *audio_conf);
PaError mute_stream(AudioConfig *audio_conf);
PaError unmute_stream(AudioConfig *audio_conf);
int setup_stream_params(AudioConfig *audio_conf);
int audio_terminate(PaError err);
void ring_buffer_read(RingBuffer *ring_buffer, float *output_buffer, size_t ch_count, size_t amount);
void ring_buffer_write(RingBuffer *ring_buffer, const float *input_buffer, unsigned long frames, size_t channels);

