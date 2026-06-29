#include "ui.h"
#include <stdio.h>

int ui_init(UIConfig *ui_conf, UISpectrum *spectrum_conf) {
    const int screenWidth = 1280;
    const int screenHeight = 720;
    //SetConfigFlags(FLAG_WINDOW_UNDECORATED);
    //SetConfigFlags(FLAG_WINDOW_TRANSPARENT);

    InitWindow(screenWidth, screenHeight, "cmic");
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));
    GuiLoadStyle("assets/styles/genesis/style_genesis.rgs");
    GuiLoadIcons("assets/icons/iconset.rgi", 0);
    #ifdef _WIN32
    title_bar_dark_mode(GetWindowHandle());
    #endif
    ui_conf->padding = 30;
    ui_conf->line_vt_x = 400;
    spectrum_conf->x = ui_conf->padding + ui_conf->line_vt_x + 2; //+2 for border
    spectrum_conf->h = 200;
    spectrum_conf->w = GetScreenWidth() - ui_conf->line_vt_x - 2*ui_conf->padding;
    spectrum_conf->mid = spectrum_conf->h - spectrum_conf->h/2;
    spectrum_conf->line_w = (float) (spectrum_conf->w  - 4)/ spectrum_conf->line_count;
    //printf("spectrum_conf->w: %d\n", spectrum_conf->w);
    return 0;
}

void draw_spectrum(float *buffer, int buffer_size, UISpectrum *spctr_conf, UIConfig *ui_conf) { 
    for (int i = 0; i < buffer_size; i++) {
        int line_h = (int)(buffer[i] * spctr_conf->h);
        int line_x = spctr_conf->x + (int)(i * spctr_conf->line_w);
        int start_y = ui_conf->padding + spctr_conf->mid - line_h/2;
        int end_y = ui_conf->padding + spctr_conf->mid + line_h/2;
        //printf("line_h:%d, spctr_conf->mid:%d, spctr_conf->line_w: %f\n", line_h, spctr_conf->mid, spctr_conf->line_w);
        //if (i == 0) printf("line_x:%d, start_y:%d, line_x:%d, end_y:%d\n", line_x, start_y, line_x, end_y);
        DrawLine(line_x, start_y, line_x, end_y, GREEN);
    }

}
