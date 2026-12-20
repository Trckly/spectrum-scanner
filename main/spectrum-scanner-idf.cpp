#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_timer.h>

void vTaskPrintUptime(void)
{
    TickType_t last_wake_time;
    const TickType_t frequency = pdMS_TO_TICKS(1000);
    BaseType_t was_delayed;

    last_wake_time = xTaskGetTickCount();
    for (;;)
    {
        int64_t time_elapsed = esp_timer_get_time();
        ESP_LOGI("Uptime", "%lli", time_elapsed / 1000000);

        was_delayed = xTaskDelayUntil(&last_wake_time, frequency);
        if (was_delayed == pdFALSE)
        {
            ESP_LOGW("Print Uptime", "Task was delayed!");
        }
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI("Spectrum Scanner", "Starting Spectrum Scanner...");
    vTaskPrintUptime();
}
