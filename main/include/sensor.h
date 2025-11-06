#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "rom/ets_sys.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "globals.h"

#define DS18B20_PIN 2 // Change this to your GPIO pin
extern float current_temp;
extern float last_temp;

//static const char *TAG = "DS18B20";

extern void ds18b20_init(void);

int ds18b20_reset(void);

void ds18b20_write(uint8_t data);

uint8_t ds18b20_read(void);

float ds18b20_get_temp(void);

void sensor_read(void *pvParameter);

