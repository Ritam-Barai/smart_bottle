#ifndef IBT_H  // Include guard
#define IBT_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_vfs_dev.h"
#include "esp_system.h"
#include "esp_log.h"
#include "globals.h"

#define RPWM GPIO_NUM_18  // Forward PWM
#define LPWM GPIO_NUM_19  // Reverse PWM
//#define R_EN GPIO_NUM_13  // Forward Enable
//#define L_EN GPIO_NUM_23  // Backward Enable
#define PWM_EN GPIO_NUM_23  // Backward Enable + Forward Enable
//#define DUTY_CYCLE 100.0
#define RELAY_FAN GPIO_NUM_26  // DPDT Relay Coil FAN

// LEDC configuration
#define LEDC_TIMER          LEDC_TIMER_0
#define LEDC_MODE           LEDC_LOW_SPEED_MODE
#define LEDC_DUTY_RES       LEDC_TIMER_10_BIT  // 10-bit resolution, 0-1023
#define LEDC_FREQUENCY      16000              // 10 kHz PWM
#define LEDC_CHANNEL_RPWM   LEDC_CHANNEL_0
#define LEDC_CHANNEL_LPWM   LEDC_CHANNEL_1



//static const char *TAG = "DPDT_CONTROL";

extern void heating_op(bool status,float duty_cycle);
extern void cooling_op(bool status,float duty_cycle);
extern void fan_op(bool status);
extern void setup_init(void);
extern bool toggle_pwm(bool switchState);
//extern void user_input_task(void *pvParameter);
void pwm_init(void);
extern void dir_control(float duty_cycle , bool forward );


extern uint32_t dutyCycle;


#endif
