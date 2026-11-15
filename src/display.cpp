#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "unifont_latincjk.h"

#include "main.h"

GxEPD2_BW<GxEPD2_370_GDEY037T03, GxEPD2_370_GDEY037T03::HEIGHT> display(GxEPD2_370_GDEY037T03(32, 33, 27, 37));
U8G2_FOR_ADAFRUIT_GFX u8g2;

uint16_t colorFront = GxEPD_BLACK;
uint16_t colorBack = GxEPD_WHITE;

static TaskHandle_t taskHandleDisplay = NULL;
QueueHandle_t queueDisplay;

void taskDisplay(void *param) {
    while(1) {
        char msg[16];
        if(xQueueReceive(queueDisplay, (void*)&msg, 0) == pdTRUE) {
            
            // menu full screen
            if(strncmp(msg, "MENU:FULL", 9) == 0) {
                // Serial.println(menuNodeCurrent->title.size());
                display.firstPage();
                do {
                    display.fillScreen(colorBack);

                    menuNode* current = menuNodeCurrent->child;
                    int i = 0;
                    while(current != nullptr) {
                        u8g2.drawUTF8(10, 10+ i*16, current->title.data());
                        if(current == menuNodeFocused) {
                            u8g2.drawUTF8(0, 10+i*16, ">");
                        }
                        current = current->next;
                        i++;
                    }
                    
                } while(display.nextPage());
            } else if(strncmp(msg, "MENU:PARTIAL", 13) == 0) {
                // Serial.println(menuNodeCurrent->title.size());
                display.setPartialWindow(0, 0, display.width(), display.height());
                display.firstPage();
                do {
                    display.fillScreen(colorBack);

                    menuNode* current = menuNodeCurrent->child;
                    int i = 0;
                    while(current != nullptr) {
                        u8g2.drawUTF8(10, 10+ i*16, current->title.data());
                        if(current == menuNodeFocused) {
                            u8g2.drawUTF8(0, 10+i*16, ">");
                        }
                        current = current->next;
                        i++;
                    }
                    
                } while(display.nextPage());
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
    vTaskDelete(NULL);
}

void setupDisplay() {
    xTaskCreatePinnedToCore(taskDisplay, "taskDisplay", 1024*3, NULL, 1, &taskHandleDisplay, 1);
    queueDisplay = xQueueCreate(4, 16);

    display.init(115200);
    display.setRotation(2);
    u8g2.begin(display); 
    u8g2.setFont(unifont_latincjk);
    u8g2.setFontMode(1);
    u8g2.setForegroundColor(colorFront);
    display.setTextWrap(false);
}

