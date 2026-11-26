#include "sdkconfig.h"
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "board/lilygo/t-lora-pager.hpp"

using namespace wrapper;

static const char* TAG = "board-dev";

void task_fn_app_init(void* arg)
{
    auto& b = LilyGoLoraPager::GetInstance();
    
    b.GetLvglPort().Test();

    auto& a = b.GetAudioCodec();
    a.EnableSpeaker(true);
    a.SetSpeakerVolume(0);
    a.SetSpeakerMute(true);

    a.EnableMicrophone(true);
    a.SetMicrophoneGain(0.0f);
    a.SetMicrophoneMute(true);

    for(;;)
    {
        b.BootButtonHandler();
        b.KeyboardHandler();
        vTaskDelay(100);
    }
}

void task_fn_board_init(void* arg)
{
    auto& b = LilyGoLoraPager::GetInstance();

    b.InitBootButton();
    b.InitCoreBusAndIoExpander();
    b.InitDisplay();
    
    b.InitAudio();
    b.InitKeyboard();
    b.InitEncoder();
    b.InitSdCard();
    

    ESP_LOGI(TAG, "board init done");

    xTaskCreate(task_fn_app_init, "app_init_task", 8192, nullptr, 5, nullptr);

    vTaskDelete(nullptr);
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "app_main start");
    xTaskCreate(task_fn_board_init, "board_init_task", 8192, nullptr, 5, nullptr);
}
