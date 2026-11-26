#include "sdkconfig.h"
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "board/lilygo/t-lora-pager.hpp"

using namespace wrapper;

static const char* TAG = "board-dev";

void task_fn_board_init(void* arg)
{
    auto& board = LilyGoLoraPager::GetInstance();

    board.InitCoreBusAndIoExpander();
    board.InitDisplay();
    board.InitAudio();
    board.InitKeyboard();
    board.InitEncoder();
    board.InitSdCard();
    board.InitBootButton();

    ESP_LOGI(TAG, "board init done");
    vTaskDelete(nullptr);
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "app_main start");
    xTaskCreate(task_fn_board_init, "board_init_task", 8192, nullptr, 5, nullptr);
}
