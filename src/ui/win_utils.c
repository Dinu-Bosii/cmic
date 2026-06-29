#include "win_utils.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>

// Note: Link with dwmapi.lib or add #pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "dwmapi.lib")

void title_bar_dark_mode(void* windowHandle) {
    HWND hwnd = (HWND)windowHandle;
    BOOL USE_DARK_MODE = TRUE;
    BOOL IMMERSIVE_DARK_MODE = 20;
    DwmSetWindowAttribute(hwnd, IMMERSIVE_DARK_MODE, &USE_DARK_MODE, sizeof(USE_DARK_MODE));
}
