#include <WiFi.h>
#include <time.h>
#include <FastLED.h>
#include <matrices.h>

#define DIN_PIN       1
#define MATRIX_WIDTH  8
#define MATRIX_HEIGHT 8
#define NUM_LEDS      (MATRIX_WIDTH * MATRIX_HEIGHT)
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define ZIGZAG        false      // Set false if your panel is wired in straight rows instead of zigzag
#define FLIP_H        true      // Set true if the image displays mirrored left to right
#define FLIP_V        true     // Set true if the image displays upside down
#define LIGHT_COLOR   CRGB::Blue


CRGB leds[NUM_LEDS]; // buffer
uint8_t BRIGHTNESS = 0; // Brightness (0-255)


// Convert (x,y) coordinates to the corresponding index in the matrix
uint16_t coordToIndex(uint8_t x, uint8_t y) {
  if (FLIP_H) x = (MATRIX_WIDTH - 1) - x;
  if (FLIP_V) y = (MATRIX_HEIGHT - 1) - y;

  if (ZIGZAG && (y & 0x01)) {
    x = (MATRIX_WIDTH - 1) - x;
  }
  return (y * MATRIX_WIDTH) + x;
}

// Set the color of a pixel at (x,y)
void setPixel(uint8_t x, uint8_t y, CRGB color) {
  if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT) 
    return;
  leds[coordToIndex(x, y)] = color;
}

void drawMatrix(
    const bool matrix[MATRIX_HEIGHT][MATRIX_WIDTH],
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

void setup() {
  Serial.begin(115200);
  FastLED.addLeds<LED_TYPE, DIN_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  BRIGHTNESS = 10;
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear();
  FastLED.show();
  drawMatrix(error_matrix, CRGB::Red);
}

void loop() { 
    
}


/*
void setup() {
  FastLED.addLeds<WS2812B, 4, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(50);

  fill_solid(leds, NUM_LEDS, CRGB::Red);
  FastLED.show();
}

void loop() {
}
*/