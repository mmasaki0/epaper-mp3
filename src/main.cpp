#include "Arduino.h"
#include "SD.h"
#include "SPI.h"

#include <AudioTools.h>
#include <AudioTools/Concurrency/RTOS.h>


#include "main.h"
#include "display.h"

uint8_t buttonOnePin = 34;
uint8_t buttonTwoPin = 39;
uint8_t rotaryAPin = 26;
uint8_t rotaryBPin = 25;

static TaskHandle_t taskHandleInput = NULL;

menuNode root = menuNode("root");
menuNode* menuNodeCurrent = &root;
menuNode* menuNodeFocused;

void taskInput(void* param) {
	size_t buttonOneTick = 0;
	int buttonOneCurr;
	int buttonOnePrev;

	size_t buttonTwoTick = 0;
	int buttonTwoCurr;
	int buttonTwoPrev;

	size_t rotaryTick = 0;
	int rotaryAPrev;
	int rotaryACurr;
	int rotaryBCurr;

    size_t displaySendTick = 0;

	int debounceDelay = 50;
    int displaySendDelay = 500;

	while(true) {
		//button 1
		if(xTaskGetTickCount() >= buttonOneTick + debounceDelay) {
			buttonOneCurr = digitalRead(buttonOnePin);
			if(!buttonOneCurr && (buttonOneCurr != buttonOnePrev)) {
				//button 1 pressed
				Serial.println("button 1 pressed");
				buttonOneTick = xTaskGetTickCount();
				
			}
			buttonOnePrev = buttonOneCurr;
		}

		//button 2
		if(xTaskGetTickCount() >= buttonTwoTick + debounceDelay) {
			buttonTwoCurr = digitalRead(buttonTwoPin);
			if(!buttonTwoCurr && (buttonTwoCurr != buttonTwoPrev)) {
				//button 1 pressed
				Serial.println("button 2 pressed");
				buttonTwoTick = xTaskGetTickCount();
				
			}
			buttonTwoPrev = buttonTwoCurr;
		}

		//rotary encoder
		if(xTaskGetTickCount() >= rotaryTick + debounceDelay) {
			rotaryACurr = digitalRead(rotaryAPin);
			rotaryBCurr = digitalRead(rotaryBPin);

			if(!rotaryACurr && (rotaryACurr != rotaryAPrev)) {
				if(rotaryBCurr) {
				    Serial.println("rotary cw");
                    if(menuNodeFocused->next != nullptr) {
                        menuNodeFocused = menuNodeFocused->next;
                        rotaryTick = xTaskGetTickCount();
                    }
				} else if(!rotaryBCurr) {
                    Serial.println("rotary ccw");
                    if(menuNodeFocused->previous != nullptr) {
                        menuNodeFocused = menuNodeFocused->previous;
                        rotaryTick = xTaskGetTickCount();
                    }
				    
				}
				
			}

			rotaryAPrev = rotaryACurr;
		}

        if(xTaskGetTickCount() >= displaySendTick + displaySendDelay && rotaryTick > displaySendTick) {
            char msg[16] = "MENU:PARTIAL";
            xQueueSend(queueDisplay, msg, 0);
            displaySendTick = xTaskGetTickCount();
        }

		vTaskDelay(pdMS_TO_TICKS(1));
	}
	vTaskDelete(NULL);
}

void setup() {
    Serial.begin(115200);
    SPI.begin(5, 21, 19, 4);

    //display 
    setupDisplay();


    //inputs
    pinMode(buttonOnePin, INPUT);
	pinMode(buttonTwoPin, INPUT);
	pinMode(rotaryAPin, INPUT_PULLUP);
	pinMode(rotaryBPin, INPUT_PULLUP);
    xTaskCreatePinnedToCore(taskInput, "taskInput", 1024*3, NULL, 12, &taskHandleInput, 0);

    root.addChild("artists");
    root.addChild("albums");
    root.addChild("songs");
    root.addChild("playlists");
    root.addChild("settings");

    menuNodeFocused = root.child;

    char msg[16] = "MENU:FULL";
    xQueueSend(queueDisplay, msg, 0);
}

void loop() {
    
}

