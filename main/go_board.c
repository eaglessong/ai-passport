#include "go_board.h"

static bool same_point(go_point_t a, go_point_t b)
{
    return a.x == b.x && a.y == b.y;
}

static bool occupied(const go_game_t *game)
{
    const go_stone_t *groups[] = {game->problem->black, game->problem->white};
    for (int i = 0; i < 2; ++i) {
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            if (same_point(s->point, game->cursor)) return true;
        }
    }
    return false;
}

static void include_point(go_game_t *game, go_point_t point)
{
    if (point.x > game->lines) game->lines = point.x;
    if (point.y > game->lines) game->lines = point.y;
}

static void load_problem(go_game_t *game, size_t index)
{
    const go_problem_t *problem = &go_problems[index];
    *game = (go_game_t){.problem = problem, .lines = GO_MIN_LINES, .cursor = {1, 1}};
    include_point(game, problem->answer);
    const go_stone_t *groups[] = {problem->black, problem->white};
    for (int i = 0; i < 2; ++i) {
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            include_point(game, s->point);
        }
    }
    game->spacing = (GO_SIZE - 16) / game->lines;
    while (occupied(game)) {
        if (++game->cursor.x > game->lines) {
            game->cursor.x = 1;
            ++game->cursor.y;
        }
    }
}

void go_start(go_game_t *game)
{
    load_problem(game, 0);
}

void go_play(go_game_t *game, go_action_t action)
{
    if (game->result == GO_CORRECT) {
        if (action == GO_CONFIRM) {
            size_t next = (game->problem - go_problems + 1) % go_problem_count;
            load_problem(game, next);
        }
        return;
    }
    if (action == GO_CONFIRM) {
        if (occupied(game)) {
            game->result = GO_OCCUPIED;
        } else {
            game->result = same_point(game->cursor, game->problem->answer) ? GO_CORRECT : GO_WRONG;
        }
        return;
    }
    game->result = GO_SELECT;
    if (action == GO_RIGHT) {
        game->cursor.x = game->cursor.x % game->lines + 1;
    } else if (action == GO_DOWN) {
        game->cursor.y = game->cursor.y == 1 ? game->lines : game->cursor.y - 1;
    }
}

int go_x(const go_game_t *game, int column)
{
    int margin = (GO_SIZE - (game->lines - 1) * game->spacing) / 2;
    return margin + (column - 1) * game->spacing;
}

int go_y(const go_game_t *game, int row)
{
    return GO_SIZE - go_x(game, row);
}
