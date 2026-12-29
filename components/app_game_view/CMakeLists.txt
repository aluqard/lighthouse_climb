idf_component_register(SRCS "app_game_view.c" "app_gfx.c" "app_tower.c"
         "app_view_lantern.c" "app_view_parts.c" "app_view_play.c" "app_view_race.c" "app_view_screens.c" "app_view_touch.c" "art_data.c"
    INCLUDE_DIRS "include"
    REQUIRES app_game
    PRIV_REQUIRES app_math)
target_compile_options(${COMPONENT_LIB} PRIVATE -O3)
