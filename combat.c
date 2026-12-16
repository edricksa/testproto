#include <stdio.h>
#include "memory_tracker.h"
#include "combat.h"

#define ENEMY_START_HP 40
#define ENEMY_ATTACK   8

void combat_init_player(Player *player)
{
    player->hp = 100;
    player->max_hp = 100;
    player->attack = 20;
    player->defense = 5;
    player->gold = 0;
    player->score = 0;
    player->kills = 0;
    player->moves = 0;
}

int combat_use_potion(Player *player, int heal_amount, char *message)
{
    int old_hp, total_after_heal;

    old_hp = player->hp;

    if (heal_amount <= 0) {
        sprintf(message, "The potion has no effect.");
        return 0;
    }

    total_after_heal = player->hp + heal_amount;

    if (total_after_heal > player->max_hp) {
        /* Overheal Toxicity: the magic backfires, integer division */
        player->hp = total_after_heal / 2;
        sprintf(message, "TOXICITY! The potion backfires. HP %d -> %d.",
                old_hp, player->hp);
        return 1;
    }

    player->hp = total_after_heal;
    sprintf(message, "You healed %d HP. HP %d -> %d.",
            heal_amount, old_hp, player->hp);
    return 0;
}

int combat_load_enemies(char **map_grid, int row_count, int column_count,
                        Enemy **enemies, int *enemy_count)
{
    Enemy *new_enemies;
    int row_index, column_index, counted, filled;

    new_enemies = NULL;
    counted = 0;
    filled = 0;
    *enemies = NULL;
    *enemy_count = 0;

    /* pass 0: count the enemies */
    for (row_index = 0; row_index < row_count; row_index++) {
        for (column_index = 0; column_index < column_count; column_index++) {
            if (map_grid[row_index][column_index] == 'E') {
                counted++;
            }
        }
    }

    if (counted == 0) {
        return 0;
    }

    new_enemies = (Enemy *)MALLOC(counted * sizeof(Enemy));
    if (new_enemies == NULL) {
        printf("Error: out of memory.\n");
        return 1;
    }

    /* pass 1: record each enemy's position and starting stats */
    for (row_index = 0; row_index < row_count; row_index++) {
        for (column_index = 0; column_index < column_count; column_index++) {
            if (map_grid[row_index][column_index] == 'E') {
                new_enemies[filled].x = column_index;
                new_enemies[filled].y = row_index;
                new_enemies[filled].hp = ENEMY_START_HP;
                new_enemies[filled].attack = ENEMY_ATTACK;
                filled++;
            }
        }
    }

    *enemies = new_enemies;
    *enemy_count = counted;
    return 0;
}

int combat_attack(Player *player, Enemy *enemy, char *message)
{
    int player_damage, enemy_damage;

    /* player strikes first */
    player_damage = player->attack;
    enemy->hp = enemy->hp - player_damage;

    if (enemy->hp <= 0) {
        enemy->hp = 0;
        player->kills = player->kills + 1;
        player->score = player->score + COMBAT_KILL_SCORE;
        sprintf(message, "You hit for %d and defeated the enemy! +%d score.",
                player_damage, COMBAT_KILL_SCORE);
        return COMBAT_ENEMY_DEAD;
    }

    /* the enemy survived, so it hits back (always at least 1 damage) */
    enemy_damage = enemy->attack - player->defense;
    if (enemy_damage < 1) {
        enemy_damage = 1;
    }
    player->hp = player->hp - enemy_damage;

    if (player->hp <= 0) {
        player->hp = 0;
        sprintf(message, "The enemy hits you for %d. You have died.", enemy_damage);
        return COMBAT_PLAYER_DEAD;
    }

    sprintf(message, "You hit for %d (enemy HP %d). Enemy hits you for %d.",
            player_damage, enemy->hp, enemy_damage);
    return COMBAT_ONGOING;
}
