#ifndef TEMP_CONTROL_H  // Include guard
#define TEMP_CONTROL_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_vfs_dev.h"
#include "esp_system.h"
#include "esp_log.h"
#include "globals.h"
#include "web_socket.h"
#include "sensor.h"

#define TEMP_RES 0.04 //Temp resolution or the smallest temp difference captured by the sensor
#define TEMP_MINBITS 0
#define TEMP_MAXBITS 1023

#define MOD(a) ((a) >= 0.0 ? a : -a)


extern void temp_control_init(void);
extern void calculate_mode(void);
extern void setup_pid(void);
extern void toggle_temp_task(void *pvParameter);
void toggle_power(bool state);

extern bool temp_enable;
extern float temp_min;
extern float temp_max;

#endif
