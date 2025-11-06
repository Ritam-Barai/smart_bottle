#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/mcpwm_prelude.h"
#include "esp_vfs_dev.h"
#include "esp_system.h"
#include "esp_log.h"
#include "ibt.h"
#include "globals.h"


uint32_t dutyCycle = 1023;

static const char *TAG = "RELAY_CONTROL";

void setup_init(){
    // Configure relay GPIOs as outputs
    //esp_rom_gpio_pad_select_gpio(R_EN);
    esp_rom_gpio_pad_select_gpio(PWM_EN);
    esp_rom_gpio_pad_select_gpio(RELAY_FAN);
    //gpio_set_direction(R_EN, GPIO_MODE_OUTPUT);
    gpio_set_direction(PWM_EN, GPIO_MODE_OUTPUT);
    
     // Set both enables LOW initially
    //gpio_set_level(R_EN, 0);
    gpio_set_level(PWM_EN, 0);
    gpio_set_direction(RELAY_FAN, GPIO_MODE_OUTPUT);
    
    
    pwm_init();
}

void dir_control(float duty_cycle, bool forward){
    //uint32_t duty_value = (duty_cycle / 100.0) * 1023; // Convert to ticks (assuming 10 kHz)

    
    if (forward) {
        
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_RPWM, duty_cycle));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_RPWM));
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_LPWM, 0));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_LPWM));
    } else {
        
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_RPWM, 0));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_RPWM));
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_LPWM, duty_cycle));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_LPWM));
    }
}



/*
void user_input_task(void *pvParameter) {
    char input;
    bool switch_stat = false;
    
    while (1) {
        
        // Read user input from the terminal
        printf("\nEnter a number input:\n '1' to TOGGLE,\n '2' to HEAT,\n '3' to COOL,\n '0' to TURN OFF\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
        scanf(" %c", &input);
        
        if (input == '1') {
            //gpio_set_level(POWER_RELAY, 1);
            //switchState = true;
            heat_on = true;
            cool_on = true;
            //ESP_LOGI(TAG, "POWER RELAY STATE:%d",gpio_get_level(POWER_RELAY));
            ESP_LOGI(TAG, "Battery Power ON");
            
        } else if (input == '0') {
            //gpio_set_level(POWER_RELAY, 0);
            //gpio_set_level(R_EN, 0);
            //gpio_set_level(L_EN, 0);
            //gpio_set_level(RELAY_FAN, 0);
            //switchState = false;
            switch_stat = toggle_pwm(false);
            if(!switch_stat) fan_op(false);
            heat_on = false;
            cool_on = false;
            //ESP_LOGI(TAG, "POWER RELAY STATE:%d",gpio_get_level(POWER_RELAY));
            //ESP_LOGI(TAG, "Battery Power OFF");
            vTaskDelay(pdMS_TO_TICKS(200)); 
            
        } else if (input == '2') {  
            //gpio_set_level(POWER_RELAY, 1);
            //switchState = true;
            //gpio_set_level(R_EN, 1);
            //gpio_set_level(PWM_EN, 1);
            //vTaskDelay(pdMS_TO_TICKS(1000));
            switch_stat = toggle_pwm(true);
            if(switch_stat) heating_op(true,dutyCycle);
            //dir_control(DUTY_CYCLE, true);
            //gpio_set_level(RELAY_FAN, 1);
            //vTaskDelay(pdMS_TO_TICKS(500));
            heat_on = true;
            cool_on = false;
            
            //ESP_LOGI(TAG, "POWER RELAY STATE:%d",gpio_get_level(POWER_RELAY));
            //ESP_LOGI(TAG, "HEAT ON");
            //vTaskDelay(pdMS_TO_TICKS(500));
      
        } else if (input == '3') {  
            //gpio_set_level(POWER_RELAY, 1);
            //switchState = true;
            //gpio_set_level(R_EN, 1);
            //gpio_set_level(L_EN, 1);
            //vTaskDelay(pdMS_TO_TICKS(1000));
            //dir_control(DUTY_CYCLE, false);
            //gpio_set_level(RELAY_FAN, 1);
            switch_stat = toggle_pwm(true);
            if(switch_stat) cooling_op(true,dutyCycle);
            heat_on = false;
            cool_on = true;
            
            //ESP_LOGI(TAG, "POWER RELAY STATE:%d",gpio_get_level(POWER_RELAY));
            //ESP_LOGI(TAG, "COOL ON");
            //vTaskDelay(pdMS_TO_TICKS(500));

        } else {
            ESP_LOGW(TAG, "Invalid Input. Use '1, 2, 3, 0'.");
        }
        
    }
}*/

bool toggle_pwm(bool switchState){
    if(switchState){
        //gpio_set_level(R_EN, 1);
        gpio_set_level(PWM_EN, 1);
        ESP_LOGW(TAG, "Temp Pad Enabled");
        return true;
    }else{
        //gpio_set_level(R_EN, 0);
        gpio_set_level(PWM_EN, 0);
        ESP_LOGW(TAG, "Temp Pad Disabled");
        return false;
    }
}


void fan_op(bool status){
    if(status){
        gpio_set_level(RELAY_FAN, 1);
        ESP_LOGW(TAG, "Fan Enabled");
    }else{
        gpio_set_level(RELAY_FAN, 0);
        ESP_LOGW(TAG, "Fan Disabled");
    }

}

void heating_op(bool status,float duty_cycle){
    if(status){
        dir_control(duty_cycle, true);
        fan_op(true);
        ESP_LOGW(TAG, "Heating Enabled");
    }else{
        dir_control(0.0, true);
        ESP_LOGW(TAG, "Heating Disabled");
    }
}

void cooling_op(bool status,float duty_cycle){
    if(status){
        dir_control(duty_cycle, false);
        fan_op(true);
        ESP_LOGW(TAG, "Cooling Enabled");
    }else{
        dir_control(0.0, false);
        ESP_LOGW(TAG, "Cooling Disabled");
    }
}

// Function to initialize PWM
void pwm_init() {
    // LEDC timer configuration
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_MODE,
        .timer_num        = LEDC_TIMER,
        .duty_resolution  = LEDC_DUTY_RES,
        .freq_hz          = LEDC_FREQUENCY,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    // RPWM channel configuration
    ledc_channel_config_t rpwm_channel = {
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL_RPWM,
        .timer_sel      = LEDC_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = RPWM,
        .duty           = 0, // Initially off
        .hpoint         = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&rpwm_channel));

    // LPWM channel configuration
    ledc_channel_config_t lpwm_channel = {
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL_LPWM,
        .timer_sel      = LEDC_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = LPWM,
        .duty           = 0, // Initially off
        .hpoint         = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&lpwm_channel));
}
