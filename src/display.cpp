#include "display.h"

constexpr bool ZIGZAG = false; // Set false if your panel is wired in straight rows instead of zigzag
constexpr bool FLIP_H = true; // Set true if the image displays mirrored left to right
constexpr bool FLIP_V = true; // Set true if the image displays upside down

bool blinkVisible = false;
unsigned long blinkTimer = 0;

CRGB leds[NUM_LEDS];

// Convert (x,y) coordinates to the corresponding index in the matrix
static uint16_t coordToIndex(uint8_t x, uint8_t y) { // copied from internet
  if (FLIP_H) x = (MATRIX_WIDTH - 1) - x;
  if (FLIP_V) y = (MATRIX_HEIGHT - 1) - y;

  if (ZIGZAG && (y & 0x01)) {
    x = (MATRIX_WIDTH - 1) - x;
  }
  return (y * MATRIX_WIDTH) + x;
}

// Set the color of a pixel at (x,y)
static void setPixel(uint8_t x, uint8_t y, CRGB color) { // copied from internet
  if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT) 
    return;
  leds[coordToIndex(x, y)] = color;
}

void drawMatrix( // copied from internet, added clear and show buffer as options
    bool matrix[MATRIX_HEIGHT][MATRIX_WIDTH],
    CRGB color,
    bool clearBuffer = true,
    bool showBuffer = true
)
{
    if (clearBuffer) {
        FastLED.clear();
    }

    for (uint8_t y = 0; y < MATRIX_HEIGHT; y++) {
        for (uint8_t x = 0; x < MATRIX_WIDTH; x++) {

            if (matrix[y][x]) {
                setPixel(x, y, color);
            }

        }
    }

    if (showBuffer) {
        FastLED.show();
    }
}

void clearDisplay()
{
    FastLED.clear();
    FastLED.show();
}

void blinkMatrix(
    bool matrix[MATRIX_HEIGHT][MATRIX_WIDTH],
    CRGB color,
    uint32_t interval)
{
    static bool visible = false; // tracks if leds are on or off
    static uint32_t lastChange = 0;

    if (millis() - lastChange >= interval)
    {
        lastChange = millis();
        visible = !visible;

        if (visible) // turn on or off leds based of their previous state
            drawMatrix(matrix, color, true, true);
        else
            clearDisplay();
    }
}