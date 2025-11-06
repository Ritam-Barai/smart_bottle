#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_vfs_dev.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "ibt.h"
#include "globals.h"
#include "web_socket.h"
#include "sensor.h"
#include "temp_control.h"

bool temp_enable = false;
bool range_error = false;
float temp_diff = 0.0;
float prev_target = 0.0;
float span = 0.0;
uint32_t curr_temp_bits = 0;
uint32_t tar_temp_bits = 0;
int32_t tolerance_bits = 0;
uint32_t temp_div = 0;
float temp_min = -127.0;
float temp_max = 127.0;
int64_t start_time;
int64_t end_time;
int64_t time_diff;
int32_t prev_error_bits = 0;
int32_t temp_error_bits = 0.0;
float temp_error_int = 0.0;
float temp_error_diff = 0.0;
float kp = 1 ;
float ki = 0.0005 ;
float kd = 2;



static const char *TAG = "TEMP_CONTROL";



void toggle_power(bool state){
   temp_enable = toggle_pwm(state);
   fan_op(temp_enable);
   if(!temp_enable) vTaskDelay(pdMS_TO_TICKS(2000));
}

void calculate_mode(){
    if(temp_enable){
        temp_error_bits = tar_temp_bits - curr_temp_bits;
        if(temp_error_bits == prev_error_bits) return;
        time_diff = (end_time - start_time) /1000;
        temp_error_int += temp_error_bits  * time_diff/1000;
        temp_error_diff = (temp_error_bits  - prev_error_bits) * 1000/time_diff;
        start_time = end_time;
        
        //dutyCycle Eqn:
        dutyCycle = (uint32_t)(fabs(kp*temp_error_bits  + kd*temp_error_diff + ki*temp_error_int));
        dutyCycle = (dutyCycle > 1023)? 1023 : dutyCycle;
        ESP_LOGW(TAG, "xp = %ld, xd = %.1f, xi = %.1f, dt = %lld, duty =%ld : ",temp_error_bits , temp_error_diff, temp_error_int, time_diff,dutyCycle);
        if(temp_error_bits > (tolerance_bits/2)) heating_op(true,dutyCycle); //tolerance_bits
        else if(temp_error_bits < -(tolerance_bits/2)) cooling_op(true,dutyCycle);
        else{
          heating_op(false,0.0);
          cooling_op(false,0.0);
          //fan_op(false);
          ESP_LOGW(TAG, "Maintaining Temperature!");
        }
        prev_error_bits = temp_error_bits;
    }
}

void setup_pid(){
    if(prev_target != target_temp || range_error){
        ESP_LOGI(TAG, "PID Setting Up");
        span = fabs(target_temp - current_temp) + 2 * tolerance;
        temp_div = span/TEMP_RES;
        if((target_temp - current_temp) > 0){
            temp_min = current_temp - tolerance;
            temp_max = target_temp + tolerance;
            curr_temp_bits = (current_temp - temp_min)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div;
            tar_temp_bits = (target_temp - temp_min)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div;
            
            
        }else{
            temp_max = current_temp + tolerance;
            temp_min = target_temp - tolerance;
            curr_temp_bits =(uint32_t)((current_temp - temp_min)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div);
            tar_temp_bits = (uint32_t)(target_temp - temp_min)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div;
            
        }
        tolerance_bits = (int32_t)(tolerance)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div;
        prev_error_bits =(int32_t)(tar_temp_bits - curr_temp_bits);
        temp_error_int = prev_error_bits;
        start_time = esp_timer_get_time();
        prev_target = target_temp;
        ESP_LOGI(TAG, "Span: %.1f, Current: %lu, Target: %lu, Diff : %ld, (Min,Max):(%.1f,%.1f) ", span,curr_temp_bits, tar_temp_bits,prev_error_bits, temp_max, temp_min);
        dutyCycle = prev_error_bits;
    }
    
}


void toggle_temp_task(void *pvParameter) {
    
    prev_target = current_temp;
    ESP_LOGI(TAG,"Current: %.1f, Target: %.1f, Prev : %.1f,", current_temp, target_temp,prev_target);
    
    while (1) {
        setup_pid();
        curr_temp_bits = (current_temp - temp_min)/TEMP_RES * (TEMP_MAXBITS-TEMP_MINBITS+1)/temp_div;
        if(curr_temp_bits > 1023 ){
            range_error = true;
            ESP_LOGE(TAG, "Range out of Bounds(%lu). Recalculating...",curr_temp_bits); 
            continue;
        }else range_error = false;
        
        end_time = esp_timer_get_time();
        
        toggle_power(switchState);
        calculate_mode();
        vTaskDelay(pdMS_TO_TICKS(500));
        
    }
    
}

void temp_control_init(){
    setup_init();
    toggle_power(false);
    calculate_mode();
}

