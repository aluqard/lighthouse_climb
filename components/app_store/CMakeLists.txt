idf_component_register(SRCS "app_store.c" "app_store_runs.c" "app_store_upgrade.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES raylib-lite-engine esp_hw_support log nvs_flash)
