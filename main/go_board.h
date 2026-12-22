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

typedef enum { GO_RIGHT, GO_DOWN, GO_CONFIRM, GO_LEFT, GO_UP, GO_MENU } go_action_t;
typedef struct {
    bool held;
    go_action_t action;
    int64_t repeat_ms;
} go_input_t;

bool go_key(go_input_t *key, go_action_t tap, bool long_press, int64_t now, go_action_t *out);
bool go_repeat(go_input_t *key, int64_t now, go_action_t *out);
typedef enum { GO_SELECT, GO_OCCUPIED, GO_WRONG, GO_CORRECT } go_result_t;
typedef enum { PRACTICE, SHUFFLE, REVIEW } go_mode_t;
typedef enum {
    RESUME, HINT, SKIP, MODE, MISTAKES, ROTATE, SOUND, LANGUAGE, MENU_COUNT
} go_option_t;

// NVS key "progress_v1" uses the fixed 64-entry order of the Maeda collection.
typedef struct {
    uint64_t solved, mistakes, remaining;
    uint8_t index, bookmark, mode, orientation;
    uint8_t rotate, muted, chinese, completed;
    uint8_t hints, missed;
} go_progress_t;

typedef struct {
    const go_problem_t *problem;
    go_progress_t progress;
    uint32_t random;
    bool menu;
    go_option_t option;
    go_point_t answer;
    go_point_t cursor;
    go_result_t result;
    int lines;
    int spacing;
} go_game_t;

void go_start(go_game_t *game);
bool go_restore(go_game_t *game, const go_progress_t *saved);
go_point_t go_transform(const go_game_t *game, go_point_t point);
bool go_occupied(const go_game_t *game, go_point_t point);
int go_candidates(const go_game_t *game, go_point_t out[3]);
int go_rating(const go_game_t *game);
void go_play(go_game_t *game, go_action_t action);
int go_x(const go_game_t *game, int column);
int go_y(const go_game_t *game, int row);
