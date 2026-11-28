#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

enum EntityType {
    ENT_NONE = 0,
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int drop_item_id;
    int is_alive;
};

struct Entity* generateEntities(int map_width, int map_height, int depth, int *out_count);
void destroyEntities(struct Entity **entities);
struct Entity* getEntityAt(struct Entity *entities, int count, int x, int y);
void interactWithEntity(struct Player *p, struct Entity *ent, int depth, char item_names[MAX_ITEMS][MAX_NAME_LEN], char *last_event);

#endif // ENTITY_H