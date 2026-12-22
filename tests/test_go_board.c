#include <assert.h>
#include <stdio.h>
#include "go_board.h"

static void check_point(go_point_t point)
{
    assert(point.x >= 1 && point.x <= GO_MAX_LINES);
    assert(point.y >= 1 && point.y <= GO_MAX_LINES);
}

static void check_problem(const go_problem_t *p)
{
    bool occupied[GO_MAX_LINES + 1][GO_MAX_LINES + 1] = {0};
    const go_stone_t *groups[] = {p->black, p->white};
    for (int i = 0; i < 2; ++i) {
        assert(groups[i][0].point.x);
        assert(!groups[i][GO_LIST_SIZE - 1].point.x);
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            go_point_t point = s->point;
            check_point(point);
            assert(!occupied[point.x][point.y]);
            occupied[point.x][point.y] = true;
        }
    }
    check_point(p->answer);
    assert(!occupied[p->answer.x][p->answer.y]);
}

static void check_play(go_game_t *game)
{
    assert(game->lines >= 8 && game->lines <= GO_MAX_LINES);
    int half = game->spacing / 2;
    assert(go_x(game, 1) >= half && go_x(game, game->lines) + half < GO_SIZE);
    assert(go_y(game, 1) + half < GO_SIZE && go_y(game, game->lines) >= half);
    int matches = 0, occupied = 0, wrong = 0;
    for (int row = 0; row < game->lines; ++row) {
        for (int col = 0; col < game->lines; ++col) {
            go_game_t trial = *game;
            go_play(&trial, GO_CONFIRM);
            if (trial.result == GO_CORRECT) {
                ++matches;
                assert(trial.cursor.x == game->problem->answer.x);
                assert(trial.cursor.y == game->problem->answer.y);
                go_play(&trial, GO_DOWN);
                assert(trial.result == GO_CORRECT);
            } else {
                if (trial.result == GO_OCCUPIED) ++occupied;
                if (trial.result == GO_WRONG) ++wrong;
                go_play(&trial, GO_RIGHT);
                assert(trial.result == GO_SELECT);
            }
            int x = game->cursor.x;
            go_play(game, GO_RIGHT);
            assert(game->cursor.x == (x == game->lines ? 1 : x + 1));
        }
        int y = game->cursor.y;
        go_play(game, GO_DOWN);
        assert(game->cursor.y == (y == 1 ? game->lines : y - 1));
    }
    assert(matches == 1 && occupied > 0 && wrong > 0);
    game->cursor = game->problem->answer;
    go_play(game, GO_CONFIRM);
    assert(game->result == GO_CORRECT);
    go_play(game, GO_CONFIRM);
    assert(game->result == GO_SELECT);
}

int main(void)
{
    assert(go_problem_count == 64);
    // C1, reversed Q19, inverted D17 and transposed A2 respectively.
    const int ids[] = {1, 5, 19, 79};
    const go_point_t expected[] = {{3, 1}, {4, 1}, {4, 3}, {2, 1}};
    size_t sample = 0;
    go_game_t game;
    go_start(&game);
    for (size_t i = 0; i < go_problem_count; ++i) {
        const go_problem_t *p = &go_problems[i];
        assert(i == 0 || p->id > go_problems[i - 1].id);
        if (sample < 4 && p->id == ids[sample]) {
            assert(p->answer.x == expected[sample].x && p->answer.y == expected[sample].y);
            ++sample;
        }
        check_problem(p);
        assert(game.problem == p);
        check_play(&game);
    }
    assert(sample == 4 && game.problem == go_problems);
    puts("Go: 64 problems, all selections and wraparound PASS");
    return 0;
}
