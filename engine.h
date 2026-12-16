#ifndef ENGINE_H
#define ENGINE_H

#define MOVE_BLOCKED 0
#define MOVE_OK      1
#define MOVE_ITEM    2
#define MOVE_ENEMY   3
#define MOVE_STAIRS  4

/*
 * engine_move: tries to move the player one tile in the given direction
 * ('w' up, 'a' left, 's' down, 'd' right).
 * Updates *player_x and *player_y only if the move succeeds.
 * Returns MOVE_BLOCKED, MOVE_OK, MOVE_ITEM (stepped on an item),
 * MOVE_STAIRS (stepped on '>') or MOVE_ENEMY (an enemy is on that tile,
 * player does not move).
 */
int engine_move(char **map_grid, int row_count, int column_count,
                int *player_x, int *player_y, char direction);

#endif
