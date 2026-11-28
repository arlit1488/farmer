#ifndef MAP_H
#define MAP_H

#include "entity.h"

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define BASE_GOLD_REWARD 10

struct Map {
    char **grid;
    struct Entity *entities; // Массив сущностей
    int entity_count;        // Количество сущностей
    int width;
    int height;
    int depth;
};

struct Map* createMap(int depth);
void destroyMap(struct Map **m);
void playAdventure(struct Player *p, int *day, int *hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]);

#endif // MAP_H
