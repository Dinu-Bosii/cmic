#include "audio/audio.h"
#include "raygui.h"
#include "ui/ui.h"
#include "dsp/dsp.h"
#define RAYGUI_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
//#include "iconset.h"
#include "raygui.h"
#pragma GCC diagnostic pop
char input_device_list[1024];
char output_device_list[1024];
const int global_btn_h = 30;
const int global_btn_w = 300;
const int global_btn_icon_h = 30;
const int global_btn_icon_w = 30;
int status_bar_height = 20;
int line_hzt_x = 40 + 320;
int btn_mute_x = 50 + 135;
int btn_mute_y = 110 + 90;
bool is_muted = false;
int btn_mute = 0;
float input_gain = 0;
char *input_gain_str = "";
float gain_min_db = -60;
float gain_max_db = 12;

kiss_fft_cfg fft_conf = NULL;
struct {
    char status[MAX_DEVICES];
    char message[256];
} status_bar_info;

AudioConfig audio_conf;
DSPConfig dsp_conf;
UIConfig ui_conf;
UISpectrum spectrum_conf;

int main(void) {
    PaError err = audio_init(&audio_conf, input_device_list, output_device_list);
    if (err != paNoError) {
        audio_terminate(err);
        return 1;
    }
    //printf("%s\n", input_device_list);
    dsp_init(&dsp_conf);
    spectrum_conf.line_count = FFT_SIZE/2 + 1;
    ui_init(&ui_conf, &spectrum_conf);
    int dropdown_in_active = 0;
    int dropdown_out_active = 0;
    bool dropdown_in_edit = false;
    bool dropdown_out_edit = false;
    int dropdown_in = 0;
    int dropdown_out = 0;

    // Set default device on dropdown menus
    for (PaDeviceIndex ui_device_index = 0; ui_device_index < MAX_DEVICES; ui_device_index++){
        //printf("audio_conf.input_device_map[ui_device_index]: %d\n", audio_conf.input_device_map[ui_device_index]);
        if (audio_conf.input_device_map[ui_device_index] == audio_conf.inputParameters.device) {
            dropdown_in_active = ui_device_index;
        }
        if (audio_conf.output_device_map[ui_device_index] == audio_conf.outputParameters.device) {
            dropdown_out_active = ui_device_index;
        }
    }
    printf("input_device_map[dropdown_in_active]: %d, inputParameters.device : %d\n", 
    audio_conf.input_device_map[dropdown_in_active],
    audio_conf.inputParameters.device);
    // For status bar: Pa_GetStreamCpuLoad()
    strcpy(status_bar_info.status, "Placeholder Text");
    int bg = GuiGetStyle(DEFAULT, BACKGROUND_COLOR);
    Color background = GetColor(bg);
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {

        // Update
        //----------------------------------------------------------------------------------
        if (!is_muted) {
            ring_buffer_read(&audio_conf.ring_buffer, dsp_conf.fft_input, audio_conf.numChannels, FFT_SIZE);
            compute_fft(&dsp_conf);
            compute_dB(&dsp_conf);

        }

         if (dropdown_in_edit == false && 
                audio_conf.input_device_map[dropdown_in_active] != audio_conf.inputParameters.device) { 
            audio_conf.inputParameters.device = audio_conf.input_device_map[dropdown_in_active];

            setup_stream_params(&audio_conf);
            err = restart_stream(&audio_conf);
            if (err != paNoError) {
                break;
            }       
        }
        if (dropdown_out_edit == false && 
                audio_conf.output_device_map[dropdown_out_active] != audio_conf.outputParameters.device) { 
            audio_conf.outputParameters.device = audio_conf.output_device_map[dropdown_out_active];
            setup_stream_params(&audio_conf);
            restart_stream(&audio_conf);
        }
        if (dropdown_in){
            //update the device list here
            dropdown_in_edit = !dropdown_in_edit;
            dropdown_out_edit = false; 
        } else if (dropdown_out) {
            dropdown_out_edit = !dropdown_out_edit;
            dropdown_in_edit = false; 
        }

        if (btn_mute) {
            printf("btn_mute = %d\n", btn_mute);
            is_muted = !is_muted;
            if (is_muted) {
                mute_stream(&audio_conf);
            } else {
                unmute_stream(&audio_conf);
            }
        }

        //----------------------------------------------------------------------------------
        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();
        ClearBackground(background);
        btn_mute = GuiButton((Rectangle){ btn_mute_x, 110 + 90, global_btn_icon_w, global_btn_icon_h}, 
        GuiIconText(0, ""));
        if (is_muted) {
            GuiDrawIcon(0, btn_mute_x+7, 110 + 97, 1, RED);
        }
        //GuiColorPicker
        // Gain Slider
        DrawText("Input Gain", 50, 240, 16, BLACK);
        GuiSlider((Rectangle){ 50 + 10, 260, 300, 10},
        "", "", &input_gain, gain_min_db, gain_max_db);
        //input_gain_str = str
        //DrawText("%fdB\n",);
        //horizontal line 
        DrawLineEx((Vector2){40, 170}, (Vector2){line_hzt_x, 170}, 2.5, GRAY);
        //vertical line
        DrawLineEx((Vector2){ui_conf.line_vt_x, ui_conf.padding}, 
        (Vector2){ui_conf.line_vt_x, GetScreenHeight() - status_bar_height - ui_conf.padding}, 2.5, GRAY);

        //device menus
        if (dropdown_in_edit == false && audio_conf.input_devices_count > 1) {
            DrawText("Output Device", 50, 30 + 60, 16, BLACK);
            dropdown_out = GuiDropdownBox(
                (Rectangle){ 50, 110, 300, global_btn_h },
                output_device_list, &dropdown_out_active, dropdown_out_edit);
            }
              
        DrawText("Input Device", 50, ui_conf.padding, 16, BLACK);
        dropdown_in = GuiDropdownBox(
            (Rectangle){ 50, 50, 300, global_btn_h },
                input_device_list, &dropdown_in_active, dropdown_in_edit);

        //audio visuals
        GuiDrawRectangle((Rectangle){ui_conf.line_vt_x + ui_conf.padding, ui_conf.padding, 
                                    spectrum_conf.w, spectrum_conf.h}, 2, GRAY, BLACK); 
        if (!is_muted) {                         
            draw_spectrum(dsp_conf.mag_dB, FFT_SIZE/2 + 1, &spectrum_conf, &ui_conf);
        }

        GuiStatusBar((Rectangle){ 0, GetScreenHeight() - status_bar_height, 
            GetScreenWidth(), status_bar_height}, status_bar_info.status);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    //--------------------------------------------------------------------------------------
    CloseWindow();        // Close window and OpenGL context
    audio_terminate(err);
    dsp_terminate(&dsp_conf);
    return 0;
}
