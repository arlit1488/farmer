#ifndef SAVE_H
#define SAVE_H
#include "player.h"

void saveGame(struct Player *p, int day, int hour, const char *filename);
struct Player* loadGame(int *day, int *hour, const char *filename);

#endif