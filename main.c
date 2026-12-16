#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "memory_tracker.h"
#include "map.h"
#include "engine.h"
#include "combat.h"
#include "inventory.h"

#define MAX_LEVEL     10
#define MAP_PATH_MAX  256

int main(int argc, char *argv[])
{
    char **map_grid;
    char **next_grid;
    Enemy *enemies;
    Enemy *next_enemies;
    ItemNode *inventory_head;
    Player player;
    char map_path[MAP_PATH_MAX];
    char log_message[128];
    const char *direction_name;
    char command;
    int row_count, column_count;
    int next_row_count, next_column_count;
    int row_index, column_index;
    int player_x, player_y;
    int next_player_x, next_player_y;
    int target_x, target_y;
    int enemy_count, next_enemy_count, enemy_index;
    int inventory_count;
    int level_number, next_level_number;
    int level_change_pending, level_ready, player_found;
    int game_running, game_won, exit_code;
    int move_result, combat_result;

    map_grid = NULL;
    next_grid = NULL;
    enemies = NULL;
    next_enemies = NULL;
    inventory_head = NULL;
    inventory_count = 0;
    direction_name = "";
    row_count = 0;
    column_count = 0;
    next_row_count = 0;
    next_column_count = 0;
    player_x = 0;
    player_y = 0;
    next_player_x = 0;
    next_player_y = 0;
    target_x = 0;
    target_y = 0;
    enemy_count = 0;
    next_enemy_count = 0;
    enemy_index = 0;
    level_number = 0;
    next_level_number = 1;
    level_change_pending = 1;
    level_ready = 0;
    player_found = 0;
    game_running = 1;
    game_won = 0;
    exit_code = 0;
    move_result = MOVE_BLOCKED;
    combat_result = COMBAT_ONGOING;
    log_message[0] = '\0';

    combat_init_player(&player);

    /* first level: the file given on the command line, else the campaign start.
       (argv, not stdin, so the auto-grader's piped commands aren't eaten) */
    if (argc > 1) {
        if (strlen(argv[1]) >= MAP_PATH_MAX) {
            printf("Error: map path is too long.\n");
            return 1;
        }
        strcpy(map_path, argv[1]);
    } else {
        sprintf(map_path, "maps/level%d.map", next_level_number);
    }

    while (game_running) {
        /* ---- LEVEL LOADING (also used for the very first level) ---- */
        if (level_change_pending) {
            level_change_pending = 0;
            level_ready = 0;
            player_found = 0;
            next_grid = NULL;
            next_enemies = NULL;
            next_enemy_count = 0;

            if (map_load(map_path, &next_grid, &next_row_count, &next_column_count) == 0) {
                /* find P, remember it, and turn the tile back into floor */
                for (row_index = 0; row_index < next_row_count && !player_found; row_index++) {
                    for (column_index = 0; column_index < next_column_count; column_index++) {
                        if (next_grid[row_index][column_index] == 'P') {
                            next_player_x = column_index;
                            next_player_y = row_index;
                            next_grid[row_index][column_index] = '.';
                            player_found = 1;
                            break;
                        }
                    }
                }

                if (!player_found) {
                    printf("Error: map '%s' has no player start 'P'.\n", map_path);
                    map_free(next_grid, next_row_count);
                } else if (combat_load_enemies(next_grid, next_row_count, next_column_count,
                                               &next_enemies, &next_enemy_count) == 0) {
                    level_ready = 1;
                } else {
                    map_free(next_grid, next_row_count);
                }
            }

            if (level_ready) {
                /* the new level is fully built, so it is now safe to free the old one */
                if (enemies != NULL) {
                    FREE(enemies);
                }
                map_free(map_grid, row_count);

                map_grid = next_grid;
                row_count = next_row_count;
                column_count = next_column_count;
                enemies = next_enemies;
                enemy_count = next_enemy_count;
                player_x = next_player_x;
                player_y = next_player_y;
                level_number = next_level_number;
                sprintf(log_message, "You enter level %d.", level_number);
            } else if (map_grid == NULL) {
                /* the very first level failed: nothing to play */
                exit_code = 1;
                game_running = 0;
            } else {
                strcpy(log_message, "Could not load the next level.");
            }

            if (!game_running) {
                break;
            }
        }

        /* ---- 4. RENDER (done first so the opening screen shows) ---- */
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
        printf("==================================================\n");
        printf(" TERMINAL DUNGEON - LEVEL %d\n", level_number);
        printf("==================================================\n");
        printf(" [STATUS] HP: %d/%d | ATK: %d | DEF: %d\n",
               player.hp, player.max_hp, player.attack, player.defense);
        printf(" [STATS] Gold: %d | Kills: %d | Moves: %d | Score: %d\n",
               player.gold, player.kills, player.moves, player.score);
        printf("--------------------------------------------------\n");
        printf(" [MAP]\n");
        for (row_index = 0; row_index < row_count; row_index++) {
            printf(" ");
            for (column_index = 0; column_index < column_count; column_index++) {
                if (column_index == player_x && row_index == player_y) {
                    putchar('P');
                } else {
                    putchar(map_grid[row_index][column_index]);
                }
            }
            putchar('\n');
        }
        printf("--------------------------------------------------\n");
        inventory_print(inventory_head, inventory_count);
        printf("--------------------------------------------------\n");
        printf(" [LOG] %s\n\n", log_message);
        printf(" Controls: [W] Up, [S] Down, [A] Left, [D] Right\n");
        printf(" Action: [I] Use Item, [X] Sell Item, [Q] Quit\n\n");
        printf(" Enter command: ");
        fflush(stdout);

        /* ---- 1. READ INPUT (EOF on piped input ends the game cleanly) ---- */
        if (scanf(" %c", &command) != 1) {
            break;
        }
        command = (char)tolower((unsigned char)command);

        /* ---- 2 + 3. VALIDATE, PROCESS, UPDATE STATE ---- */
        if (command == 'q') {
            game_running = 0;
        } else if (command == 'w' || command == 'a' || command == 's' || command == 'd') {
            /* the tile the player is trying to enter (used if it holds an enemy) */
            target_x = player_x;
            target_y = player_y;
            if (command == 'w') {
                direction_name = "North";
                target_y = player_y - 1;
            } else if (command == 's') {
                direction_name = "South";
                target_y = player_y + 1;
            } else if (command == 'a') {
                direction_name = "West";
                target_x = player_x - 1;
            } else {
                direction_name = "East";
                target_x = player_x + 1;
            }

            move_result = engine_move(map_grid, row_count, column_count,
                                      &player_x, &player_y, command);

            /* every step or attack that is not blocked costs one move */
            if (move_result != MOVE_BLOCKED) {
                player.moves = player.moves + 1;
            }

            if (move_result == MOVE_BLOCKED) {
                strcpy(log_message, "Path blocked.");
            } else if (move_result == MOVE_ITEM) {
                /* the player is now standing on the item tile */
                inventory_pickup(&inventory_head, &inventory_count, map_grid,
                                 player_x, player_y, log_message);
            } else if (move_result == MOVE_STAIRS) {
                if (level_number >= MAX_LEVEL) {
                    game_won = 1;
                    game_running = 0;
                    strcpy(log_message, "You escaped the dungeon!");
                } else {
                    next_level_number = level_number + 1;
                    sprintf(map_path, "maps/level%d.map", next_level_number);
                    level_change_pending = 1;
                    strcpy(log_message, "You descend the stairs...");
                }
            } else if (move_result == MOVE_ENEMY) {
                /* find which enemy stands on the target tile */
                for (enemy_index = 0; enemy_index < enemy_count; enemy_index++) {
                    if (enemies[enemy_index].x == target_x &&
                        enemies[enemy_index].y == target_y) {
                        break;
                    }
                }

                if (enemy_index < enemy_count) {
                    combat_result = combat_attack(&player, &enemies[enemy_index], log_message);
                    if (combat_result == COMBAT_ENEMY_DEAD) {
                        /* remove the dead enemy from the map */
                        map_grid[target_y][target_x] = '.';
                    } else if (combat_result == COMBAT_PLAYER_DEAD) {
                        game_running = 0;
                    }
                } else {
                    strcpy(log_message, "An enemy blocks your way.");
                }
            } else {
                sprintf(log_message, "You moved %s.", direction_name);
            }
        } else if (command == 'i') {
            inventory_use(&inventory_head, &inventory_count, &player, log_message);
        } else if (command == 'x') {
            inventory_sell(&inventory_head, &inventory_count, &player, log_message);
        } else {
            strcpy(log_message, "Unknown command.");
        }
    }

    if (game_won) {
        printf("\n %s\n", log_message);
    } else if (player.hp <= 0) {
        printf("\n %s\n GAME OVER\n", log_message);
    }
    printf("\n Level reached: %d | Final score: %d | Gold: %d | Kills: %d | Moves: %d\n",
           level_number, player.score, player.gold, player.kills, player.moves);

    inventory_clear(inventory_head);
    if (enemies != NULL) {
        FREE(enemies);
    }
    map_free(map_grid, row_count);
    return exit_code;
}
