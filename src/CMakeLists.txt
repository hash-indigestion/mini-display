idf_component_register(SRCS "main.cpp" "dashboard.cpp" "display.cpp" "payload.cpp"
                       INCLUDE_DIRS "." "../include"
                       PRIV_REQUIRES driver esp_lcd esp_wifi esp_event esp_netif json mqtt nvs_flash)
