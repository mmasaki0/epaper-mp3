#include "SD.h"

#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"
#include "AudioTools/Communication/A2DPStream.h"
#include "AudioTools/CoreAudio/ResampleStream.h"
#include "esp_avrc_api.h"



File playingFile;

Pipeline pipeline;
const int bufferProcessedSize = 1024 * 16;
BufferRTOS<uint8_t> bufferProcessed(0);
QueueStream<uint8_t> streamProcessed(bufferProcessed);

MP3DecoderHelix helix;
EncodedAudioStream decoder(&helix);
ResampleStream resampler;
VolumeStream volume;
BluetoothA2DPSource a2dp_source;
StreamCopy copySongToPipeline(pipeline, playingFile, 1024*6);

static TaskHandle_t taskHandleAudio = NULL;
static TaskHandle_t taskHandleAudioControl = NULL;

bool playing = false;

SemaphoreHandle_t mutexPlayingFile;

int32_t a2dpAudioCallback(uint8_t* data, int32_t size) {
    if(streamProcessed.available() == 0) {
        // return nothing to prevent blocking
        memset(data, 0, size);
        return size;
    }

    int32_t result = streamProcessed.readBytes((uint8_t*)data, size);
    if(result < size) {
        memset(data + result, 0, size-result);
    }

    // do not put delay here
    return(size);
}

void setupPipeline() {
    auto rcfg = resampler.defaultConfig();
    rcfg.to_sample_rate = 44100;
    resampler.begin(rcfg);

    // resize for psram?
    bufferProcessed.resize(bufferProcessedSize);
    streamProcessed.begin();

    pipeline.add(decoder);
    pipeline.add(resampler);
    pipeline.add(volume);
    pipeline.setOutput(streamProcessed);
    pipeline.begin();
}

void setupA2DP() {
    // a2dp_source.set_auto_reconnect(true);
    a2dp_source.set_volume(64);
    a2dp_source.set_data_callback(a2dpAudioCallback);
    // a2dp_source.set_avrc_passthru_command_callback(avrcCallback);
        
    // a2dp_source.start("hachiware - Find My");
    a2dp_source.start("SRS-X11");

    while(!a2dp_source.is_connected()) {
        Serial.print(".");
        delay(1000);
    }
}

// takes new path, reopen if mutex is available
void changePlayingFile(const std::string& path) {
    if(xSemaphoreTake(mutexPlayingFile, portMAX_DELAY) == pdTRUE) {
        if(SD.exists(path.c_str())) {
            playingFile.close();

            // NEED TO SET VOLUME TO 0 then back to 1 after because garbage leaks through 
            volume.setVolume(0);
            pipeline.end();
            bufferProcessed.reset();
            


            setupPipeline();
            playingFile = SD.open(path.c_str());
            xSemaphoreGive(mutexPlayingFile);
            volume.setVolume(1);
        } else {
            Serial.println("path not found");
        }
    }
    
}

void seekPlayingFile(const uint32_t pos) {
    if(xSemaphoreTake(mutexPlayingFile, portMAX_DELAY) == pdTRUE) {
        playingFile.seek(pos);

        xSemaphoreGive(mutexPlayingFile);
    }
}

uint32_t getPlayingFilePosition() {
    if(xSemaphoreTake(mutexPlayingFile, portMAX_DELAY) == pdTRUE) {
        uint32_t position = playingFile.position();
        xSemaphoreGive(mutexPlayingFile);
        return position;
    }
    return 0;
}


IRAM_ATTR void taskAudio(void *param) {
    while(1) {
        if(playing) {
            if(xSemaphoreTake(mutexPlayingFile, portMAX_DELAY) == pdTRUE) {
                copySongToPipeline.copy();
                
                xSemaphoreGive(mutexPlayingFile);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
    vTaskDelete(NULL);
}

void setupPlayer() {
    mutexPlayingFile = xSemaphoreCreateMutex();

    xTaskCreatePinnedToCore(taskAudio, "taskAudio", 1024*8, NULL, 15, &taskHandleAudio, 1);
   
    setupPipeline();
    setupA2DP();
}


