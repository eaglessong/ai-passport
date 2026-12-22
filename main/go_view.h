#pragma once
#include "go_board.h"

void go_view_init(void);
void go_view_draw(const go_game_t *game, bool rebuild, bool save_error);
