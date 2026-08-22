#include <Arduino.h> // Implicit in .ino sketches, required in a .cpp translation unit
#include <FlickerFreePrint.h> // Flicker-free printing to TFT
#include <ComEVesc.h> // Communication with VESC controller
#include <TFT_eSPI.h> // Hardware-specific library for TFT display
#include <SPI.h>
#include "EEPROMAnything.h" // Easy access to EEPROM storage

// Global variables for tracking speed, distance, and motor data
float trip;
float startup_total_km;
float last_total_km_stored;
float total_km;
float speed;
float watts;
int brightness = 255;
char fmt[10];


// Display variant. The dashboard is laid out for the 3.5" panel (480x320);
// DISPLAY_2_8 rebuilds the same layout on the 2.8" ESP32-2432S028R (320x240).
// platformio.ini selects it; building without the flag keeps the 3.5" layout.
#ifndef DISPLAY_2_8
  #define DISPLAY_2_8 0
#endif

#if DISPLAY_2_8
// 2.8" ESP32-2432S028R (320x240). The geometry, the rotation and every
// coordinate below are taken from the project this display was forked from
// (https://github.com/Gh0513d/SVD), which was written for this exact panel, so
// the layout is the one that was already proven on it rather than a rescale of
// the 3.5" one.
constexpr int16_t TFT_NATIVE_WIDTH = 240;
constexpr int16_t TFT_NATIVE_HEIGHT = 320;
constexpr int16_t TFT_LANDSCAPE_WIDTH = 320;
constexpr uint8_t TFT_LANDSCAPE_ROTATION = 3;

// The original draws on a plain black screen; it has no background artwork and
// so no baked-in unit label to cover up either.
#define DRAW_BACKGROUND 0

#define SPEEDFONT &JerseyM54_82pt7b // Large font for displaying speed
#define SPEED_TEXT_SIZE 1
#define ERPM_TEXT_SIZE 1
#define DATA_TEXT_SIZE 1
#define DATAFONTSMALL &JerseyM54_18pt7b // Alternative small font
#define SET_SIDE_LABEL_FONT() tft.setTextFont(1)

#define POS_SPEED           35, 150
#define POS_ERPM_Y          100
#define POS_SETUP_MSG       40, 160
#define POS_VESCT           20, 220
#define POS_VESCT_LABEL     30, 235
#define POS_MOTORT         125, 220
#define POS_MOTORT_LABEL   125, 235
// The original column starts at x=270, but it only ever held two or three
// narrow characters there. This fork puts the wattage in that slot, which
// reaches five characters ("-1650"), so the column is shifted 27px left to keep
// the widest reading inside the 320px panel.
#define POS_BATTERY        243,  25
#define POS_BATTERY_LABEL  238,  30
#define POS_WATTS          243,  60
#define POS_WATTS_LABEL    238,  65
#define POS_ERROR          243,  60
#define POS_PHASE_A        243,  95
#define POS_PHASE_A_LABEL  238, 100
#define POS_BATT_A         243, 130
#define POS_BATT_A_LABEL   238, 135
#define POS_ODO            230, 220
#define POS_ODO_LABEL      230, 235
#else
// 3.5" panel (480x320), the layout this fork was customised for.
constexpr int16_t TFT_NATIVE_WIDTH = 320;
constexpr int16_t TFT_NATIVE_HEIGHT = 480;
constexpr int16_t TFT_LANDSCAPE_WIDTH = 480;
constexpr uint8_t TFT_LANDSCAPE_ROTATION = 1;

#define DRAW_BACKGROUND 1

#define SPEEDFONT &JerseyM54_82pt7b // Large font for displaying speed
#define SPEED_TEXT_SIZE 1
#define ERPM_TEXT_SIZE 2
#define DATA_TEXT_SIZE 2
#define DATAFONTSMALL &JerseyM54_18pt7b // Alternative small font
#define SET_SIDE_LABEL_FONT() tft.setFreeFont(DATAFONTSMALLTEXT)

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
#endif
#define DATAFONTSMALL2 &JerseyM54_14pt7b // Base font for Battery and Watts values
#define DATAFONTSMALLTEXT &Blockletter8pt7b // Font for smaller text labels

// Speed and distance come straight from the VESC (COMM_GET_VALUES_SETUP), which converts
// them using the motor poles, gear ratio and wheel diameter stored in its own settings
// (VESC Tool -> Motor Settings -> General -> Additional Info).
#define DISPLAY_ERPM 0 // 1: display raw VESC ERPM; 0: display km/h

#if DISPLAY_ERPM
  #define SPEED_UNIT_LABEL "ERPM"
#else
  #define SPEED_UNIT_LABEL "km/h"
#endif

// Pin configs for the hardware

#define RXD2 35 // DISPLAY RX GPIO35 <- VESC TX
#define TXD2 22 // DISPLAY TX GPIO22 -> VESC RX

#define LDR_PIN 34 // Light Detecting Resistor that sits on top right of the display
#if DISPLAY_2_8
  #define LCD_BACK_LIGHT_PIN 21 // ESP32-2432S028R drives its backlight from GPIO21
#else
  #define LCD_BACK_LIGHT_PIN 27
#endif
#define STARTUP_DISPLAY_MS 3000


// User-configurable settings for warnings and thresholds
int EEPROM_MAGIC_VALUE = 0; // EEPROM magic value to track saved data
#define EEPROM_UPDATE_EACH_KM 0.1 // Frequency of EEPROM updates (every 0.1 km)

int COLOR_WARNING_SPEED = TFT_RED; // Color for speed warning display
#define HIGH_SPEED_WARNING 60 // Speed threshold for warnings (60 km/h)

int COLOR_WARNING_TEMP_VESC = TFT_WHITE; // Color for VESC temperature warnings
#define VESC_TEMP_WARNING1 50 // First temperature warning threshold (50°C)
#define VESC_TEMP_WARNING2 80 // Second temperature warning threshold (80°C)

int COLOR_WARNING_TEMP_MOTOR = TFT_WHITE; // Color for motor temperature warnings
#define MOTOR_TEMP_WARNING1 80 // First motor temperature warning threshold (80°C)
#define MOTOR_TEMP_WARNING2 120 // Second motor temperature warning threshold (120°C)

int BATTERY_WARNING_COLOR = TFT_WHITE; // Color for battery voltage warnings
#define BATTERY_WARNING_HIGH 67.2 // High voltage warning threshold (67.2V)
#define BATTERY_WARNING_LOW 54.4 // Low voltage warning threshold (54.4V)
#define BATTERY_WARNING_0 48.0 // Voltage Cut warning treshold(48V)

int ERROR_WARNING_COLOR = TFT_WHITE; // Color for error warnings

#define DO_LOGO_DRAW // Uncomment if you want enable startup logo and background logo [Currently disbaled version doesn't work so don't disable!]
#define DEBUG_MODE

#ifdef DO_LOGO_DRAW
#include <PNGdec.h> // PNG decoder library
#if DISPLAY_2_8
  #include "startup_image_320x240.h" // PNG data for startup logo
#else
  #include "startup_image.h" // PNG data for startup logo
  #include "background_image.h" // PNG data for background image
#endif
PNG png; // PNG decoder instance
#endif

// Other settings
int Screen_refresh_delay = 50; // Delay between screen refreshes (ms)
ComEVesc UART; // VESC UART instance
HardwareSerial VescSerial(1);


TFT_eSPI tft = TFT_eSPI(TFT_NATIVE_WIDTH, TFT_NATIVE_HEIGHT);
FlickerFreePrint<TFT_eSPI> Data1(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data2(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data3(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data4(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data5(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data6(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data7(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data8(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data9(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data10(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data11(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data1t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data2t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data3t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data4t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data5t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data6t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data7t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data8t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data9t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data10t(&tft, TFT_WHITE, TFT_BLACK);
FlickerFreePrint<TFT_eSPI> Data11t(&tft, TFT_WHITE, TFT_BLACK);

#ifdef DO_LOGO_DRAW
// PNGdec 1.0.x uses a void callback, while newer releases use int.
// Derive the return type from PNG_DRAW_CALLBACK so both APIs compile.
template <typename Callback>
struct PngCallbackReturn;

template <typename ReturnType, typename ArgumentType>
struct PngCallbackReturn<ReturnType(ArgumentType)> {
  typedef ReturnType Type;
};

template <typename ReturnType>
struct PngCallbackSuccess {
  static ReturnType value() {
    return static_cast<ReturnType>(1);
  }
};

template <>
struct PngCallbackSuccess<void> {
  static void value() {}
};

typedef PngCallbackReturn<PNG_DRAW_CALLBACK>::Type PngDrawReturn;

PngDrawReturn pngDraw(PNGDRAW * pDraw);

PngDrawReturn pngDraw(PNGDRAW * pDraw) {
  uint16_t lineBuffer[TFT_LANDSCAPE_WIDTH];
  png.getLineAsRGB565(pDraw, lineBuffer, PNG_RGB565_BIG_ENDIAN, 0xffffffff);
  tft.pushImage(0, pDraw->y, pDraw->iWidth, 1, lineBuffer);
  return PngCallbackSuccess<PngDrawReturn>::value();
}

bool drawFlashPng(const unsigned char *imageData, size_t imageSize, const char *imageName) {
  int16_t result = png.openFLASH((uint8_t *)imageData, imageSize, pngDraw);

  #ifdef DEBUG_MODE
  Serial.printf("PNG %s open: %d\n", imageName, result);
  #endif

  if (result == PNG_SUCCESS) {
    tft.startWrite();
    result = png.decode(NULL, 0);
    tft.endWrite();
  }
  png.close();

  #ifdef DEBUG_MODE
  Serial.printf("PNG %s decode: %d\n", imageName, result);
  #endif

  return result == PNG_SUCCESS;
}
#endif

#if DRAW_BACKGROUND
void drawSpeedUnit() {
  // Cover the unit embedded in the background and draw the selected unit.
  tft.fillRect(174, 238, 68, 20, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setFreeFont(DATAFONTSMALLTEXT);
  tft.drawString(SPEED_UNIT_LABEL, TFT_LANDSCAPE_WIDTH / 2, 249);
  tft.setTextDatum(TL_DATUM);
}
#endif

void checkvalues() {
  total_km = startup_total_km + trip;
  bool traveled_enough_distance = (total_km - last_total_km_stored >= EEPROM_UPDATE_EACH_KM);
  if (traveled_enough_distance) {
    last_total_km_stored = total_km;
    EEPROM_writeAnything(EEPROM_MAGIC_VALUE, total_km);
  }
}

void setup(void) {
  #ifdef DEBUG_MODE
  Serial.begin(115200); // Debug MicroUSB
  #endif

  VescSerial.begin(115200, SERIAL_8N1, RXD2, TXD2); // VESC RX TX
  // Wait for the Serial port to be ready
  while (!VescSerial) {
    delay(10);
  }
  UART.setSerialPort(&VescSerial);
  #ifdef DEBUG_MODE
  UART.setDebugPort(&Serial);
  #endif

  // The startup image is drawn before loop(), so the backlight must already be on.
  pinMode(LCD_BACK_LIGHT_PIN, OUTPUT);
  analogWrite(LCD_BACK_LIGHT_PIN, brightness);

  tft.begin();
  EEPROM.begin(100);
  tft.setRotation(TFT_LANDSCAPE_ROTATION);
  tft.fillScreen(TFT_BLACK);

  #ifdef DO_LOGO_DRAW
  drawFlashPng(startup_image, sizeof(startup_image), "startup");
  delay(STARTUP_DISPLAY_MS);
  #endif

  UART.getVescValuesSetup();
  EEPROM_readAnything(EEPROM_MAGIC_VALUE, startup_total_km);
  if (isnan(startup_total_km)) {
    tft.setCursor(POS_SETUP_MSG);
    tft.setTextFont(4);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.print("SETUP EPROM...");
    for (int i = 0; i <100; i++){
	    EEPROM_writeAnything(i,0);
    }
    EEPROM_writeAnything(EEPROM_MAGIC_VALUE,0.0);
    delay(1500);
    ESP.restart();
  }
  last_total_km_stored = startup_total_km;
  trip = UART.data.distanceAbs / 1000.0;
  if (startup_total_km != 0) {
    startup_total_km = startup_total_km - trip;
  }

  tft.fillScreen(TFT_BLACK);
  #if DRAW_BACKGROUND
  drawFlashPng(background_image, sizeof(background_image), "background");
  drawSpeedUnit();
  #endif
}
void loop() {
  UART.getVescValuesSetup();
  trip = UART.data.distanceAbs / 1000.0; // The VESC counts meters for us
  speed = UART.data.speed * 3.6; // The VESC reports m/s, only the unit changes here
  watts = UART.data.inpVoltage*UART.data.avgInputCurrent;
  int sensorValue = analogRead(LDR_PIN);
  if(sensorValue <= 200){sensorValue = 200;}
  brightness = map(sensorValue, 200, 1000, 255, 25);
  if(brightness <= 25){brightness=25;} //stupid map function gets destroyed when input value goes over specified 
  analogWrite(LCD_BACK_LIGHT_PIN, brightness);

  //Main Speed --------------------------------------------------------------------------

  #if DISPLAY_ERPM
  long speedDisplayValue = (long)UART.data.rpm;
  if (speedDisplayValue < 0) {
    speedDisplayValue = -speedDisplayValue;
  }
  COLOR_WARNING_SPEED = TFT_WHITE;
  #else
  long speedDisplayValue = _max((long)speed, 0L);
  if (speedDisplayValue > HIGH_SPEED_WARNING) {
    COLOR_WARNING_SPEED = TFT_RED;
  } else {
    COLOR_WARNING_SPEED = TFT_WHITE;
  }
  #endif
  #if DISPLAY_ERPM
  // Center raw ERPM even when its number of digits changes.
  static char previousErpmText[12] = "";
  static int16_t previousErpmX = -1;
  char erpmText[12];
  snprintf(erpmText, sizeof(erpmText), "%ld", speedDisplayValue);

  tft.setTextFont(7);
  tft.setTextSize(ERPM_TEXT_SIZE);
  const int16_t erpmY = POS_ERPM_Y;

  if (strcmp(erpmText, previousErpmText) != 0) {
    if (previousErpmX >= 0) {
      tft.setCursor(previousErpmX, erpmY);
      tft.setTextColor(TFT_BLACK, TFT_BLACK);
      tft.print(previousErpmText);
    }

    const int16_t erpmX = (tft.width() - tft.textWidth(erpmText)) / 2;
    tft.setCursor(erpmX, erpmY);
    tft.setTextColor(COLOR_WARNING_SPEED, TFT_BLACK);
    tft.print(erpmText);

    strncpy(previousErpmText, erpmText, sizeof(previousErpmText) - 1);
    previousErpmText[sizeof(previousErpmText) - 1] = '\0';
    previousErpmX = erpmX;
  }
  tft.setTextSize(1);
  #else
  Data1.setTextColor(TFT_BLACK, TFT_BLACK);
  tft.setFreeFont(SPEEDFONT);
  tft.setTextSize(SPEED_TEXT_SIZE);
  tft.setCursor(POS_SPEED);
  Data1.setTextColor(COLOR_WARNING_SPEED, TFT_BLACK);
  Data1.print(speedDisplayValue);
  tft.setTextSize(1);
  #endif

  //Vesc Temp --------------------------------------------------------------------------

  if (UART.data.tempMosfet > VESC_TEMP_WARNING1) {
    COLOR_WARNING_TEMP_VESC = TFT_YELLOW;
  }
  if (UART.data.tempMosfet > VESC_TEMP_WARNING2) {
    COLOR_WARNING_TEMP_VESC = TFT_RED;
  } else {
    COLOR_WARNING_TEMP_VESC = TFT_GREEN;
  }

    tft.setCursor(POS_VESCT);
    tft.setFreeFont(DATAFONTSMALL);
    Data2.setTextColor(COLOR_WARNING_TEMP_VESC, TFT_BLACK);
    dtostrf(UART.data.tempMosfet, 3, 0, fmt);
    Data2.print(fmt);

    tft.setCursor(POS_VESCT_LABEL);
    tft.setFreeFont(DATAFONTSMALLTEXT);
    Data2t.setTextColor(TFT_WHITE, TFT_BLACK);
    Data2t.print("VescT"); 
  
  //Motor Temp --------------------------------------------------------------------------

  if (UART.data.tempMotor > MOTOR_TEMP_WARNING1) {
    COLOR_WARNING_TEMP_MOTOR = TFT_YELLOW;
  }
  if (UART.data.tempMotor > MOTOR_TEMP_WARNING2) {
    COLOR_WARNING_TEMP_MOTOR = TFT_RED;
  } else {
    COLOR_WARNING_TEMP_MOTOR = TFT_GREEN;
  }
  
    tft.setCursor(POS_MOTORT);
    tft.setFreeFont(DATAFONTSMALL);
    Data11.setTextColor(COLOR_WARNING_TEMP_MOTOR, TFT_BLACK);
    dtostrf(UART.data.tempMotor, 3, 0, fmt);
    Data11.print(fmt);

    tft.setCursor(POS_MOTORT_LABEL);
    tft.setFreeFont(DATAFONTSMALLTEXT);
    Data11t.setTextColor(TFT_WHITE, TFT_BLACK);
    Data11t.print("MotorT"); 

  //Battery Voltage --------------------------------------------------------------------------

  if (UART.data.inpVoltage > BATTERY_WARNING_HIGH) {
    BATTERY_WARNING_COLOR = TFT_RED;
  } else if (UART.data.inpVoltage < BATTERY_WARNING_0) {
    BATTERY_WARNING_COLOR = TFT_RED;
  } else if (UART.data.inpVoltage < BATTERY_WARNING_LOW) {
    BATTERY_WARNING_COLOR = TFT_YELLOW;
  } else if (BATTERY_WARNING_LOW < UART.data.inpVoltage < BATTERY_WARNING_HIGH) {
    BATTERY_WARNING_COLOR = TFT_GREEN;
  }

  tft.setFreeFont(DATAFONTSMALL2);
  tft.setTextSize(DATA_TEXT_SIZE);
  Data4.setTextColor(BATTERY_WARNING_COLOR, TFT_BLACK);
  tft.setCursor(POS_BATTERY);
  dtostrf(UART.data.inpVoltage, 3, 1, fmt);
  Data4.print(fmt);
  tft.setTextSize(1);

  tft.setCursor(POS_BATTERY_LABEL);
  tft.setTextFont(1);
  Data4t.setTextColor(TFT_WHITE, TFT_BLACK);
  Data4t.print("Battery");

    //Watt/Error display --------------------------------------------------------------------------

  if (UART.data.error == 0){ // Display Watts when no error(0)
	  tft.setFreeFont(DATAFONTSMALL2);
	  tft.setTextSize(DATA_TEXT_SIZE);
	  Data10.setTextColor(TFT_WHITE, TFT_BLACK);
	  tft.setCursor(POS_WATTS);
	  dtostrf(watts, 5, 0, fmt);
	  Data10.print(fmt);
	  tft.setTextSize(1);
	
	  tft.setCursor(POS_WATTS_LABEL);
	  tft.setTextFont(1);
	  Data10t.setTextColor(TFT_WHITE, TFT_BLACK);
	  Data10t.print("Watts");
  }else{ //	Error display when present
	  if (UART.data.error > 0) {
	  	ERROR_WARNING_COLOR = TFT_RED;
	  }else{
	    ERROR_WARNING_COLOR = TFT_GREEN;
	  }
	  tft.setFreeFont(DATAFONTSMALL2);
	  tft.setTextSize(DATA_TEXT_SIZE);
	  Data10.setTextColor(ERROR_WARNING_COLOR, TFT_BLACK);
	  tft.setCursor(POS_ERROR);
	  dtostrf(UART.data.error, 2, 0, fmt);
	  Data10.print(fmt);
	  tft.setTextSize(1);
				
	  tft.setCursor(POS_WATTS_LABEL);
	  tft.setTextFont(1);
	  Data10t.setTextColor(TFT_WHITE, TFT_BLACK);
	  Data10t.print("Error");
  }

  //Motor-Phase Current --------------------------------------------------------------------------

  tft.setCursor(POS_PHASE_A);
  tft.setFreeFont(DATAFONTSMALL);
  Data6.setTextColor(TFT_GREEN, TFT_BLACK);
  dtostrf(UART.data.avgMotorCurrent, 3, 0, fmt);
  Data6.print(fmt);

  tft.setCursor(POS_PHASE_A_LABEL);
  SET_SIDE_LABEL_FONT();
  Data6t.setTextColor(TFT_WHITE, TFT_BLACK);
  Data6t.print("PHASE A");
  
  //Battery Current --------------------------------------------------------------------------

  tft.setCursor(POS_BATT_A);
  tft.setFreeFont(DATAFONTSMALL);
  Data7.setTextColor(TFT_GREEN, TFT_BLACK);
  dtostrf(UART.data.avgInputCurrent, 3, 0, fmt);
  Data7.print(fmt);

  tft.setCursor(POS_BATT_A_LABEL);
  SET_SIDE_LABEL_FONT();
  Data7t.setTextColor(TFT_WHITE, TFT_BLACK);
  Data7t.print("BATT A");

  //Odometer Text (TRIP) --------------------------------------------------------------------------

  tft.setCursor(POS_ODO);
  tft.setFreeFont(DATAFONTSMALL);

  Data9.setTextColor(TFT_WHITE, TFT_BLACK);
  dtostrf(total_km, 4, 0, fmt);
  Data9.print(fmt);

  tft.setCursor(POS_ODO_LABEL);
  tft.setFreeFont(DATAFONTSMALLTEXT);
  Data9t.setTextColor(TFT_WHITE, TFT_BLACK);
  Data9t.print("ODOMETER");
  
  delay(Screen_refresh_delay);
  checkvalues();
}
