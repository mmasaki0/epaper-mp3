#include "Arduino.h"
#include "SD.h"
#include "SPI.h"

#include "main.h"

void setup() {
    Serial.begin(115200);

    menuNode root = menuNode("root");
    root.addChild("settings");

    Serial.println(root.title.c_str());
    Serial.println(root.children[0]->title.c_str());
}

void loop() {

}

