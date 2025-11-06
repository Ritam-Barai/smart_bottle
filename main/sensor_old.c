#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "dht.h"
#include "globals.h"

#define DHT_GPIO 2   // GPIO pin where DHT sensor is connected
#define DHT_TYPE DHT_TYPE_DHT11  // Change to DHT_TYPE_DHT22 if using DHT22
float current_temp = 0.0;

static const char *TAG = "DHT_SENSOR";

void dht_read(void *pvParameter) {
    ESP_LOGI(TAG, "Starting DHT sensor...");
    while (1) {
        int16_t temperature = 0, humidity = 0;
        esp_err_t result = dht_read_data(DHT_TYPE, DHT_GPIO, &humidity, &temperature);

        if (result == ESP_OK) {
            ESP_LOGI(TAG, "Temp: %.1f°C, Hum: %.1f%%", temperature / 10.0, humidity / 10.0);
            current_temp = temperature / 10.0;
        } else {
            ESP_LOGE(TAG, "DHT sensor reading failed!");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));  // Wait 2 seconds before next reading
    }
}




