#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "unifont_latincjk.h"

#include "main.h"
#include "bitmaps.h"

GxEPD2_BW<GxEPD2_370_GDEY037T03, GxEPD2_370_GDEY037T03::HEIGHT> display(GxEPD2_370_GDEY037T03(32, 33, 27, 37));
U8G2_FOR_ADAFRUIT_GFX u8g2;

uint16_t colorFront = GxEPD_BLACK;
uint16_t colorBack = GxEPD_WHITE;

int refreshLimit = 20;
int refreshTime = 5000;

static TaskHandle_t taskHandleDisplay = NULL;
QueueHandle_t queueDisplay;

void taskDisplay(void *param) {
    uint8_t refreshCounter = 0;
    TickType_t refreshTick = 0;

    while(1) {
        char msg[16];
        if(xQueueReceive(queueDisplay, (void*)&msg, 0) == pdTRUE) {
            
            // menu full screen
            if(strncmp(msg, "MENU:FULL", 9) == 0) {
                // Serial.println(menuNodeCurrent->title.size());
                display.setFullWindow();
                display.firstPage();
                do {
                    display.fillScreen(colorBack);

                    for(int i = 0; i < menuVisibleNodes.size(); i++) {
                        menuNode* current = menuVisibleNodes.at(i);
                        u8g2.drawUTF8(16, 32+ i*24, current->title.data());
                        if(i == menuFocusedIndex) {
                            u8g2.drawUTF8(0, 32+i*24, ">");
                        }
                    }          
                } while(display.nextPage());

                refreshCounter = 0;
                refreshTick = xTaskGetTickCount();
            } else if(strncmp(msg, "MENU:PARTIAL", 13) == 0) {
                // Serial.println(menuNodeCurrent->title.size());
                display.setPartialWindow(0, 0, display.width(), display.height());
                display.firstPage();
                do {
                    display.fillScreen(colorBack);

                    for(int i = 0; i < menuVisibleNodes.size(); i++) {
                        menuNode* current = menuVisibleNodes.at(i);
                        u8g2.drawUTF8(16, 32+ i*24, current->title.data());
                        if(i == menuFocusedIndex) {
                            u8g2.drawUTF8(0, 32+i*24, ">");
                        }
                    }
                    
                } while(display.nextPage());

                refreshCounter++;
                refreshTick = xTaskGetTickCount();
            } else if(strncmp(msg, "CONTROL:FULL", 13) == 0) {
                display.setFullWindow();
                display.firstPage();
                do {
                    display.fillScreen(colorBack);
                    display.drawXBitmap(40, 300, bitmap::control, 160, 64, colorFront);     
                    display.drawRect(controlFocusedPosition[controlFocusedIndex][0], controlFocusedPosition[controlFocusedIndex][1], 32, 32, colorFront);
                } while(display.nextPage());

                refreshCounter = 0;
                refreshTick = xTaskGetTickCount();
            } else if(strncmp(msg, "CONTROL:PARTIAL", 16) == 0) {
                display.setPartialWindow(0, 0, display.width(), display.height());
                display.firstPage();
                do {
                    display.fillScreen(colorBack);
                    display.drawXBitmap(40, 300, bitmap::control, 160, 64, colorFront);     
                    display.drawRect(controlFocusedPosition[controlFocusedIndex][0], controlFocusedPosition[controlFocusedIndex][1], 32, 32, colorFront);
                } while(display.nextPage());

                refreshCounter++;
                refreshTick = xTaskGetTickCount();
            }
        } else {
            if(refreshCounter >= refreshLimit && xTaskGetTickCount() > refreshTick + refreshTime) {
                display.setFullWindow();
                display.refresh();
                
                refreshCounter = 0;
                refreshTick = xTaskGetTickCount();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
    vTaskDelete(NULL);
}

void setupDisplay() {
    queueDisplay = xQueueCreate(4, 16);
    xTaskCreatePinnedToCore(taskDisplay, "taskDisplay", 1024*3, NULL, 1, &taskHandleDisplay, 1);
    

    display.init(115200);
    display.setRotation(2);
    u8g2.begin(display); 
    u8g2.setFont(unifont_latincjk);
    u8g2.setFontMode(1);
    u8g2.setForegroundColor(colorFront);
    display.setTextWrap(false);

    display.firstPage();
    do {
        display.fillScreen(colorBack);
    } while(display.nextPage());
    
}

