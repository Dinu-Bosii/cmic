#ifndef UI_H
#define UI_H

#include "raylib.h"
#ifdef _WIN32
#include "win_utils.h"
#endif

#include "raygui.h"
#endif

typedef struct {
    int padding;
    int line_vt_x;
} UIConfig;

typedef struct {
    int x;
    int h;
    int w;
    int mid;
    float line_w;
    int line_count;
} UISpectrum;

int ui_init(UIConfig *ui_conf, UISpectrum *spectrum_conf);
void draw_spectrum(float *buffer, int buffer_size, UISpectrum *spctr_conf, UIConfig *ui_conf); //uses magnitude or dB data
