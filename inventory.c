#include <stdio.h>
#include <string.h>
#include "memory_tracker.h"
#include "combat.h"
#include "inventory.h"

int inventory_pickup(ItemNode **head, int *item_count, char **map_grid,
                     int player_x, int player_y, char *message)
{
    ItemNode *new_node;
    ItemNode *old_head;
    ItemNode *tail;
    char picked_symbol;
    int squeezed;

    squeezed = 0;
    picked_symbol = map_grid[player_y][player_x];

    /* allocate first, so a failed MALLOC leaves the map and list untouched */
    new_node = (ItemNode *)MALLOC(sizeof(ItemNode));
    if (new_node == NULL) {
        sprintf(message, "Out of memory: could not pick up the item.");
        return PICKUP_FAILED;
    }

    new_node->symbol = picked_symbol;
    new_node->next = NULL;
    if (picked_symbol == 'm') {
        strcpy(new_node->name, "Minor Potion");
        new_node->heal_amount = 10;
        new_node->sell_value = 0;
    } else if (picked_symbol == 'M') {
        strcpy(new_node->name, "Health Potion");
        new_node->heal_amount = 20;
        new_node->sell_value = 0;
    } else if (picked_symbol == 'G') {
        strcpy(new_node->name, "Greater Potion");
        new_node->heal_amount = 40;
        new_node->sell_value = 0;
    } else if (picked_symbol == 'S') {
        strcpy(new_node->name, "Iron Sword");
        new_node->heal_amount = 0;
        new_node->sell_value = 30;
    } else if (picked_symbol == 'R') {
        strcpy(new_node->name, "Map Scroll");
        new_node->heal_amount = 0;
        new_node->sell_value = 20;
    } else if (picked_symbol == 'T') {
        strcpy(new_node->name, "Gold Idol");
        new_node->heal_amount = 0;
        new_node->sell_value = 50;
    } else {
        strcpy(new_node->name, "Unknown Item");
        new_node->heal_amount = 0;
        new_node->sell_value = 5;
    }

    if (*item_count >= INVENTORY_CAPACITY) {
        /* Map-Squeezing: the oldest item goes back onto the map under the player */
        old_head = *head;
        map_grid[player_y][player_x] = old_head->symbol;
        *head = old_head->next;
        sprintf(message, "Inventory full! Dropped %s, picked up %s.",
                old_head->name, new_node->name);
        FREE(old_head);
        *item_count = *item_count - 1;
        squeezed = 1;
    } else {
        map_grid[player_y][player_x] = '.';
        sprintf(message, "Picked up %s.", new_node->name);
    }

    /* append at the tail */
    if (*head == NULL) {
        *head = new_node;
    } else {
        tail = *head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = new_node;
    }
    *item_count = *item_count + 1;

    if (squeezed) {
        return PICKUP_SQUEEZED;
    }
    return PICKUP_OK;
}

int inventory_use(ItemNode **head, int *item_count, Player *player, char *message)
{
    ItemNode *current;
    ItemNode *previous;

    previous = NULL;
    current = *head;

    /* walk the list until the first item that heals */
    while (current != NULL && current->heal_amount <= 0) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        strcpy(message, "You have no usable items.");
        return 0;
    }

    /* unlink the node: either the head moves, or the previous node skips it */
    if (previous == NULL) {
        *head = current->next;
    } else {
        previous->next = current->next;
    }

    combat_use_potion(player, current->heal_amount, message);
    FREE(current);
    *item_count = *item_count - 1;
    return 1;
}

int inventory_sell(ItemNode **head, int *item_count, Player *player, char *message)
{
    ItemNode *current;
    ItemNode *previous;
    int gold_earned;

    previous = NULL;
    current = *head;

    /* walk the list until the first item that cannot heal (useless) */
    while (current != NULL && current->heal_amount > 0) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        strcpy(message, "You have nothing useless to sell.");
        return 0;
    }

    /* unlink the node: either the head moves, or the previous node skips it */
    if (previous == NULL) {
        *head = current->next;
    } else {
        previous->next = current->next;
    }

    /* read everything we need BEFORE the node is freed */
    gold_earned = current->sell_value;
    player->gold = player->gold + gold_earned;
    player->score = player->score + gold_earned;
    sprintf(message, "Sold %s for %d gold.", current->name, gold_earned);

    FREE(current);
    *item_count = *item_count - 1;
    return 1;
}

void inventory_print(ItemNode *head, int item_count)
{
    ItemNode *current;
    int slot_number;

    printf(" [INVENTORY] (Capacity: %d/%d)\n", item_count, INVENTORY_CAPACITY);

    current = head;
    slot_number = 1;
    while (current != NULL) {
        printf(" %d. %s\n", slot_number, current->name);
        current = current->next;
        slot_number++;
    }
}

void inventory_clear(ItemNode *head)
{
    ItemNode *current;
    ItemNode *next_node;

    current = head;
    while (current != NULL) {
        next_node = current->next;
        FREE(current);
        current = next_node;
    }
}
