idf_component_register(SRCS "app_feedback.c" "app_cues.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES examples_common examples_audio raylib-lite-engine app_math esp_driver_ledc esp_rom heap log)
