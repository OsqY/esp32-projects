#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "hal/adc_types.h"
#include "hal/gpio_types.h"
#include "hal/ledc_types.h"
#include "portmacro.h"
#include <stdint.h>
#include "driver/ledc.h"
#include "soc/clk_tree_defs.h"

#define LED 5
#define PER 34

void app_main(void) {
  const char *tag = "blink";
  ESP_LOGI(tag, "Starting blink!");

  ledc_timer_config_t led_timer = {
      .speed_mode =LEDC_LOW_SPEED_MODE,
      .timer_num = LEDC_TIMER_0,
      .duty_resolution= LEDC_TIMER_10_BIT,
      .freq_hz = 1000,
      .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&led_timer);

  ledc_channel_config_t led_channel = {
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel =LEDC_CHANNEL_0,
      .timer_sel = LEDC_TIMER_0,
      .intr_type = LEDC_INTR_DISABLE,
      .gpio_num = LED,
      .duty = 0,
      .hpoint = 0
  };

  ledc_channel_config(&led_channel);

  adc_channel_t channels[2] = {ADC_CHANNEL_0, ADC_CHANNEL_3};

  adc_oneshot_unit_handle_t adc1_handle;
  adc_oneshot_unit_init_cfg_t unitConfig = {
      .unit_id = ADC_UNIT_1,
  };

  adc_oneshot_new_unit(&unitConfig, &adc1_handle);

  adc_oneshot_chan_cfg_t config = {
      .bitwidth = ADC_BITWIDTH_DEFAULT,
      .atten = ADC_ATTEN_DB_12,
  };

  adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config);

  adc_cali_handle_t cali_handle;
  adc_cali_line_fitting_config_t cali_cfg = {.unit_id = ADC_UNIT_1,
                                             .atten = ADC_ATTEN_DB_12,
                                             .bitwidth = ADC_BITWIDTH_DEFAULT};
  adc_cali_create_scheme_line_fitting(&cali_cfg, &cali_handle);

  const uint32_t hi = 1, lo = 0;
  const TickType_t duration = 1000 / portTICK_PERIOD_MS;

  while (1) {
    int raw_data, mv;

    adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &raw_data);
    uint32_t duty = (raw_data * 1023) / 4095;
    adc_cali_raw_to_voltage(cali_handle, raw_data, &mv);

    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

    ESP_LOGI("ADC", "RAW: %d | voltage: %d mV", raw_data, mv);
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
