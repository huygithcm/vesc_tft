#pragma once

// ESP32-2432S028R / ILI9341, native portrait 240x320, used in landscape.
#define DISPLAY_NAME "2.8 inch (320x240)"

constexpr int16_t TFT_NATIVE_WIDTH = 240;
constexpr int16_t TFT_NATIVE_HEIGHT = 320;
constexpr int16_t TFT_LANDSCAPE_WIDTH = 320;
constexpr uint8_t TFT_LANDSCAPE_ROTATION = 3;

#define LCD_BACK_LIGHT_PIN 21
#define DRAW_BACKGROUND 1
#define REDRAW_SPEED_UNIT 0

#define SPEED_TEXT_SIZE 1
#define ERPM_TEXT_SIZE 1
#define DATA_TEXT_SIZE 1

#define POS_SPEED           83, 162
#define POS_ERPM_Y          100
#define POS_SETUP_MSG       40, 160
#define POS_VESCT            5, 220
#define POS_VESCT_LABEL     15, 235
#define POS_MOTORT          65, 220
#define POS_MOTORT_LABEL    65, 235
#define POS_BATTERY         10,  25
#define POS_BATTERY_LABEL   10,  30
#define POS_WATTS          260,  25
#define POS_WATTS_LABEL    270,  30
#define POS_ERROR          270,  25
#define POS_PHASE_A        270, 220
#define POS_PHASE_A_LABEL  265, 235
#define POS_BATT_A         220, 220
#define POS_BATT_A_LABEL   215, 235
#define POS_ODO            145, 220
#define POS_ODO_LABEL      135, 235
