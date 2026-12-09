#include "sdkconfig.h"

#include <atomic>

#include <driver/gpio.h>
#include <esp_log.h>
#include <esp_sleep.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "local/logger.hpp"
#include "local/freertos.hpp"
#include "board/lilygo/t-lora-pager.hpp"

using namespace wrapper;

Logger l_main("main");

void task_fn_board(void* arg)
{
    auto& b = LilyGoLoraPager::GetInstance();

    b.InitBootButton();
    b.InitCoreBusAndIoExpander();
    b.InitDisplay();

    b.InitAudio();
    b.InitKeyboard();
    b.InitEncoder();
    b.InitSdCard();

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
    }
}

Task task_board("board_init_task", task_fn_board, nullptr, 8192, 5);

extern "C" void app_main(void)
{
    task_board.Create();
}
