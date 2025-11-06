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

bool portal_captured = false;
const char *captive_portal_urls[] = {
    "captive.apple.com/hotspot-detect.html\0",
    "captive.apple.com\0",
    "www.apple.com/library/test/success.html\0",
    "connectivitycheck.gstatic.com/generate_204\0",
    "clients3.google.com/generate_204\0",
    "www.google.com/gen_204\0",
    "www.msftconnecttest.com/connecttest.txt\0",
    "www.msftncsi.com/ncsi.txt\0",
    "www.msftconnecttest.com/redirect\0",
    "connectivity-check.ubuntu.com\0",
    "nmcheck.gnome.org\0",
    "www.samsung.com\0",
    "www.lenovo.com\0",
    "www.playstation.net\0",
    "conntest.nintendowifi.net\0",
    "www.smart.bottle\0",
    "detectportal.firefox.com\0"
};

const int num_captive_portal_urls = sizeof(captive_portal_urls) / sizeof(captive_portal_urls[0]);

const char *esp_captive_portal_url = "www.smart.bottle\0";
char *redirect_url ="/portal" ;
bool redirect_to_control = false; // Flag to track redirection state
ip_addr_t server_ipaddr;

// Initialize Wi-Fi as an Access Point
static void start_soft_ap() {
    ESP_LOGI(TAG, "Setting up Wi-Fi AP...");
    
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = strlen(WIFI_SSID),
            .channel = 1,
            .password = WIFI_PASS,
            .max_connection = MAX_STA_CONN,
            .authmode = WIFI_AUTH_OPEN,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    esp_wifi_start();
    
    
    ESP_LOGI(TAG, "Wi-Fi AP started with SSID: %s", WIFI_SSID);
    
    
    
    esp_netif_ip_info_t ip_info;
    esp_netif_t *ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    esp_netif_dhcps_start(ap_netif);
    esp_netif_get_ip_info(ap_netif, &ip_info);
    ESP_LOGI(TAG, "SoftAP IP: " IPSTR, IP2STR(&ip_info.ip));
    server_ipaddr.u_addr.ip4.addr  = ip_info.ip.addr;
    server_ipaddr.type = IPADDR_TYPE_V4;  // Specify that this is an IPv4 address

}

// HTTP Control Handler
static esp_err_t handle_control(httpd_req_t *req) {
    const char resp[] = "<h1>Welcome to Smart Bottle Controls!</h1>";
    //strcpy(redirect_url,"/control");
    redirect_to_control = true;
    httpd_resp_send(req, resp, strlen(resp));
    return ESP_OK;
}

esp_err_t redirect_handler(httpd_req_t *req) {
    
     char redirect_response[MAX_RESPONSE_LENGTH];
      sprintf(redirect_response,
        "<html><head><meta http-equiv='refresh' content='0;url=%s'/></head></html>",
        redirect_url);
    httpd_resp_send(req, redirect_response, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

httpd_handle_t server = NULL;
// Start HTTP Server
static httpd_handle_t start_http_server() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    
    
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t redirect = { .uri = "/", .method = HTTP_GET, .handler = redirect_handler };
        httpd_uri_t portal = {
            .uri       = "/portal",
            .method    = HTTP_GET,
            .handler   = handle_portal,
            .user_ctx  = NULL
        };
        httpd_uri_t control = {
            .uri       = "/control",
            .method    = HTTP_GET,
            .handler   = handle_control,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &redirect);
        httpd_register_uri_handler(server, &portal);
        httpd_register_uri_handler(server, &control);
        register_websocket_uri(server);
    }
    
    return server;
}


// Extract hostname from DNS query
void extract_hostname(const char *buffer, char *hostname, int len) {
    int i = 12;  // DNS headers are 12 bytes, hostname starts after that.
    int pos = 0;

    while (i < len && buffer[i] != 0x00) {
        int label_len = buffer[i];  // Get the length of the label
        i++;  // Move past the length byte

    
    for (int j = 0; j < label_len; j++) {
        hostname[pos++]=buffer[i++];
        }
        
        // Append dot between labels
        if (buffer[i] != 0) {
            hostname[pos++] = '.';
        }
    
        
        //printf("%c(%c) ",hostname[i],buffer[i]);
        //sscanf(&buffer[i * 2], "%2hhX", &hostname[i]);  // Convert hex to char
    }
    hostname[pos] = '\0'; // Null-terminate the string
    ESP_LOGI(TAG, "HOSTNAME: %s", hostname);
    
    
}


#define DNS_PORT 53
#define HTTP_PORT 42069
#define DNS_HEADER_SIZE 12
#define MAX_DOMAIN_LENGTH 256
#define DNS_TTL 300 // Cache for 5 minutes (300 seconds)

struct sockaddr_in client_addr,dns_addr;
socklen_t client_addr_len = sizeof(client_addr);


bool dns_found =false;

void dns_server_task(void *pvParameters) {
    char buffer[512];
    
    
    // Create UDP socket
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        ESP_LOGE(TAG, "Failed to create socket: errno %d", errno);
        vTaskDelete(NULL);
        return;
    }

    // Enable socket reuse
    int enable = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0) {
        ESP_LOGE(TAG, "Failed to set SO_REUSEADDR: errno %d", errno);
        close(sock);
        vTaskDelete(NULL);
        return;
    }
    
    // Get the AP netif
    esp_netif_t* ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (ap_netif == NULL) {
        ESP_LOGE(TAG, "Failed to get AP netif handle");
        close(sock);
        vTaskDelete(NULL);
        return;
    }

    // Get the AP's IP info
    esp_netif_ip_info_t ip_info;
    if (esp_netif_get_ip_info(ap_netif, &ip_info) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get AP IP info");
        close(sock);
        vTaskDelete(NULL);
        return;
    }
    /*
    int flags = fcntl(sock, F_GETFL, 0);
    flags &= ~O_NONBLOCK;
    fcntl(sock, F_SETFL, flags);
    */

    
    // Bind socket to port 53
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(DNS_PORT);
        server_addr.sin_addr.s_addr = ip_info.ip.addr;
        
    ESP_LOGI(TAG, "Binding DNS server to AP IP: " IPSTR, IP2STR(&ip_info.ip));
    ESP_LOGI(TAG, "SERVER IP:%s:%d  len:%d ", inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port),(int)(sizeof(server_addr)));  

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Failed to bind socket: errno %d", errno);
        close(sock);
        vTaskDelete(NULL);
        return;
    }
    else{
        ESP_LOGI(TAG, "Binding SUCCESS!");
    }

    //fd_set read_fds;
    // Configure receive timeout
    struct timeval timeout = {
        .tv_sec = 5,
        .tv_usec = 0
    };
    

    ESP_LOGI(TAG, "DNS Server started on port %d", DNS_PORT);

    // Debug - Print socket info
    char server_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(server_addr.sin_addr), server_ip, INET_ADDRSTRLEN);
    ESP_LOGI(TAG, "Server bound to %s:%d", server_ip, ntohs(server_addr.sin_port));

    // Set socket receive buffer size
    int rcvbuf = 256;
    if (setsockopt(sock, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf)) < 0) {
        ESP_LOGW(TAG, "Failed to set receive buffer size: errno %d", errno);
    }

    ESP_LOGI(TAG, "DNS Server started on AP interface, IP: " IPSTR ", Port: %d", 
             IP2STR(&ip_info.ip), DNS_PORT);
    ESP_LOGI(TAG, "Network Mask: " IPSTR, IP2STR(&ip_info.netmask));
    memcpy(&dns_addr, &server_addr, sizeof(server_addr));
    ESP_LOGI(TAG, "DNS IP %s:%d", 
                     inet_ntoa(dns_addr.sin_addr), ntohs(dns_addr.sin_port)); 
    
    while (1) {
    
        int len = 0;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        /*
        FD_ZERO(&read_fds);
        FD_SET(sock, &read_fds);
        

        
        int activity = select(sock + 1, &read_fds, NULL, NULL, &timeout);
        if (activity < 0) {
            perror("select() failed");
            break;
        } else if (activity == 0) {
            printf("No data received within timeout period...\n");
            //continue;
        }*/
        // Reset client address structure and length before each receive
        //memset(&client_addr, 0, sizeof(client_addr));
        //client_addr.sin_family = AF_INET;  // Explicitly set address family
        //client_addr_len = sizeof(client_addr);
        // Receive DNS query
        wifi_sta_list_t sta_list;
        if (esp_wifi_ap_get_sta_list(&sta_list) == ESP_OK) {
            for (int i = 0; i < sta_list.num; i++) {
                ESP_LOGI(TAG, "Station MAC: " MACSTR, MAC2STR(sta_list.sta[i].mac));
            }
        }

        // Debug - Print client address before receive
        char pre_client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_addr.sin_addr), pre_client_ip, INET_ADDRSTRLEN);
        ESP_LOGI(TAG, "Pre-receive client address: %s, len:%d", pre_client_ip,(int)client_addr_len);
        if(!portal_captured){
        len = recvfrom(sock, buffer, sizeof(buffer), MSG_WAITALL, 
                          (struct sockaddr *)&client_addr, &client_addr_len);
        ESP_LOGI(TAG, "Received %d bytes from %s:%d", len,
                     inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));                  
        }
        if (len > 0) {
            
             char response[512];
             char hostname[64];
             memcpy(response, buffer, len);
             
             extract_hostname(buffer, hostname, len);
             ESP_LOGI(TAG, "Received DNS Query for: %s", hostname);
             
             dns_found = false;
             for (int i = 0; i < num_captive_portal_urls; i++) {
                  if (strcmp(hostname, captive_portal_urls[i]) == 0) {
                       dns_found = true;
                       break;
                  }
             } //strcmp(hostname, "www.smart.bottle\0") == 0
             if (dns_found) {
                 ESP_LOGI(TAG, "Resolving %s to %s", hostname,inet_ntoa(dns_addr.sin_addr));
             
             
            // Print first few bytes of query for debugging
            ESP_LOGI(TAG, "Query first bytes: ");
            for (int i = 0; i < MIN(len, 12); i++) {
                printf("%02x ", (unsigned char)buffer[i]);
            }
            printf("\n");
            
           
            
             // Set response flags
            response[2] |= 0x84;  // Response flag
            response[3] = 0x00;    // No error
            response[4] = 0x00; // Questions: 1
            response[5] = 0x01;
            response[6] = 0x00;    // Answer count
            response[7] = 0x01;    // 1 Answer
            
            // Set TTL for caching
            response[8] = (DNS_TTL >> 24) & 0xFF;
            response[9] = (DNS_TTL >> 16) & 0xFF;
            response[10] = (DNS_TTL >> 8) & 0xFF;
            response[11] = DNS_TTL & 0xFF;

            
            


            if (len  >= DNS_HEADER_SIZE) {
                // Fake response with ESP32 IP
                int offset = len ;
                response[offset++] = 0xC0; response[offset++] = 0x0C; // Name pointer
                response[offset++] = 0x00; response[offset++] = 0x01; // Type A
                response[offset++] = 0x00; response[offset++] = 0x01; // Class IN
                response[offset++] = 0x00; response[offset++] = 0x00; 
                response[offset++] = 0x00; response[offset++] = 0x3C; // TTL
                response[offset++] = 0x00; response[offset++] = 0x04; // Data length
                   
                memcpy(&response[offset], &dns_addr.sin_addr, sizeof(struct in_addr));
                
                offset += sizeof(struct in_addr);
                /*
                for (int i = 0; i < offset ; i++) {
                    printf("%02x ", (unsigned char)response[i]);
                } */

   
                // Send DNS response
                int sent = sendto(sock, response, offset, 0,
                                (struct sockaddr *)&client_addr, client_addr_len);
                
                if (sent < 0) {
                    ESP_LOGE(TAG, "Failed to send response: errno %d (%s)", 
                             errno, strerror(errno));
                } else {
                    ESP_LOGI(TAG, "Successfully sent %d bytes to %s:%d", sent,
                             inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
                }
             }
           portal_captured = false;
           continue;
           }else{
             //continue;
           }
        
         }else if (len < 0 ) {
            ESP_LOGE(TAG, "recvfrom error: %d (%s)", errno, strerror(errno));
            continue;
        }
    }

    close(sock);
    vTaskDelete(NULL);
}

void resolve_dns_query(const char *hostname) {
    struct addrinfo hints = {
        .ai_family = AF_INET,  // Use AF_INET6 for IPv6
        .ai_socktype = SOCK_STREAM
    };
    struct addrinfo *res;
    
    ESP_LOGI(TAG, "Resolving %s...", hostname);
    int err = getaddrinfo(hostname, NULL, &hints, &res);
    if (err != 0 || res == NULL) {
        ESP_LOGE(TAG, "DNS lookup failed for %s: %s", hostname, strerror(err));
        return;
    }

    struct sockaddr_in *addr = (struct sockaddr_in *)res->ai_addr;
    dns_addr.sin_addr = addr->sin_addr;  // Store resolved IP in dns_addr

    ESP_LOGI(TAG, "Resolved %s to: %s", hostname, inet_ntoa(dns_addr.sin_addr));

    freeaddrinfo(res);
}


// Set up DNS server
void start_dns_server() {

    // Convert the sockaddr_in sin_addr to ip_addr_t
    ip_addr_t ipaddr = server_ipaddr;
    dns_setserver(0, &ipaddr);
    dns_setserver(1, &ipaddr);  // This will handle DNS queries, redirect to ESP32
    ESP_LOGI(TAG, "DNS server started.");
}

/*
// Custom NAT Hook
static int nat_redirect_hook(struct pbuf *p, struct netif *inp, struct netif *outp) {
    struct ip_hdr *iphdr = (struct ip_hdr *)p->payload;

    if (IPH_PROTO(iphdr) == IP_PROTO_TCP || IPH_PROTO(iphdr) == IP_PROTO_UDP) {
        uint16_t *dest_port = (uint16_t *)((uint8_t *)iphdr + (IPH_HL(iphdr) * 4));

        if (ntohs(*dest_port) != DNS_PORT) {
            ESP_LOGI(TAG, "Redirecting traffic from port %d to port %d", ntohs(*dest_port), DNS_PORT);
            *dest_port = htons(DNS_PORT);
        }
    }
    return 0; // Continue normal packet handling
}

// Enable Redirect Hook
void enable_nat_redirection() {
    ip_napt_enable(IP_ADDR_ANY, 1);
    ip_napt_nat_redirect_hook = nat_redirect_hook;
    ESP_LOGI(TAG, "Port traffic redirection enabled.");
}
*/


static void ip_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
    if (event_base == IP_EVENT && event_id == IP_EVENT_AP_STAIPASSIGNED) {
        ip_event_ap_staipassigned_t *event = (ip_event_ap_staipassigned_t *)event_data;
        
        // Update client_address struct
        client_addr.sin_family = AF_INET;
        client_addr.sin_addr.s_addr = event->ip.addr;
        client_addr.sin_port = htons(DNS_PORT);  // Default port (if needed)
        client_addr_len = sizeof(client_addr);

        ESP_LOGI(TAG, "New client assigned IP: " IPSTR, IP2STR(&event->ip));
        ESP_LOGI(TAG, "Client IP %s:%d", 
                     inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        /*
        // Allow only DNS packets (port 53)
        struct udp_pcb *udp = udp_new();
        udp_bind(udp, (ip_addr_t *)(&event->ip), 53);
        struct tcp_pcb *tcp = tcp_new();
        tcp_bind(tcp, (ip_addr_t *)(&event->ip), 53);
        */

    }
}


static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        ESP_LOGI(TAG, "Client disconnected, setting IP to 0.0.0.0");
        memset(&client_addr, 0, sizeof(client_addr));
        client_addr.sin_family = AF_INET;  // Explicitly set address family
        client_addr_len = sizeof(client_addr);
    }
}




// Main Entry Point
void captive_portal_init() {
    
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED, &ip_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_AP_STADISCONNECTED, &wifi_event_handler, NULL, NULL));
    init_spiffs();

    start_soft_ap();
    start_dns_server();
    
    
    //enable_nat_redirection();

    
    
    start_http_server();


    ESP_LOGI(TAG, "Captive Portal Running!");
    
}

