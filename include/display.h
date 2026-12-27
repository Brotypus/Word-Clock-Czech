#pragma once

#include <FastLED.h>
#include <Arduino.h>

constexpr uint8_t DIN_PIN = 1;
constexpr uint8_t MATRIX_WIDTH = 8;
constexpr uint8_t MATRIX_HEIGHT = 8;
constexpr uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;

extern CRGB leds[];

void drawMatrix(
    bool matrix[MATRIX_HEIGHT][MATRIX_WIDTH],
    CRGB color,
    bool clearBuffer,
    bool showBuffer
);

void clearDisplay();

void blinkMatrix(
    bool matrix[MATRIX_HEIGHT][MATRIX_WIDTH],
    CRGB color,
    uint32_t interval
);