// Example TFT_eSPI User_Setup.h configuration
// Copy this to your TFT_eSPI library folder: Arduino/libraries/TFT_eSPI/User_Setup.h

// ##################################################################################
// Section 1: Select your display driver
// ##################################################################################

// Choose ONE of these based on your display controller:
#define ILI9488_DRIVER    // Most common for 480x320 displays
// #define ILI9341_DRIVER // Alternative 
// #define ST7796_DRIVER  // Alternative
// #define ILI9486_DRIVER // Alternative

// ##################################################################################
// Section 2: ESP32-S3 Pin Configuration
// ##################################################################################

// Define the SPI pins for your ESP32-S3 connection
// Adjust these to match YOUR specific wiring!

#define TFT_MISO 12  // MISO - Master In Slave Out
#define TFT_MOSI 11  // MOSI - Master Out Slave In  
#define TFT_SCLK 10  // Clock
#define TFT_CS   9   // Chip Select
#define TFT_DC   8   // Data/Command
#define TFT_RST  7   // Reset (or connect to ESP32 EN pin)

// Optional: Backlight control (PWM capable pin)
// #define TFT_BL   6   // Backlight control
// #define TFT_BACKLIGHT_ON HIGH  // Level to turn backlight ON

// ##################################################################################
// Section 3: Font Loading
// ##################################################################################

#define LOAD_GLCD   // Font 1: Original Adafruit 8 pixel font
#define LOAD_FONT2  // Font 2: Small 16 pixel high font
#define LOAD_FONT4  // Font 4: Medium 26 pixel high font
#define LOAD_FONT6  // Font 6: Large 48 pixel font
#define LOAD_FONT7  // Font 7: 7 segment 48 pixel font
#define LOAD_FONT8  // Font 8: Large 75 pixel font

#define SMOOTH_FONT // Enable anti-aliased fonts

// ##################################################################################
// Section 4: SPI Frequency
// ##################################################################################

#define SPI_FREQUENCY  27000000  // 27MHz - safe for most displays
// #define SPI_FREQUENCY  40000000  // 40MHz - faster but may be unstable
// #define SPI_FREQUENCY  55000000  // 55MHz - maximum but risky

#define SPI_READ_FREQUENCY  20000000  // Read operations

// Optional: Use DMA for faster display updates
// #define SPI_DMA_CH 1

// ##################################################################################
// Section 5: Display Size
// ##################################################################################

#define TFT_WIDTH  480
#define TFT_HEIGHT 320

// ##################################################################################
// Common Freenove ESP32-S3 Pin Configurations
// ##################################################################################

/*
Option 1: Using HSPI (default SPI for most ESP32-S3):
#define TFT_MISO 13
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS   10
#define TFT_DC   9
#define TFT_RST  8

Option 2: Using VSPI pins:
#define TFT_MISO 12
#define TFT_MOSI 11
#define TFT_SCLK 10
#define TFT_CS   9
#define TFT_DC   8
#define TFT_RST  7

Option 3: Custom pins (check your board schematic):
Measure continuity from your display connector to ESP32-S3 pins
*/
