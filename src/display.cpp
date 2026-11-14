#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "unifont_latincjk.h"

GxEPD2_BW<GxEPD2_370_GDEY037T03, GxEPD2_370_GDEY037T03::HEIGHT> display(GxEPD2_370_GDEY037T03(32, 33, 27, 37));
U8G2_FOR_ADAFRUIT_GFX u8g2;

uint16_t colorFront = GxEPD_BLACK;
uint16_t colorBack = GxEPD_WHITE;

void setupDisplay() {
    display.init(115200);
    display.setRotation(2);
    u8g2.begin(display);
    u8g2.setFont(unifont_latincjk);
    u8g2.setFontMode(1);
    u8g2.setForegroundColor(colorFront);
    display.setTextWrap(false);
}