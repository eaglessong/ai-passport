idf_component_register(
    SRCS "go_app.c" "go_board.c" "go_problems.c"
    INCLUDE_DIRS "."
    REQUIRES bsp
)
