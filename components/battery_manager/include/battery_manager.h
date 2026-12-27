#ifndef SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
#define SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
#include <algorithm>
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/adc_types.h"
#include "soc/gpio_num.h"
#include "esp_log.h"


class battery_manager_t {
public:
  explicit battery_manager_t(gpio_num_t pin);

  void start_read_battery_task();

private:
  static constexpr int BATTERY_READ_TIMES = 16;
  static constexpr int VOLTAGE_MULTIPLIER = 2;
  static constexpr int MIN_VOLTAGE_ML = 3200;
  static constexpr int MAX_VOLTAGE_ML = 4200;

  gpio_num_t pin_;
  adc_unit_t unit_id_;
  adc_channel_t channel_;
  adc_oneshot_unit_handle_t adc_unit_handle_{};
  adc_cali_handle_t adc_cali_handle_{};

  TaskHandle_t task_handle_ = nullptr;


  void read_battery() const;

  [[nodiscard]] int get_average_raw_data() const;

  static void task_entry(void *arg);
};


#endif //SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
