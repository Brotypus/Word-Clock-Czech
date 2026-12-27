#include <WiFi.h>
#include <time.h>
#include <FastLED.h>

#include "matrices.h"
#include "display.h"
#include "secrets.h"

#define MAX_BRIGHTNESS 30
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

const uint8_t potPin = 4;

int potVal = 0;
int lastPotVal = 0;
uint8_t BRIGHTNESS = 0;

const int syncButtonPin = 2;
const int colorButtonPin = 3;

bool lastSyncButtonState = HIGH;
bool lastColorButtonState = HIGH;

uint8_t currentTheme = 0;

struct ColorTheme
{
    CRGB numberColor;
    CRGB suffixColor;
};

ColorTheme themes[] =
{
    {CRGB::Red,    CRGB::White},
    {CRGB::Purple, CRGB::Pink}
};

int lastMinute = -1;

unsigned long syncStartTime = 0;

struct tm timeinfo;

enum class State
{
    WAIT_SYNC,
    SYNCING,
    CLOCK,
    SYNC_FAILED
};

State state = State::WAIT_SYNC;
State previousState = State::SYNC_FAILED;

bool buttonPressed(uint8_t pin, bool& lastState) // indicate button state change
{
    bool currentState = digitalRead(pin);

    bool pressed =
        (currentState == LOW &&
         lastState == HIGH);

    lastState = currentState;

    return pressed;
}

void updateTime() // turn on leds based on current time
{
    int min = timeinfo.tm_min;
    int hour = timeinfo.tm_hour;

    if (hour == 0) // convert to 12h format
    {
        hour = 12;
    }
    else if (hour > 12)
    {
        hour -= 12;
    }

    int tens = min / 10; // convert mins to tens and ones
    int ones = min % 10;

    drawMatrix( // clear buffer and always add hours
        hour_matrices[hour],
        themes[currentTheme].numberColor,
        true,
        false);

    if (min >= 11 && min <= 19) // special cases for mins from 11 to 19, add to buffer
    {
        drawMatrix(
            minute_ones_matrices[min],
            themes[currentTheme].numberColor,
            false,
            false);
    }
    else // add tens to buffer
    {
        drawMatrix(
            minute_tens_matrices[tens],
            themes[currentTheme].numberColor,
            false,
            false);

        if (ones > 0 || (ones == 0 && tens == 0)) // condition that prevents showing 0 in ones (like "dvacet-nula") except 00 case
        {
            drawMatrix(
                minute_ones_matrices[ones],
                themes[currentTheme].numberColor,
                false,
                false);
        }
    }

    drawMatrix( // add "min" and "h" to buffer and turn leds on
        h_min_matrix,
        themes[currentTheme].suffixColor,
        false,
        true);
}

void waitSyncState(bool stateChanged) // orange sync" is shown after plugging in meaning waiting for sync
{
    if (stateChanged)
    {
        drawMatrix(sync_matrix, CRGB::Orange,true,true);
    }
}

void syncingState(bool stateChanged)  // sync time over wifi
{
    blinkMatrix(sync_matrix, CRGB::Orange, 500); // orange "sync" is blinking

    if (stateChanged) // executes only during first loop
    {
        syncStartTime = millis(); // counts how long connecting to wifi takes

        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }

    if (millis() - syncStartTime > 30000) // if connecting is taking over 30s, turn wifi off
    {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);

        state = State::SYNC_FAILED;
        return;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        configTzTime(
            "CET-1CEST,M3.5.0/2,M10.5.0/3",
            "pool.ntp.org"
        );

        if (getLocalTime(&timeinfo))
        {
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);

            time_t now;
            time(&now);
            localtime_r(&now, &timeinfo);

            lastMinute = -1;

            updateTime();

            state = State::CLOCK;
        }
    }
}

void syncFailedState(bool stateChanged)  // red "sync" if sync over wifi failed
{
    if (stateChanged)
    {
        drawMatrix(sync_matrix, CRGB::Red,true,true);
    }
}

void clockState(bool stateChanged) // checks if current minute is different from minute shown on clock and updates time if it is
{
    time_t now;
    time(&now);

    localtime_r(&now, &timeinfo);

    if (timeinfo.tm_min != lastMinute)
    {
        lastMinute = timeinfo.tm_min;
        updateTime();
    }
}

void setup()
{
    Serial.begin(115200);

    FastLED.addLeds<
        LED_TYPE,
        DIN_PIN,
        COLOR_ORDER
    >(leds, NUM_LEDS);

    pinMode(syncButtonPin, INPUT_PULLUP); // button setup
    pinMode(colorButtonPin, INPUT_PULLUP);

    potVal = analogRead(potPin); // read potentiometer
    lastPotVal = potVal;

    BRIGHTNESS = map( //convert value to range from 1 to MAX_BRIGHTNESS (from 1 so you cant accidentally turn leds off)
        potVal,
        1,
        4095,
        0,
        MAX_BRIGHTNESS);


    FastLED.setBrightness(BRIGHTNESS);

    FastLED.clear();
    FastLED.show();
}

void loop()
{

    // Brightness

    potVal = analogRead(potPin);

    if (abs(potVal - lastPotVal) > 40) // sets minimal potentiometer change for response
    {
        lastPotVal = potVal;

        BRIGHTNESS = map( //convert value to range from 1 to MAX_BRIGHTNESS (from 1 so you cant accidentally turn leds off)
            potVal,
            1,
            4095,
            0,
            MAX_BRIGHTNESS);

        FastLED.setBrightness(BRIGHTNESS);
        FastLED.show();
    }

    // Sync button

    if ( // start sync if button is pressed and sync is not already in progress
        state != State::SYNCING &&
        buttonPressed(syncButtonPin, lastSyncButtonState)
       )
    {
        Serial.println("SYNC BUTTON PRESSED");
        state = State::SYNCING;
    }

    // Color button

    if (buttonPressed(colorButtonPin, lastColorButtonState)) // after color button is pressed, switch to next color theme and run updatetime to apply it if clock is in CLOCK state
    {
        currentTheme++;

        if (currentTheme >= sizeof(themes) / sizeof(themes[0]))
        {
            currentTheme = 0;
        }

        if (state == State::CLOCK)
        {
            updateTime();
        }
    }

    bool stateChanged = false; // detect state changes and what previous state was to be able to execute code only during first loop in any state

    if (state != previousState) 
    {
        previousState = state;
        stateChanged = true;
    }

    switch (state) // run corresponding function based on current state
    {
        case State::WAIT_SYNC:
            waitSyncState(stateChanged);
            break;

        case State::SYNCING:
            syncingState(stateChanged);
            break;

        case State::SYNC_FAILED:
            syncFailedState(stateChanged);
            break;

        case State::CLOCK:
            clockState(stateChanged);
            break;
    }
}