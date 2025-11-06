#ifndef WEB_SOCKET_H  // Include guard
#define WEB_SOCKET_H


#include "esp_log.h"
#include "esp_http_server.h"
#include "globals.h"
#include "lwip/ip_addr.h"
#include "cJSON.h"

#define MAX_CLIENTS 5

extern float global_value;
extern bool switchState;
//extern float current_temp;
extern float target_temp;
extern float tolerance;
extern ip_addr_t server_ip;
extern httpd_handle_t server; 

void send_ws_message(const char *message);
esp_err_t websocket_handler(httpd_req_t *req);
esp_err_t handle_portal(httpd_req_t *req);
esp_err_t data_maintain(void);
void register_websocket_uri(httpd_handle_t server);


#endif
