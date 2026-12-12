#include "save.h"

void saveGame(struct Player *p, int day, int hour, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) { printf("Ошибка: не удалось сохранить игру!\n"); return; }
    
    // Сохраняем время
    fprintf(f, "%d %d\n", day, hour);
    
    // Сохраняем игрока
    fprintf(f, "%s\n", p->name);
    fprintf(f, "%d %d %d %d %d\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    fprintf(f, "%d %d %d %d\n", p->attack, p->defense, p->exp, p->level);
    fprintf(f, "%d %d %d\n", p->lantern.oil, p->lantern.max_oil, p->lantern.mode);
    
    for(int i=0; i<INVENTORY_SIZE; i++) fprintf(f, "%d ", p->inventory[i]);
    fprintf(f, "\n");
    
    // Сохраняем статистику
    fprintf(f, "%d %d %d %d %d %d %d %d\n", 
        p->stats.total_steps, p->stats.resources_gathered, p->stats.monsters_killed,
        p->stats.max_depth, p->stats.max_damage_dealt, p->stats.max_damage_taken,
        p->stats.min_floor_time_sec, p->stats.total_time_spent);
        
    for(int i=0; i<MAX_ACHIEVEMENTS; i++) fprintf(f, "%d ", p->achievements[i]);
    fprintf(f, "\n");
    
    fclose(f);
    printf("Игра успешно сохранена в %s!\n", filename);
}

struct Player* loadGame(int *day, int *hour, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) { printf("Ошибка: файл сохранения %s не найден!\n", filename); return NULL; }
    
    struct Player *p = (struct Player*)malloc(sizeof(struct Player));
    if (!p) return NULL;
    
    // Защита от дурака
    if (fscanf(f, "%d %d\n", day, hour) != 2) { fclose(f); free(p); printf("Ошибка чтения файла!\n"); return NULL; }
    
    fgets(p->name, MAX_NAME_LEN, f);
    p->name[strcspn(p->name, "\n")] = 0; 
    
    if (fscanf(f, "%d %d %d %d %d\n", &p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold) != 5) { fclose(f); free(p); return NULL; }
    fscanf(f, "%d %d %d %d\n", &p->attack, &p->defense, &p->exp, &p->level);
    
    int mode; fscanf(f, "%d %d %d\n", &p->lantern.oil, &p->lantern.max_oil, &mode);
    p->lantern.mode = (enum LightMode)mode;
    
    for(int i=0; i<INVENTORY_SIZE; i++) fscanf(f, "%d ", &p->inventory[i]);
    
    fscanf(f, "%d %d %d %d %d %d %d %d\n", 
        &p->stats.total_steps, &p->stats.resources_gathered, &p->stats.monsters_killed,
        &p->stats.max_depth, &p->stats.max_damage_dealt, &p->stats.max_damage_taken,
        &p->stats.min_floor_time_sec, &p->stats.total_time_spent);
        
    for(int i=0; i<MAX_ACHIEVEMENTS; i++) fscanf(f, "%d ", &p->achievements[i]);
    
    fclose(f);
    printf("Игрок %s успешно загружен!\n", p->name);
    return p;
}