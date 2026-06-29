#include "dsp.h"
#define DB_TO_LINEAR_SCALE (20.0f/2.302585092994046f)
#define MIN_DECIBELS (-100.0f)
#define MAX_DECIBELS (-30.0f)

void dsp_init(DSPConfig *dsp_conf) {
    dsp_conf->nfft = 0;
    dsp_conf->is_inverse_fft = 0;
    dsp_conf->cfg = kiss_fftr_alloc( FFT_SIZE, dsp_conf->is_inverse_fft, NULL, NULL);
}

int compute_fft(DSPConfig *dsp_conf) {   
    kiss_fftr( dsp_conf->cfg , dsp_conf->fft_input, dsp_conf->fft_output);
    return 0;
}

void dsp_terminate(DSPConfig *dsp_conf) {
    kiss_fft_free(dsp_conf->cfg);
}

int compute_dB(DSPConfig *dsp_config) {
    int FFT_WINDOW = FFT_SIZE/2 + 1;
    for (int freq = 0; freq < FFT_WINDOW; freq++) {
        float r = dsp_config->fft_output[freq].r;
        float i = dsp_config->fft_output[freq].i;
        float mag_linear = sqrtf(r*r + i*i)/FFT_WINDOW;
        dsp_config->mag_linear[freq] = mag_linear;
        //logf is base e not 10
        float db = logf(fmaxf(mag_linear, 1e-40f))*DB_TO_LINEAR_SCALE;
        float db_norm = Clamp((db - MIN_DECIBELS) / (100 + MAX_DECIBELS),  0.0f, 1.0f);
        dsp_config->mag_dB[freq] = db_norm;
    }
    return 0;
}
