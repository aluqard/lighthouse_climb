idf_component_register(SRCS "app_battery.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp-mosaico-bsp gen_bmgr_codes esp_board_manager esp_driver_i2c esp_timer freertos log)
