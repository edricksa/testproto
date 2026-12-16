#ifndef COMBAT_H
#define COMBAT_H

#define COMBAT_ONGOING     0
#define COMBAT_ENEMY_DEAD  1
#define COMBAT_PLAYER_DEAD 2

#define COMBAT_KILL_SCORE  100

typedef struct {
    int hp;
    int max_hp;
    int attack;
    int defense;
    int gold;
    int score;
    int kills;
    int moves;
} Player;

typedef struct {
    int x;
    int y;
    int hp;
    int attack;
} Enemy;

/* combat_init_player: sets the starting stats (100/100 HP, ATK 20, DEF 5, all counters 0). */
void combat_init_player(Player *player);

/*
 * combat_use_potion: applies a healing potion to the player.
 * If hp + heal_amount would go above max_hp, Overheal Toxicity triggers:
 * hp becomes (hp + heal_amount) / 2 using integer division.
 * Writes a message into message (caller provides at least 128 chars).
 * Returns 1 if toxicity triggered, 0 otherwise.
 */
int combat_use_potion(Player *player, int heal_amount, char *message);

/*
 * combat_load_enemies: counts every 'E' in the grid, allocates exactly that
 * many Enemy structs and records their positions.
 * On success returns 0 and fills *enemies (NULL if the map has no enemies)
 * and *enemy_count. Returns 1 if allocation fails.
 * The caller must FREE(*enemies) when it is not NULL.
 */
int combat_load_enemies(char **map_grid, int row_count, int column_count,
                        Enemy **enemies, int *enemy_count);

/*
 * combat_attack: one exchange. The player hits the enemy; if the enemy
 * survives it hits back. A kill adds to player->kills and player->score.
 * Writes a message describing what happened.
 * Returns COMBAT_ONGOING, COMBAT_ENEMY_DEAD or COMBAT_PLAYER_DEAD.
 */
int combat_attack(Player *player, Enemy *enemy, char *message);

#endif
