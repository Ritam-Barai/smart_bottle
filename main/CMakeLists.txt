idf_component_register(SRCS "smart_bottle.c" "captive_portal.c" "spiffs_handler.c" "web_socket.c" "sensor.c" "ibt.c" "temp_control.c"
                    INCLUDE_DIRS "." "include"
                    EMBED_TXTFILES "spiffs/index.html" 
                    )
