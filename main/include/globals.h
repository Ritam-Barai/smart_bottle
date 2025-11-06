#ifndef GLOBALS_H
#define GLOBALS_H

#include "lwip/ip_addr.h"  // Include for ip_addr_t
extern ip_addr_t server_ipaddr;
extern float global_value;  // Declare the global variable
extern float current_temp;
extern float last_temp;
extern float target_temp;
extern float tolerance;
extern uint32_t dutyCycle;
extern bool temp_enable;

extern bool switchState;

#endif // GLOBALS_H

