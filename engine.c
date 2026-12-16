#include <stdio.h>
#include "memory_tracker.h"
#include "engine.h"

int engine_move(char **map_grid, int row_count, int column_count,
                int *player_x, int *player_y, char direction)
{
    int next_x, next_y;
    char target_tile;

    /* projected position: start from where the player is now */
    next_x = *player_x;
    next_y = *player_y;

    if (direction == 'w') {
        next_y = next_y - 1;
    } else if (direction == 's') {
        next_y = next_y + 1;
    } else if (direction == 'a') {
        next_x = next_x - 1;
    } else if (direction == 'd') {
        next_x = next_x + 1;
    } else {
        return MOVE_BLOCKED;
    }

    /* check 1: boundary, never touch the array outside its limits */
    if (next_x < 0 || next_x >= column_count || next_y < 0 || next_y >= row_count) {
        return MOVE_BLOCKED;
    }

    /* check 2: wall (row first, then column) */
    target_tile = map_grid[next_y][next_x];
    if (target_tile == '#') {
        return MOVE_BLOCKED;
    }

    /* enemy: the player stays where they are, combat handles it */
    if (target_tile == 'E') {
        return MOVE_ENEMY;
    }

    /* execution: all checks passed, overwrite the real coordinates */
    *player_x = next_x;
    *player_y = next_y;

    if (target_tile == '>') {
        return MOVE_STAIRS;
    }
    if (target_tile == 'm' || target_tile == 'M' || target_tile == 'G' ||
        target_tile == 'S' || target_tile == 'R' || target_tile == 'T') {
        return MOVE_ITEM;
    }
    return MOVE_OK;
}
