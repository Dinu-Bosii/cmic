#include "kiss_fft.h"
#include "kiss_fftr.h"
#include "raymath.h"
#define FFT_SIZE 1024

typedef struct {
    // real to complex fft -> FFT_SIZE
    float fft_input[FFT_SIZE];
    kiss_fft_cpx fft_output[FFT_SIZE/2 + 1];
    kiss_fftr_cfg cfg;
    int is_inverse_fft;
    int nfft;
    float mag_linear[FFT_SIZE/2 + 1];
    float mag_dB[FFT_SIZE/2 + 1];
} DSPConfig;

void dsp_init(DSPConfig *dsp_conf);
int compute_fft(DSPConfig *dsp_conf);
void dsp_terminate(DSPConfig *dsp_conf);
int compute_dB(DSPConfig *dsp_config);
