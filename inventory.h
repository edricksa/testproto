#ifndef INVENTORY_H
#define INVENTORY_H

#include "combat.h"

#define INVENTORY_CAPACITY 5

#define PICKUP_OK       0
#define PICKUP_SQUEEZED 1
#define PICKUP_FAILED   2

typedef struct ItemNode {
    char symbol;
    char name[24];
    int heal_amount;
    int sell_value;
    struct ItemNode *next;
} ItemNode;

/*
 * inventory_pickup: picks up the item on the map tile at (player_x, player_y).
 * If there is room, the item is appended at the tail and the tile becomes '.'.
 * If the inventory is full, Map-Squeezing happens: the head node's symbol is
 * written back into the map at (player_x, player_y), the head is freed, and
 * the new item is appended at the tail.
 * Writes a description into message (at least 128 chars).
 * Returns PICKUP_OK, PICKUP_SQUEEZED or PICKUP_FAILED.
 */
int inventory_pickup(ItemNode **head, int *item_count, char **map_grid,
                     int player_x, int player_y, char *message);

/*
 * inventory_use: uses the oldest item that heals (through combat_use_potion),
 * removes it from the list and frees it.
 * Returns 1 if an item was used, 0 if there was nothing usable.
 */
int inventory_use(ItemNode **head, int *item_count, Player *player, char *message);

/*
 * inventory_sell: sells the oldest useless item (one that cannot heal).
 * Its sell value is added to player->gold and player->score, then the node
 * is removed and freed.
 * Returns 1 if an item was sold, 0 if there was nothing to sell.
 */
int inventory_sell(ItemNode **head, int *item_count, Player *player, char *message);

/* inventory_print: prints the [INVENTORY] section, head to tail. */
void inventory_print(ItemNode *head, int item_count);

/* inventory_clear: frees every node in the list. */
void inventory_clear(ItemNode *head);

#endif
