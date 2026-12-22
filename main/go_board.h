#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { GO_SIZE = 240, GO_MIN_LINES = 8, GO_MAX_LINES = 11, GO_LIST_SIZE = 22 };

// One-based distances from the left and bottom edges. Zero terminates a list.
typedef struct {
    uint8_t x, y;
} go_point_t;

typedef struct {
    go_point_t point;
    char mark;
} go_stone_t;

typedef struct {
    uint8_t id;
    const char *goal;
    go_stone_t black[GO_LIST_SIZE];
    go_stone_t white[GO_LIST_SIZE];
    go_point_t answer;
} go_problem_t;

extern const go_problem_t go_problems[];
extern const size_t go_problem_count;

typedef enum { GO_RIGHT, GO_DOWN, GO_CONFIRM } go_action_t;
typedef enum { GO_SELECT, GO_OCCUPIED, GO_WRONG, GO_CORRECT } go_result_t;

typedef struct {
    const go_problem_t *problem;
    go_point_t cursor;
    go_result_t result;
    int lines;
    int spacing;
} go_game_t;

void go_start(go_game_t *game);
void go_play(go_game_t *game, go_action_t action);
int go_x(const go_game_t *game, int column);
int go_y(const go_game_t *game, int row);
