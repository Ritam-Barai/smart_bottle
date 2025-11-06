#ifndef CAPTIVE_PORTAL_H  // Include guard
#define CAPTIVE_PORTAL_H


#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_mac.h"
#include "esp_http_server.h"
#include "esp_system.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/dns.h"
#include "lwip/api.h"
#include "lwip/udp.h"
#include "lwip/tcp.h"
//#include "lwip/ip4_nat.h"

#include "spiffs_handler.h"
#include "web_socket.h"
#include "sensor.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


#define WIFI_SSID "CaptivePortal_www.smart.bottle"
#define WIFI_PASS ""
#define MAX_STA_CONN 1
#define TAG "CAPTIVE_PORTAL"
#define MAX_URL_LENGTH 128
#define MAX_RESPONSE_LENGTH 256

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define DNS_PORT 53
#define HTTP_PORT 42069
#define DNS_HEADER_SIZE 12
#define MAX_DOMAIN_LENGTH 256
#define DNS_TTL 300 // Cache for 5 minutes (300 seconds)



// Initialize Wi-Fi as an Access Point
void start_soft_ap(void); 
// HTTP Control Handler
esp_err_t handle_control(httpd_req_t *req);

esp_err_t redirect_handler(httpd_req_t *req); 

// Start HTTP Server
httpd_handle_t start_http_server(void); 
// Extract hostname from DNS query
void extract_hostname(const char *buffer, char *hostname, int len); 


extern void dns_server_task(void *pvParameters);

void resolve_dns_query(const char *hostname); 

// Set up DNS server
void start_dns_server(void);

void ip_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data); 

void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data); 

// Main Entry Point for Captive Portal
extern void captive_portal_init(void);

#endif
