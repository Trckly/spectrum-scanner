#include <algorithm>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_task_wdt.h>
#include <esp_system.h>
#include <esp_adc/adc_oneshot.h>
#include "driver/gpio.h"

static void print_uptime(void *pvParameters) {
  esp_err_t error = esp_task_wdt_add(nullptr);
  ESP_ERROR_CHECK_WITHOUT_ABORT(error);

  TickType_t last_wake_time;
  constexpr TickType_t frequency = pdMS_TO_TICKS(1000);
  BaseType_t was_delayed;

  last_wake_time = xTaskGetTickCount();
  for (;;) {
    esp_task_wdt_reset();

    int64_t time_elapsed = esp_timer_get_time();
    ESP_LOGI("main", "Uptime: %" PRId64 "s", time_elapsed / 1000000);
    was_delayed = xTaskDelayUntil(&last_wake_time, frequency);
    if (was_delayed == pdFALSE) {
      ESP_LOGW("main", "Print uptime missed deadline!");
    }
  }
}

static void blink_led(void *pvParameters) {
  constexpr gpio_num_t pin = GPIO_NUM_27;
  constexpr gpio_config_t cfg = {
    .pin_bit_mask = 1ULL << pin,
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };
  const esp_err_t gcfg_ret = gpio_config(&cfg);
  ESP_ERROR_CHECK(gcfg_ret);

  uint32_t led_level = 0;

  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    led_level = led_level == 0 ? 1 : 0;

    gpio_set_level(pin, led_level);
    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(500));
  }
}

static void read_battery(void *pvParameters) {
  constexpr gpio_num_t pin = GPIO_NUM_34;

  adc_unit_t unit_id;
  adc_channel_t channel;
  ESP_ERROR_CHECK(adc_oneshot_io_to_channel(pin, &unit_id, &channel));

  const adc_oneshot_unit_init_cfg_t adc_os_init_cfg = {
    .unit_id = unit_id,
    .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
    .ulp_mode = ADC_ULP_MODE_DISABLE
  };

  adc_oneshot_unit_handle_t adc_unit_handle;
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_os_init_cfg, &adc_unit_handle));

  constexpr adc_oneshot_chan_cfg_t chan_cfg = {
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_DEFAULT
  };
  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_unit_handle, channel, &chan_cfg));

  const adc_cali_line_fitting_config_t cali_cfg = {
    .unit_id = unit_id,
    .atten = chan_cfg.atten,
    .bitwidth = chan_cfg.bitwidth,
    .default_vref = 0
  };
  adc_cali_handle_t cali_handle;
  ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&cali_cfg, &cali_handle));

  int raw_data;
  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    int raw_data_sum = 0;
    constexpr int BATTERY_READ_TIMES = 16;

    for (int i = 0; i < BATTERY_READ_TIMES; ++i) {
      ESP_ERROR_CHECK_WITHOUT_ABORT(adc_oneshot_read(adc_unit_handle, channel, &raw_data));
      raw_data_sum += raw_data;
    }
    raw_data = raw_data_sum / BATTERY_READ_TIMES;

    int voltage_divided_ml;
    ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cali_handle, raw_data, &voltage_divided_ml));

    constexpr int VOLTAGE_MULTIPLIER = 2;

    float voltage = static_cast<float>(voltage_divided_ml) * VOLTAGE_MULTIPLIER / 1000;
    voltage = std::clamp(voltage, 3.2f, 4.2f);
    ESP_LOGI("main", "Battery voltage: %.2fV", voltage);

    constexpr int MIN_VOLTAGE_ML = 3200;
    constexpr int MAX_VOLTAGE_ML = 4200;
    int percentage = static_cast<int>(static_cast<float>(voltage_divided_ml * VOLTAGE_MULTIPLIER - MIN_VOLTAGE_ML) /
                                      static_cast<float>(
                                        MAX_VOLTAGE_ML - MIN_VOLTAGE_ML) * 100);
    ESP_LOGI("main", "Battery percentage: %i%%", percentage);

    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(5000));
  }
}

extern "C" void app_main(void) {
  const esp_reset_reason_t reset_reason = esp_reset_reason();
  if (reset_reason != ESP_RST_POWERON) {
    ESP_LOGW("main", "Reset reason: %i", reset_reason);
  }

  ESP_LOGI("main", "Starting Spectrum Scanner...");

  TaskHandle_t uptime_handle = nullptr;
  BaseType_t uptime_task_return = xTaskCreate(print_uptime, "print_uptime", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                              &uptime_handle);
  if (uptime_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create print uptime task");
  }

  TaskHandle_t blinker_handle = nullptr;
  BaseType_t blinker_task_return = xTaskCreate(blink_led, "blink_led", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                               &blinker_handle);
  if (blinker_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create blink led task");
  }

  TaskHandle_t read_battery_handle = nullptr;
  BaseType_t battery_task_return = xTaskCreate(read_battery, "battery_handle", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                               &read_battery_handle);
  if (battery_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create battery read task");
  }
}
