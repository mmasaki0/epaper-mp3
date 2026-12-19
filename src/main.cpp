#include "Arduino.h"
#include "SD.h"
#include "SPI.h"

#include <AudioTools.h>
#include <AudioTools/Concurrency/RTOS.h>


#include "main.h"
#include "display.h"
#include "player.h"

uint8_t buttonOnePin = 34;
uint8_t buttonTwoPin = 39;
uint8_t rotaryAPin = 26;
uint8_t rotaryBPin = 25;

uint8_t SDselect = 4;

static TaskHandle_t taskHandleInput = NULL;

menuNode root = menuNode("root");
menuNode lib = menuNode("library");
menuNode* menuNodeCurrent = &root;

menuNode menuNodeTop = menuNode("↑");
menuNode menuNodeBottom = menuNode("↓");


uint8_t menuFocusedIndex = 0;
uint8_t menuNodePage = 0;
uint8_t nodesPerPage = 16;

std::vector<menuNode*> menuVisibleNodes(16);

std::vector<std::string> libraryPaths;

void setVisibleNodes() {
	menuNode* top = menuNodeCurrent->child;
	menuVisibleNodes.clear();

	Serial.print("menupage"); Serial.println(menuNodePage);

	int skipCount = 0;
	if(menuNodePage > 0) {
		skipCount = 15 + (menuNodePage - 1) * 14;
	}

	for(int i = 0; i < skipCount && top != nullptr; i++) {
		top = top->next;
	}

	if(!top) return;

	Serial.println(skipCount);

	for(int i = 0; i < 16; i++) {
		if(!top) break;
		if(i == 0 && menuNodePage > 0) {
			// add top button
			menuVisibleNodes.push_back(&menuNodeTop);
		} else if(i == 15 && top != nullptr && top->next != nullptr) {
			// add bottom button
			menuVisibleNodes.push_back(&menuNodeBottom);
		} else {
			menuVisibleNodes.push_back(top);
			top = top->next;
		}
	}
	
}

void libraryScan(const std::string path, int depth = 0, menuNode* node = &lib) {
    File dir = SD.open(path.c_str());
    File next = dir.openNextFile();
    while(next) {

        if(next.isDirectory()) {
            if(depth < 3) {
				menuNode* nextNode = new menuNode(next.name());
				node->addChild(nextNode);
				libraryScan(static_cast<std::string>(next.path()), depth + 1, nextNode);
			}
        } else {
            std::string name = next.name();
            size_t len = name.length();
            if(len >= 4) {
                std::string extension = name.substr(len - 4, 4);
                for(int i = 0; i < 4; i++) {
                    extension[i] = std::tolower(extension[i]);
                }
                if(extension == ".mp3") {
					menuNode* song = new menuNode(name.c_str());
					song->setPath(next.path());
					node->addChild(song);
					
                    // libraryPaths.push_back(next.path());
                    Serial.println(next.path());
                }
            }
        }

        next.close();
        next = dir.openNextFile();
    }
    dir.close();
}

void taskInput(void* param) {
	size_t buttonOneTick = 0;
	int buttonOneCurr;
	int buttonOnePrev = 1;

	size_t buttonTwoTick = 0;
	int buttonTwoCurr;
	int buttonTwoPrev = 1;

	size_t rotaryTick = 0;
	int rotaryAPrev = 1;
	int rotaryBPrev = 1;
	int rotaryACurr;
	int rotaryBCurr;
	int rotaryInitDirection = 0;

    size_t displaySendTick = 0;

	int debounceDelay = 50;
    int displaySendDelay = 600;

	while(true) {
		//button 1
		if(xTaskGetTickCount() >= buttonOneTick + debounceDelay) {
			buttonOneCurr = digitalRead(buttonOnePin);
			if(buttonOneCurr && (buttonOneCurr != buttonOnePrev)) {
				//button 1 pressed
				Serial.println("button 1 pressed");
				if(menuNodeCurrent->parent) {
					menuNodeCurrent = menuNodeCurrent->parent;
					menuFocusedIndex = 0;
					setVisibleNodes();
					char msg[16] = "MENU:PARTIAL";
            		xQueueSend(queueDisplay, msg, 0);
				}
				buttonOneTick = xTaskGetTickCount();
				
			}
			buttonOnePrev = buttonOneCurr;
		}

		//button 2
		if(xTaskGetTickCount() >= buttonTwoTick + debounceDelay) {
			buttonTwoCurr = digitalRead(buttonTwoPin);
			if(buttonTwoCurr && (buttonTwoCurr != buttonTwoPrev)) {
				//button 1 pressed
				Serial.println("button 2 pressed");
				if(menuVisibleNodes.at(menuFocusedIndex) == &menuNodeBottom) {
					menuNodePage++;
					menuFocusedIndex = 0;
					setVisibleNodes();
					char msg[16] = "MENU:FULL";
            		xQueueSend(queueDisplay, msg, 0);
				} else if(menuVisibleNodes.at(menuFocusedIndex) == &menuNodeTop) {
					menuNodePage--;
					menuFocusedIndex = 0;
					setVisibleNodes();
					char msg[16] = "MENU:PARTIAL";
            		xQueueSend(queueDisplay, msg, 0);
				} else if(menuVisibleNodes.at(menuFocusedIndex)->type == menuButton && menuVisibleNodes.at(menuFocusedIndex)->child){
					menuNodeCurrent = menuVisibleNodes.at(menuFocusedIndex);
					menuFocusedIndex = 0;
					setVisibleNodes();
					char msg[16] = "MENU:PARTIAL";
            		xQueueSend(queueDisplay, msg, 0);
				} else if(menuVisibleNodes.at(menuFocusedIndex)->type == menuSong) {
					Serial.print("play "); Serial.println(menuVisibleNodes.at(menuFocusedIndex)->path.data());
					if(playingFile) playingFile.close();
					playingFile = SD.open(menuVisibleNodes.at(menuFocusedIndex)->path.data());
				}

				buttonTwoTick = xTaskGetTickCount();
				
			}
			buttonTwoPrev = buttonTwoCurr;
		}

		//rotary encoder
		if(xTaskGetTickCount() >= rotaryTick + debounceDelay) {
			rotaryACurr = digitalRead(rotaryAPin);
			rotaryBCurr = digitalRead(rotaryBPin);

			// set initial rotation direction to verify later
			if(!rotaryACurr && (rotaryACurr != rotaryAPrev)) {
				if(rotaryBCurr) {
				    // Serial.println("rotary cw");
                    rotaryInitDirection = 1;
				} else if(!rotaryBCurr) {
                    // Serial.println("rotary ccw");
                    rotaryInitDirection = 0;
				    
				}
			// only rotate when rotary reaches next step
			} else if(rotaryACurr && (rotaryACurr == rotaryBCurr)) {
				if(rotaryBCurr != rotaryBPrev && rotaryInitDirection) {
				    // Serial.println("rotary cw");
                    if(menuFocusedIndex != menuVisibleNodes.size() - 1) {
                        menuFocusedIndex++;
                        rotaryTick = xTaskGetTickCount();
                    }
				} else if(rotaryACurr != rotaryAPrev && !rotaryInitDirection) {
                    // Serial.println("rotary ccw");
                    if(menuFocusedIndex != 0) {
                        menuFocusedIndex--;
                        rotaryTick = xTaskGetTickCount();
                    }
				    
				}
				
			}

			// if(!rotaryACurr && (rotaryACurr != rotaryAPrev)) {
			// 	if(rotaryBCurr) {
			// 	    // Serial.println("rotary cw");
            //         if(menuFocusedIndex != menuVisibleNodes.size() - 1) {
            //             menuFocusedIndex++;
            //             rotaryTick = xTaskGetTickCount();
            //         }
			// 	} else if(!rotaryBCurr) {
            //         // Serial.println("rotary ccw");
            //         if(menuFocusedIndex != 0) {
            //             menuFocusedIndex--;
            //             rotaryTick = xTaskGetTickCount();
            //         }
				    
			// 	}
				
			// }

			rotaryAPrev = rotaryACurr;
			rotaryBPrev = rotaryBCurr;
		}

        // only update screen if displaySendDelay amount of time passed and rotary spun since last update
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
	AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Info);
    SPI.begin(5, 21, 19, 4);

    //display 
    setupDisplay();


    //inputs
    pinMode(buttonOnePin, INPUT);
	pinMode(buttonTwoPin, INPUT);
	pinMode(rotaryAPin, INPUT_PULLUP);
	pinMode(rotaryBPin, INPUT_PULLUP);
    xTaskCreatePinnedToCore(taskInput, "taskInput", 1024*3, NULL, 12, &taskHandleInput, 0);

    root.addChild(&lib);
    root.addChild("playlists");
    root.addChild("settings");


	setVisibleNodes();

	if(!SD.begin(SDselect)) {
		Serial.println("Error during SD.");
		return;
	}

	setupPlayer();

	libraryScan("/lib");

	// playingFile = SD.open("/lib/BTS/ARIRANG/2.0.mp3", FILE_READ);

    char msg[16] = "MENU:FULL";
    xQueueSend(queueDisplay, msg, 0);
}

void loop() {
    
}

