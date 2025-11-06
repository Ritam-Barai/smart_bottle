#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>
#include "dirent.h"
#include <sys/stat.h>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "esp_spiffs.h"
#include "spiffs_handler.h"
#include "esp_http_server.h"

static const char *TAG = "SPIFFS";
//static FILE *files = NULL; // Global file pointer
const char *text_filename = "index.html";

typedef struct {
    FILE *file_ptr;        // File pointer
    const char *filename; // File name (adjust size as needed)
    const uint8_t *file_start; // Start of file (for tracking purposes)
    const uint8_t *file_end;   // End of file (size tracking)
} FileMeta;

static FileMeta file;

void init_file_values(){
    file.file_start = html_txt_start;
    file.file_end = html_txt_end;
    file.file_ptr = NULL;
    file.filename = text_filename;
    //strcpy(file.filename,text_filename);
}
    



esp_err_t wait_for_spiffs_mount() {
    int elapsed_time = 0;
    while (!esp_spiffs_mounted(NULL)) {
        ESP_LOGW(TAG, "Waiting for SPIFFS to mount... (%d ms)", elapsed_time);
        vTaskDelay(pdMS_TO_TICKS(SPIFFS_CHECK_INTERVAL_MS));
        elapsed_time += SPIFFS_CHECK_INTERVAL_MS;
        if (elapsed_time >= SPIFFS_TIMEOUT_MS) {
            ESP_LOGE(TAG, "SPIFFS mount failed! Exiting...");
            return ESP_FAIL;
        }
    }
    ESP_LOGI(TAG, "SPIFFS mounted successfully!");
    return ESP_OK;
}

void save_embedded_file_to_spiffs(const char *spiffs_filename) {
    char spiffs_path[64];
    snprintf(spiffs_path, sizeof(spiffs_path), "/spiffs/%s", spiffs_filename);
    FILE *tmp_file = fopen("/spiffs/tmp.html", "w");
            if (!tmp_file) {
                ESP_LOGE(TAG, "Failed to create SPIFFS file: %s", "/spiffs/tmp.html");
            }
    size_t file_size = file.file_end - file.file_start;
    fwrite(file.file_start, 1, file_size, tmp_file);
    fclose(tmp_file);
    
    struct stat st;
    if (stat(spiffs_path, &st) == 0) {
    
        if(st.st_size != file_size){
        unlink(spiffs_path);       
        }else{
            ESP_LOGE(TAG, "Identical file found as %s",spiffs_path);
            remove_spiffs_file("tmp.html");
            return;
        }
    }
    ESP_LOGI(TAG, "Renaming file to %s",spiffs_path);
    if (rename("/spiffs/tmp.html", spiffs_path) != 0) {
        ESP_LOGE(TAG, "Rename failed");
    }
    ESP_LOGI(TAG, "Embedded file saved to SPIFFS: %s", spiffs_path);
    remove_spiffs_file("tmp.html");
   
}

void remove_spiffs_file(const char *spiffs_filename) {
    char spiffs_path[64];
    snprintf(spiffs_path, sizeof(spiffs_path), "/spiffs/%s", spiffs_filename);
    struct stat st;
    if (stat(spiffs_path, &st) == 0) {
        unlink(spiffs_path);       
        }else{
            ESP_LOGE(TAG, "Removal failed:%s doesn't exist",spiffs_filename);
        
        }
}


esp_err_t init_spiffs() {

    init_file_values();
    ESP_LOGI(TAG, "Initializing SPIFFS");
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 3,
        .format_if_mount_failed = true
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPIFFS");
        esp_spiffs_format(conf.partition_label);
        ESP_ERROR_CHECK(esp_vfs_spiffs_register(&conf));
        return ret;
    }
    if (wait_for_spiffs_mount() != ESP_OK) return ESP_FAIL;
    save_embedded_file_to_spiffs("index.html");

    size_t total = 0, used = 0;
    ret = esp_spiffs_info(conf.partition_label, &total, &used);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Total space: %d bytes, Used space: %d bytes", total, used);
    } else {
        ESP_LOGE(TAG, "Failed to get SPIFFS partition info");
    }

    DIR *dir = opendir("/spiffs");
    if (dir) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            ESP_LOGI(TAG, "Found file: %s", ent->d_name);
        }
        closedir(dir);
    } else {
        ESP_LOGE(TAG, "Failed to open SPIFFS directory!");
    }
    
    char file_path[64];
    snprintf(file_path, sizeof(file_path), "/spiffs/%s", file.filename);
    file.file_ptr = fopen(file_path, "r");
    if (!file.file_ptr) {
        ESP_LOGE(TAG, "Failed to open %s", file_path);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "SPIFFS initialized successfully");
    return ESP_OK;
}

esp_err_t handle_root(httpd_req_t *req) {
    char file_path[64];
    snprintf(file_path, sizeof(file_path), "/spiffs/%s", file.filename);
    file.file_ptr = fopen(file_path, "r");
    if (!file.file_ptr) {
        ESP_LOGE(TAG, "File not opened or SPIFFS not mounted");
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }
    char buffer[1024];
    size_t bytes_read;
    httpd_resp_set_type(req, "text/html");
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file.file_ptr)) > 0) {
        httpd_resp_send_chunk(req, buffer, bytes_read);
    }
    httpd_resp_send_chunk(req, NULL, 0);
    fclose(file.file_ptr);
    //file.file_ptr = NULL;
    ESP_LOGE(TAG, "Page Hosted!");
    return ESP_OK;
}

esp_err_t write_to_spiff() {
    char file_path[64];
    snprintf(file_path, sizeof(file_path), "/spiffs/%s", file.filename);
    ESP_LOGI(TAG, "Opening file");
    FILE* f = fopen(file_path, "w");
    if (!f) {
        ESP_LOGE(TAG, "Failed to open file for writing");
        return ESP_FAIL;
    }
    fprintf(f, "Hello World!\n");
    fclose(f);
    ESP_LOGI(TAG, "File written");
    
    struct stat st;
    if (stat("/spiffs/foo.txt", &st) == 0) {
        unlink("/spiffs/foo.txt");
    }
    ESP_LOGI(TAG, "Renaming file");
    if (rename(file_path, "/spiffs/foo.txt") != 0) {
        ESP_LOGE(TAG, "Rename failed");
        return ESP_FAIL;
    }
    return ESP_OK;
}

