#ifndef SPIFFS_HANDLER_H  // Include guard
#define SPIFFS_HANDLER_H


#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "esp_spiffs.h"
#include "esp_http_server.h"

#define SPIFFS_TIMEOUT_MS 5000  // Set a timeout of 5 seconds
#define SPIFFS_CHECK_INTERVAL_MS 500  // Check every 500ms

// Declare the embedded file
extern const uint8_t html_txt_start[] asm("_binary_index_html_start");
extern const uint8_t html_txt_end[] asm("_binary_index_html_end");
extern const char *text_filename ;


//static const char *TAG = "SPIFFS";
#define SPIFFS_BASE_PATH "/spiffs"
void display_working_directory(void) ;
void save_embedded_file_to_spiffs(const char *spiffs_filename);
void remove_spiffs_file(const char *spiffs_filename);
void init_file_values(void);

esp_err_t handle_root(httpd_req_t *req);
esp_err_t wait_for_spiffs_mount(void);
esp_err_t write_to_spiff(void);

esp_err_t init_spiffs(void);

#endif
