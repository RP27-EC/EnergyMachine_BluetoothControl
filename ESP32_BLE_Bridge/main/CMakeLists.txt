idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "../../Common"
                       PRIV_REQUIRES bt esp_driver_gpio esp_driver_uart nvs_flash)
