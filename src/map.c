#include "map.h"
#include <time.h>
#include <stdbool.h>

struct Map* createMap(int depth) {
    struct Map *m = (struct Map*)malloc(sizeof(struct Map));
    m->width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    m->height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    m->depth = depth;

    m->grid = (char**)malloc(m->height * sizeof(char*));
    for (int i = 0; i < m->height; i++) m->grid[i] = (char*)malloc(m->width * sizeof(char));

    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1) {
                m->grid[y][x] = '#';
            } else {
                m->grid[y][x] = '.';
            }
        }
    }

    m->entities = generateEntities(m->width, m->height, depth, &m->entity_count);
    
    // Очищаем клетки карты от сущностей, чтобы не спавнить героя и лестницу на них
    for (int i = 0; i < m->entity_count; i++) {
        m->grid[m->entities[i].y][m->entities[i].x] = ' ';
    }

    return m;
}

void destroyMap(struct Map **m) {
    if (*m != NULL) {
        for (int i = 0; i < (*m)->height; i++) free((*m)->grid[i]);
        free((*m)->grid);
        destroyEntities(&(*m)->entities);
        printf("Память структуры карты по адресу %p освобождена\n", (void*)*m);
        free(*m);
        *m = NULL;
    }
}

void renderMap(struct Map *m, struct Player *p) {
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (y == p->y && x == p->x) printf("@");
            else if (m->grid[y][x] == '#') printf("#");
            else {
                struct Entity *ent = getEntityAt(m->entities, m->entity_count, x, y);
                if (ent && ent->type != ENT_HEAL) printf("%c", ent->symbol);
                else if (ent && ent->type == ENT_HEAL) printf("+");
                else if (m->grid[y][x] == 'D') printf("D");
                else printf(".");
            }
        }
        printf("\n");
    }
}

void playAdventure(struct Player *p, int *day, int *hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (p->stamina <= 0) { printf("Слишком устали!\n"); return; }
    if (*hour >= 2 && *hour < 8) { printf("Ночь! Идите спать.\n"); return; }

    // --- ФИКСАЦИЯ РЕАЛЬНОГО ВРЕМЕНИ ---
    time_t session_start = time(NULL); // Время начала всего похода
    time_t floor_start = time(NULL);   // Время входа на текущий этаж

    struct Map *m = createMap(1);
    char last_event[256] = "Вы вошли в подземелье...";
    
    // Спавн героя
    do { p->x = 1 + rand() % (m->width - 2); p->y = 1 + rand() % (m->height - 2); } 
    while (getEntityAt(m->entities, m->entity_count, p->x, p->y) != NULL);

    // Спавн лестницы
    int dx, dy;
    do {
        dy = 1 + rand() % (m->height - 2); dx = 1 + rand() % (m->width - 2);
    } while ((dy == p->y && dx == p->x) || getEntityAt(m->entities, m->entity_count, dx, dy) != NULL);
    m->grid[dy][dx] = 'D';

    while (1) {
        clearScreen();
        
        // Render (Отрисовка)
        const char* mode_str = (p->lantern.oil > 0) ? 
            (p->lantern.mode == LIGHT_NORMAL ? "Обычный" : (p->lantern.mode == LIGHT_BRIGHT ? "Яркий" : "Выкл")) 
            : "НЕТ МАСЛА";
            
        printf("HP: %d/%d | Вын: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n", 
               p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m->depth, *hour);
        printf("Фонарь: %d/%d (%s) | Ур: %d (%d/%d опыта)\n", 
               p->lantern.oil, p->lantern.max_oil, mode_str, p->level, p->exp, p->level * 20);
        printf("Событие: %s\n", last_event);
        printf("--------------------------------------------------\n");
        
        renderMap(m, p);
        
        printf("W/A/S/D - шаг/атака, F - фонарь, Q - выйти\nВаш ход: ");
        
        // Input (Ввод)
        char move; scanf(" %c", &move); while (getchar() != '\n');
        
        if (move == 'Q' || move == 'q') {
            // Сохраняем общее затраченное время при штатном выходе
            p->stats.total_time_spent += (int)difftime(time(NULL), session_start);
            printf("Вы вернулись домой!\n");
            destroyMap(&m);
            return;
        }
        
        if (move == 'F' || move == 'f') {
            if (p->lantern.oil <= 0) {
                printf("\nНет масла!\nНажмите Enter..."); getchar();
                continue;
            }
            printf("\n1. Выкл\n2. Обычный (1 масло/шаг)\n3. Яркий (3 масла/шаг)\nВыбор: ");
            int fm = getValidatedInput();
            if (fm >= 1 && fm <= 3) p->lantern.mode = (enum LightMode)(fm - 1);
            continue;
        }

        // Update (Обновление)
        int new_x = p->x, new_y = p->y;
        if (move == 'W' || move == 'w') new_y--;
        else if (move == 'S' || move == 's') new_y++;
        else if (move == 'A' || move == 'a') new_x--;
        else if (move == 'D' || move == 'd') new_x++;
        else continue;

        if (m->grid[new_y][new_x] == '#') continue; // Врезались в стену

        p->stamina--; // Базовый расход за шаг
        p->stats.total_steps++; // СТАТИСТИКА: шаг

        // Расход масла
        if (p->lantern.mode == LIGHT_NORMAL) p->lantern.oil -= 1;
        else if (p->lantern.mode == LIGHT_BRIGHT) p->lantern.oil -= 3;
        if (p->lantern.oil < 0) p->lantern.oil = 0;
        if (p->lantern.oil == 0 && p->lantern.mode != LIGHT_OFF) {
            p->lantern.mode = LIGHT_OFF;
            sprintf(last_event, "Масло закончилось! Стало темно.");
        }
        
        // Штраф за темноту
        if (p->lantern.mode == LIGHT_OFF && rand() % 100 < 20) {
            p->hp -= 5;
            p->stamina -= 2;
            sprintf(last_event, "Вы ударились о камни в темноте! (-5 HP, -2 стамины)");
        }

        // Взаимодействие с сущностями
        struct Entity *ent = getEntityAt(m->entities, m->entity_count, new_x, new_y);
        if (ent) {
            int old_ent_hp = ent->hp;
            int old_p_hp = p->hp;
            
            interactWithEntity(p, ent, m->depth, item_names, last_event);
            
            // СТАТИСТИКА: Максимальный урон
            int dmg_dealt = old_ent_hp - ent->hp;
            int dmg_taken = old_p_hp - p->hp;
            if (dmg_dealt > p->stats.max_damage_dealt) p->stats.max_damage_dealt = dmg_dealt;
            if (dmg_taken > p->stats.max_damage_taken) p->stats.max_damage_taken = dmg_taken;
            
            // СТАТИСТИКА: Убийства и добыча
            if (ent->type == ENT_MONSTER && ent->hp <= 0) p->stats.monsters_killed++;
            if ((ent->type == ENT_TREE || ent->type == ENT_ROCK) && ent->hp <= 0) p->stats.resources_gathered++;
            
            // Проверка достижений
            checkAchievements(p);
        } else {
            p->x = new_x; p->y = new_y;
            sprintf(last_event, "Вы прошли на пустую клетку.");
        }

        // Проверка на лестницу (переход на этаж)
        if (m->grid[p->y][p->x] == 'D' && !ent) {
            // СТАТИСТИКА: Рекорд скорости прохождения этажа
            int floor_time = (int)difftime(time(NULL), floor_start);
            if (floor_time < p->stats.min_floor_time_sec) {
                p->stats.min_floor_time_sec = floor_time;
            }
            
            int next_depth = m->depth + 1;
            if (next_depth > p->stats.max_depth) p->stats.max_depth = next_depth;
            
            destroyMap(&m);
            m = createMap(next_depth);
            
            p->stamina -= 5;
            (*hour)++;
            
            int reward = BASE_GOLD_REWARD * next_depth;
            if (p->lantern.mode == LIGHT_BRIGHT) {
                reward = (int)(reward * 1.5);
                sprintf(last_event, "Яркий свет! Вы нашли тайник: +%d золота.", reward);
            } else {
                sprintf(last_event, "Вы спустились на этаж %d! Найдено %d золота.", next_depth, reward);
            }
            p->gold += reward;
            
            // Сброс таймера для нового этажа
            floor_start = time(NULL);
            
            // Респавн героя и лестницы
            do { p->x = 1 + rand() % (m->width - 2); p->y = 1 + rand() % (m->height - 2); } 
            while (getEntityAt(m->entities, m->entity_count, p->x, p->y) != NULL);
            
            do {
                dy = 1 + rand() % (m->height - 2); dx = 1 + rand() % (m->width - 2);
            } while ((dy == p->y && dx == p->x) || getEntityAt(m->entities, m->entity_count, dx, dy) != NULL);
            m->grid[dy][dx] = 'D';
            
            printf("Нажмите Enter..."); getchar();
        }

        // Проверка на смерть/эвакуацию
        if (p->stamina <= 0 || p->hp <= 0 || (*hour >= 2 && *hour < 8)) {
            p->stats.total_time_spent += (int)difftime(time(NULL), session_start);
            clearScreen();
            printf("\n!!! Экстренная эвакуация !!!\n");
            p->gold /= 2;
            if (p->hp < 10) p->hp = 10;
            printf("Спасатели забрали половину золота. Остаток: %d\n", p->gold);
            destroyMap(&m);
            return;
        }
    }
}
