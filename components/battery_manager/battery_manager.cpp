#include "battery_manager.h"
#include <algorithm>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

battery_manager_t::battery_manager_t(const gpio_num_t pin) { // NOLINT(*-pro-type-member-init)
  pin_ = pin;

  ESP_ERROR_CHECK(adc_oneshot_io_to_channel(pin_, &unit_id_, &channel_));

  ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_unit_init_cfg_, &adc_unit_handle_));

  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_unit_handle_, channel_, &adc_chan_cfg_));

  ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&adc_cali_line_cfg_, &adc_cali_handle_));
}

void battery_manager_t::read_battery(void *pvParameters) const {
  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    int raw_data_average = get_average_raw_data();

    int voltage_divided_ml;
    ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc_cali_handle_, raw_data_average, &voltage_divided_ml));

    float voltage = static_cast<float>(voltage_divided_ml) * VOLTAGE_MULTIPLIER / 1000;
    voltage = std::clamp(voltage, 3.2f, 4.2f);

    int percentage = static_cast<int>(static_cast<float>(voltage_divided_ml * VOLTAGE_MULTIPLIER - MIN_VOLTAGE_ML) /
                                      static_cast<float>(
                                        MAX_VOLTAGE_ML - MIN_VOLTAGE_ML) * 100);
    ESP_LOGI("Battery Manager", "battery charge: %i%%, %.2f", percentage, voltage);

    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(5000));
  }
}

int battery_manager_t::get_average_raw_data() const {
  int raw_data;
  int raw_data_sum = 0;
  for (int i = 0; i < BATTERY_READ_TIMES; ++i) {
    ESP_ERROR_CHECK_WITHOUT_ABORT(adc_oneshot_read(adc_unit_handle_, channel_, &raw_data));
    raw_data_sum += raw_data;
  }
  raw_data = raw_data_sum / BATTERY_READ_TIMES;
  return raw_data;
}
