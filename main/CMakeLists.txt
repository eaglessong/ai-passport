idf_component_register(
    SRCS "go_app.c" "go_board.c" "go_view.c" "go_problems.c" "../assets/fonts/tesuji_zh_16.c"
    INCLUDE_DIRS "."
    REQUIRES bsp nvs_flash esp_hw_support esp_timer
)
