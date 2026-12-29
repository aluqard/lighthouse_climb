idf_component_register(SRCS "app_buttons.c" "app_button_filter.c" "app_button_light.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp-mosaico-bsp esp_driver_gpio esp_timer mosaico_module_interact mosaico_module_mgr freertos log)
