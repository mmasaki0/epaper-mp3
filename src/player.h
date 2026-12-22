#pragma once

#include "AudioTools/Communication/A2DPStream.h"


void setupPlayer();
void changePlayingFile(const std::string &path);
extern File playingFile;
extern bool playing;
extern BluetoothA2DPSource a2dp_source;
