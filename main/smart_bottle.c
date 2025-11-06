#include <stdio.h>
#include "nvs_flash.h"        // For `nvs_flash_init()`
#include "esp_err.h"          // For `ESP_ERROR_CHECK()`
#include "esp_netif.h"        // For `esp_netif_init()`
#include "esp_event.h"        // For `esp_event_loop_create_default()`
#include "freertos/FreeRTOS.h" // For FreeRTOS functions like `xTaskCreate`
#include "freertos/task.h"    // For `xTaskCreate`

#include "captive_portal.h"
#include "sensor.h"
#include "temp_control.h"

void app_main(void)
{
     
     ESP_ERROR_CHECK(nvs_flash_init());
     ESP_ERROR_CHECK(esp_netif_init());
     ESP_ERROR_CHECK(esp_event_loop_create_default());
     
     // Start Sensor Read Task
     ds18b20_init();
     xTaskCreate(sensor_read, "sensor_task", 4096, NULL, 5, NULL);
     
     // Start Captive Portal Task
     captive_portal_init();
     xTaskCreate(dns_server_task, "dns_task", 8192, NULL, 5, NULL);
     
     //Start Temp Pad Task
     temp_control_init();
     xTaskCreate(toggle_temp_task, "toggle_temp_task", 8192, NULL, 5, NULL); 
     
     
}
