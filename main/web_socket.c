#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_server.h"
#include "globals.h"
#include "lwip/ip_addr.h"
#include "cJSON.h"

#define TAG "WEBSOCKET"
#define PORTAL_HTML "/spiffs/index.html"
#define MAX_CLIENTS 5

static int clients[MAX_CLIENTS] = {0};  // Store client FDs
static int client_count = 0;
float global_value = 0.0;  // Shared variable across all clients
bool switchState = false;
//float current_temp;
float target_temp;
float tolerance = 1.0; // Buffer of temp more/less than tar_temp where no heating/cooling


extern httpd_handle_t server; 
extern ip_addr_t server_ipaddr;  // Ensure this exists globally

// Function to send a message to all connected clients
void send_ws_message(const char *message) {

    if (server == NULL) {
        ESP_LOGE(TAG, "Server handle is NULL");
        return;
    }

    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));

    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    ws_pkt.payload = (uint8_t *)message;
    ws_pkt.len = strlen(message);
    ESP_LOGW(TAG, "Number of Clients: %d, Message:%s,Length:%d", client_count,ws_pkt.payload,ws_pkt.len );

    for (int i = 0; i < client_count; i++) {
        if (clients[i] > 0) {  // Ensure fd is valid
            esp_err_t ret = httpd_ws_send_frame_async(server, clients[i], &ws_pkt);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to send message to client %d:%s", clients[i], esp_err_to_name(ret));
                if (ret == ESP_ERR_HTTPD_INVALID_REQ) {
                ESP_LOGE(TAG, "Client %d appears to be disconnected, removing", clients[i]);
                clients[i] = -1;
                }
            }else{
               ESP_LOGW(TAG, "Data sent to Client: %d, Message:%s", clients[i],message);
            }
        }
    }
    
    // Clean up disconnected clients
    int active_count = 0;
    for (int i = 0; i < client_count; i++) {
        if (clients[i] > 0) {
            if (i != active_count) {
                clients[active_count] = clients[i];
            }
            active_count++;
        }
    }
    client_count = active_count;


}

// WebSocket event handler
static esp_err_t websocket_handler(httpd_req_t *req) {
    int sock_fd = httpd_req_to_sockfd(req);

    if (req->method == HTTP_GET) {
        // Add new WebSocket client
        if (client_count < MAX_CLIENTS) {
            clients[client_count++] = sock_fd;
            ESP_LOGE(TAG, "New WebSocket client connected: FD=%d", clients[client_count-1]);
        }
        return ESP_OK;
    }

    // Read WebSocket data
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(ws_pkt));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;

    
    uint8_t buf[256];  // Buffer for received data
    ws_pkt.payload = buf;
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, sizeof(buf));
    if (ret != ESP_OK) return ret;
    buf[ws_pkt.len] = '\0';
    ESP_LOGW(TAG, "Received data: %s", (char *)ws_pkt.payload);
    printf("%s",(char *)ws_pkt.payload);

    // Convert received data to integer and update global value
    //global_value = atoi((char *)ws_pkt.payload);
    //ESP_LOGW(TAG, "Global_Value:%d",global_value);
    
    // Parse JSON
    cJSON *root = cJSON_Parse((char *)ws_pkt.payload);
    if (root == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            ESP_LOGE(TAG, "JSON parsing error: %s", error_ptr);
        }
        return ESP_FAIL;
    }

    // Extract values
    cJSON *currtemp = cJSON_GetObjectItemCaseSensitive(root, "currentTemp");
    cJSON *tartemp = cJSON_GetObjectItemCaseSensitive(root, "targetTemp");
    cJSON *switch_State = cJSON_GetObjectItemCaseSensitive(root, "switchState");
    //cJSON *ipaddr = cJSON_GetObjectItemCaseSensitive(root, "ipaddr");

    if (cJSON_IsString(currtemp) && (currtemp->valuestring != NULL)) {
        //current_temp = atof(currtemp->valuestring);
        ESP_LOGW(TAG, "Current Temperature: %.1f", atof(currtemp->valuestring));
    }

    if (cJSON_IsString(tartemp) && (tartemp->valuestring != NULL)) {
        target_temp = atof(tartemp->valuestring);
        ESP_LOGW(TAG, "Current Temperature: %.1f", target_temp);
    }

    if (cJSON_IsBool(switch_State)) {
        ESP_LOGW(TAG, "Switch State: %s", cJSON_IsTrue(switch_State) ? "true" : "false");
        switchState = cJSON_IsTrue(switch_State);
    }

    // Clean up
    //

    // Broadcast updated value to all clients
    //char response[16];
    //snprintf(response, sizeof(response), "%d", global_value);
    //send_ws_message(response);
    
    // Broadcast updated value to all clients
    char response[256]; 
    snprintf(response, sizeof(response), 
             "{\"currentTemp\": %.1f, \"targetTemp\": %.1f, \"switchState\": %s}", 
             current_temp ? current_temp : -127.0, 
             target_temp ?target_temp : current_temp, 
             switch_State ? (cJSON_IsTrue(switch_State) ? "true" : "false") : "false");
             
             //ipaddr ? ipaddr->valuestring : "0.0.0.0");
             
    cJSON_Delete(root);
    printf("%s",response);
    send_ws_message(response);
    
    return ESP_OK;
}

esp_err_t data_maintain(){

     if (!current_temp || !target_temp){
         return ESP_FAIL;
     } 
      // Broadcast updated value to all clients
    char response[256]; 
    snprintf(response, sizeof(response), 
             "{\"currentTemp\": %.1f, \"targetTemp\": %.1f, \"switchState\": %s}", 
             current_temp ? current_temp : -127.0, 
              -127.0, 
             switchState ? ((switchState) ? "true" : "false") : "false");
             
             //ipaddr ? ipaddr->valuestring : "0.0.0.0");
             
    printf("%s",response);
    send_ws_message(response);
    
    return ESP_OK;


}


// WebSocket URI registration
static const httpd_uri_t ws_uri = {
    .uri = "/ws",
    .method = HTTP_GET,
    .handler = websocket_handler,
    .is_websocket = true
};

// Function to handle portal page request
esp_err_t handle_portal(httpd_req_t *req) {
    FILE *file = fopen(PORTAL_HTML, "r");
    if (!file) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "text/html");

    char ip_str[16];
    ipaddr_ntoa_r(&server_ipaddr, ip_str, sizeof(ip_str));

    char curr_temp[16];
    snprintf(curr_temp, sizeof(curr_temp), "%.1f", current_temp); // Assuming global_value is a float
    
    char tar_temp[16];
    snprintf(tar_temp, sizeof(tar_temp), "%.1f", target_temp ?target_temp : current_temp); // Assuming global_value is a float
    
    char switch_state[8];
    snprintf(switch_state, sizeof(switch_state), (switchState) ? "true" : "false"); // Assuming global_value is a float
    
    char tol_val[16];
    snprintf(tol_val, sizeof(tol_val), "%.1f", (tolerance) ? tolerance : 0.0 ); // Assuming global_value is a float

    char buffer[512];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer) - 1, file)) > 0) {
        buffer[bytes_read] = '\0';

        // Replace placeholders
        char *placeholders[] = {"{{ip_str}}", "{{curr_temp}}", "{{tar_temp}}", "{{switch_state}}","{{tol_val}}"};
        char *values[] = {ip_str, curr_temp,tar_temp,switch_state,tol_val};
        int num_placeholders = sizeof(placeholders) / sizeof(placeholders[0]);

        for (int i = 0; i < num_placeholders; i++) {
            char *placeholder = strstr(buffer, placeholders[i]);
            while (placeholder) {
                *placeholder = '\0';
                const char *after_placeholder = placeholder + strlen(placeholders[i]);

                httpd_resp_send_chunk(req, buffer, strlen(buffer));
                httpd_resp_send_chunk(req, values[i], strlen(values[i]));
                
                strcpy(buffer, after_placeholder);
                placeholder = strstr(buffer, placeholders[i]);
            }
        }

        httpd_resp_send_chunk(req, buffer, strlen(buffer));
    }

    httpd_resp_send_chunk(req, NULL, 0);  // End response
    ESP_LOGW(TAG, "Page Hosted!");
    fclose(file);
    return ESP_OK;
}


// Function to register WebSocket URI with server
void register_websocket_uri(httpd_handle_t server) {
    if (server) {
        httpd_register_uri_handler(server, &ws_uri);
        ESP_LOGI(TAG, "WebSocket handler registered at /ws");
    } else {
        ESP_LOGE(TAG, "Server handle is NULL, cannot register WebSocket");
    }
}

