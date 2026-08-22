#pragma once

// 3.5-inch panel, native portrait 320x480, used in landscape.
#define DISPLAY_NAME "3.5 inch (480x320)"

constexpr int16_t TFT_NATIVE_WIDTH = 320;
constexpr int16_t TFT_NATIVE_HEIGHT = 480;
constexpr int16_t TFT_LANDSCAPE_WIDTH = 480;
constexpr uint8_t TFT_LANDSCAPE_ROTATION = 1;

#define LCD_BACK_LIGHT_PIN 27
#define DRAW_BACKGROUND 1
#define REDRAW_SPEED_UNIT 1

#define SPEED_TEXT_SIZE 1
#define ERPM_TEXT_SIZE 2
#define DATA_TEXT_SIZE 2

#define POS_SPEED          160, 220
#define POS_ERPM_Y         104
#define POS_SETUP_MSG      150, 160
#define POS_VESCT           20, 298
#define POS_VESCT_LABEL     20, 315
#define POS_MOTORT         110, 298
#define POS_MOTORT_LABEL   105, 315
#define POS_BATTERY         20,  70
#define POS_BATTERY_LABEL   20,  82
#define POS_WATTS          355,  70
#define POS_WATTS_LABEL    410,  82
#define POS_ERROR          404,  70
#define POS_PHASE_A        410, 298
#define POS_PHASE_A_LABEL  405, 315
#define POS_BATT_A         320, 298
#define POS_BATT_A_LABEL   318, 315
#define POS_ODO            205, 298
#define POS_ODO_LABEL      205, 315
