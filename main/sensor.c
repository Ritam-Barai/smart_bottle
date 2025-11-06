#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "rom/ets_sys.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "globals.h"
#include "web_socket.h"

#define DS18B20_PIN 2 // Change this to your GPIO pin
float current_temp = 0.0;
float last_temp = -127.0;
float diff_sum = 0.0;

static const char *TAG = "DS18B20";


int ds18b20_reset(void)
{
    gpio_set_direction(DS18B20_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(DS18B20_PIN, 0);
    ets_delay_us(480); // Pull bus low for reset pulse

    gpio_set_direction(DS18B20_PIN, GPIO_MODE_INPUT);
    ets_delay_us(70); // Wait for presence response

    int presence = !gpio_get_level(DS18B20_PIN); // Sensor pulls it low if present
    ets_delay_us(410); // Complete the reset cycle

    return presence;
}

void ds18b20_write(uint8_t data)
{
    for (int i = 0; i < 8; i++) {
        gpio_set_direction(DS18B20_PIN, GPIO_MODE_OUTPUT);
        gpio_set_level(DS18B20_PIN, 0);
        ets_delay_us(2);

        if (data & (1 << i)) {
            gpio_set_level(DS18B20_PIN, 1);
        }
        ets_delay_us(60);
        gpio_set_level(DS18B20_PIN, 1);
        ets_delay_us(2);
    }
}

uint8_t ds18b20_read(void)
{
    uint8_t data = 0;
    for (int i = 0; i < 8; i++) {
        gpio_set_direction(DS18B20_PIN, GPIO_MODE_OUTPUT);
        gpio_set_level(DS18B20_PIN, 0);
        ets_delay_us(2);

        gpio_set_direction(DS18B20_PIN, GPIO_MODE_INPUT);
        ets_delay_us(10);
        if (gpio_get_level(DS18B20_PIN)) {
            data |= (1 << i);
        }
        ets_delay_us(50);
    }
    //printf("%d",data);
    return data;
}

float ds18b20_get_temp(void)
{
    if (!ds18b20_reset()) {
        ESP_LOGE(TAG, "DS18B20 not detected!");
        return -127.0; // Error value
    }

    ds18b20_write(0xCC); // Skip ROM
    ds18b20_write(0x44); // Convert T

    vTaskDelay(pdMS_TO_TICKS(750)); // Ensure conversion completes

    if (!ds18b20_reset()) {
        ESP_LOGE(TAG, "DS18B20 not detected!");
        return -127.0; // Error value
    }

    ds18b20_write(0xCC); // Skip ROM
    ds18b20_write(0xBE); // Read Scratchpad

    uint8_t temp_lsb = ds18b20_read();
    uint8_t temp_msb = ds18b20_read();

    int16_t raw_temp = (temp_msb << 8) | temp_lsb;
    return (float)raw_temp / 16.0;
}

void ds18b20_init(void)
{
    esp_rom_gpio_pad_select_gpio(DS18B20_PIN);
    gpio_set_direction(DS18B20_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(DS18B20_PIN, 1);
    
    while(last_temp == -127.0){
        last_temp = ds18b20_get_temp();
        
    }
}

void sensor_read(void *pvParameter)
{
    //ds18b20_init();

    while (1) {
        float temperature = ds18b20_get_temp();
        if (temperature != -127.0) {
            float temp_diff = temperature - last_temp;
            diff_sum += temp_diff;
            float abs_temp_diff = (temp_diff >=0.0)? temp_diff : -temp_diff;
            printf("%.2f,(%.2f),%.2f",abs_temp_diff,last_temp,diff_sum);
            current_temp = (abs_temp_diff <= 5.0)? temperature: last_temp;
            diff_sum = (abs_temp_diff <= 5.0)? diff_sum: 0.0;
            //current_temp =temperature;
            
            ESP_LOGI(TAG, "Temperature: %.2f°C", current_temp);
            
            if(diff_sum >=0.2 || diff_sum<=-0.2){
                esp_err_t ret = data_maintain();
                if(ret !=ESP_OK){
                ESP_LOGE(TAG, "Failed to update data.");
                }else{
                      ESP_LOGI(TAG, "Data Updated with Temperature: %.2f°C", current_temp);
                      diff_sum = 0.0;
                }
            
            }
            
            last_temp = current_temp;
        } else {
            ESP_LOGW(TAG, "Failed to read temperature.");
        }
        vTaskDelay(pdMS_TO_TICKS(300)); // 2 seconds delay
    }
}

