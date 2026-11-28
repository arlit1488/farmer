#include "map.h"
#include <stdbool.h>
#include <time.h>

struct Map* createMap(int depth) {
    struct Map *m = (struct Map*)malloc(sizeof(struct Map));
    m->width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    m->height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    m->depth = depth;

    m->grid = (char**)malloc(m->height * sizeof(char*));
    for (int i = 0; i < m->height; i++) m->grid[i] = (char*)malloc(m->width * sizeof(char));

    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1) m->grid[y][x] = '#';
            else m->grid[y][x] = '.';
        }
    }

    m->entities = generateEntities(m->width, m->height, depth, &m->entity_count);
    
    // Очищаем клетки карты от сущностей, чтобы не спавнить героя на них
    for (int i = 0; i < m->entity_count; i++) {
        m->grid[m->entities[i].y][m->entities[i].x] = ' ';
    }

    // Ищем место для двери (лестницы) и ставим её
    int dx, dy;
    do {
        dy = 1 + rand() % (m->height - 2); 
        dx = 1 + rand() % (m->width - 2);
    } while (getEntityAt(m->entities, m->entity_count, dx, dy) != NULL);
    
    m->grid[dy][dx] = 'D'; 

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

// Отрисовка карты и сущностей
void renderMap(struct Map *m, struct Player *p) {
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (y == p->y && x == p->x) printf("@");
            else if (m->grid[y][x] == '#') printf("#");
            else {
                struct Entity *ent = getEntityAt(m->entities, m->entity_count, x, y);
                if (ent) printf("%c", ent->symbol); // Рисуем дерево, камень, монстра или +
                else if (m->grid[y][x] == 'D') printf("D"); // Лестница
                else printf(".");
            }
        }
        printf("\n");
    }
}

void playAdventure(struct Player *p, int *day, int *hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (p->stamina <= 0) { printf("Слишком устали!\n"); return; }
    if (*hour >= 2 && *hour < 8) { printf("Ночь! Идите спать.\n"); return; }

    struct Map *m = createMap(1);
    char last_event[256] = "Вы вошли в подземелье...";
    
    // Спавн героя
    do { p->x = 1 + rand() % (m->width - 2); p->y = 1 + rand() % (m->height - 2); } 
    while (getEntityAt(m->entities, m->entity_count, p->x, p->y) != NULL || m->grid[p->y][p->x] == 'D');

    while (1) {
        clearScreen();
        
        // --- Render ---
        printf("HP: %d/%d | Вын: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m->depth, *hour);
        printf("Фонарь: %d/%d | Ур: %d (%d/%d опыта)\n", p->lantern.oil, p->lantern.max_oil, p->level, p->exp, p->level * 20);
        printf("Событие: %s\n", last_event);
        printf("--------------------------------------------------\n");
        
        renderMap(m, p);
        
        printf("W/A/S/D - шаг/атака, F - фонарь, Q - выйти\nВаш ход: ");
        
        // --- Input ---
        char move; scanf(" %c", &move); while (getchar() != '\n');
        
        if (move == 'Q' || move == 'q') {
            printf("Вы вернулись домой!\n");
            destroyMap(&m);
            return;
        }
        
        if (move == 'F' || move == 'f') {
            if (p->lantern.oil <= 0) {
                sprintf(last_event, "В фонаре нет масла! Купите его в меню.");
                continue;
            }
            clearScreen();
            printf("\n--- РЕЖИМ ФОНАРЯ ---\n");
            printf("1. Погасить (0 масла/шаг)\n");
            printf("2. Обычный свет (1 масло/шаг)\n");
            printf("3. Яркий свет (3 масла/шаг, +50%% золота)\n");
            printf("Выбор: ");
            int fm = getValidatedInput();
            if (fm == 1) p->lantern.mode = LIGHT_OFF;
            else if (fm == 2) p->lantern.mode = LIGHT_NORMAL;
            else if (fm == 3) p->lantern.mode = LIGHT_BRIGHT;
            
            sprintf(last_event, "Режим фонаря изменен.");
            continue;
        }

        // --- Update ---
        int new_x = p->x, new_y = p->y;
        if (move == 'W' || move == 'w') new_y--;
        else if (move == 'S' || move == 's') new_y++;
        else if (move == 'A' || move == 'a') new_x--;
        else if (move == 'D' || move == 'd') new_x++;
        else continue;

        if (m->grid[new_y][new_x] == '#') continue; // Врезались в стену

        p->stamina--; // Расход стамины за шаг
        
        // === МЕХАНИКА ФОНАРЯ ===
        if (p->lantern.mode == LIGHT_NORMAL) p->lantern.oil -= 1;
        else if (p->lantern.mode == LIGHT_BRIGHT) p->lantern.oil -= 3;
        
        if (p->lantern.oil < 0) p->lantern.oil = 0;
        
        if (p->lantern.oil == 0 && p->lantern.mode != LIGHT_OFF) {
            p->lantern.mode = LIGHT_OFF;
            sprintf(last_event, "Масло в фонаре закончилось! Стало темно.");
        }
        
        bool stumbled = false;
        if (p->lantern.mode == LIGHT_OFF) {
            if (rand() % 100 < 20) {
                p->hp -= 5;
                p->stamina -= 2;
                sprintf(last_event, "В темноте вы ударились о камни! -5 HP, -2 стамины.");
                stumbled = true;
            }
        }
        
        // Взаимодействие с сущностями
        struct Entity *ent = getEntityAt(m->entities, m->entity_count, new_x, new_y);
        if (ent) {
            interactWithEntity(p, ent, m->depth, item_names, last_event);
        } else {
            p->x = new_x; p->y = new_y;
            if (!stumbled) {
                sprintf(last_event, "Вы прошли на пустую клетку.");
            }
        }

        // Проверка на лестницу (ТЕПЕРЬ БЕЗ ПРОВЕРКИ ОПЫТА)
        if (m->grid[p->y][p->x] == 'D' && !ent) {
            int next_depth = m->depth + 1;
            destroyMap(&m);
            m = createMap(next_depth);
            p->stamina -= 5;
            (*hour)++;
            p->gold += BASE_GOLD_REWARD * next_depth;
            sprintf(last_event, "Вы спустились на этаж %d! Найдено %d золота.", next_depth, BASE_GOLD_REWARD * next_depth);
            
            // Респавн героя на новом этаже
            do { p->x = 1 + rand() % (m->width - 2); p->y = 1 + rand() % (m->height - 2); } 
            while (getEntityAt(m->entities, m->entity_count, p->x, p->y) != NULL || m->grid[p->y][p->x] == 'D');
            
            printf("Нажмите Enter..."); getchar();
        }

        // Проверка на смерть/эвакуацию
        if (p->stamina <= 0 || p->hp <= 0 || (*hour >= 2 && *hour < 8)) {
            printf("\n!!! Экстренная эвакуация !!!\n");
            if (p->hp <= 0) printf("Вы получили смертельные травмы.\n");
            else if (p->stamina <= 0) printf("Вы упали без сил.\n");
            else printf("Наступила ночь, вы потеряли сознание.\n");
            
            p->gold /= 2;
            p->stamina = 0;
            if (p->hp < 10) p->hp = 10; 
            
            printf("Спасатели забрали половину золота. Остаток: %d\n", p->gold);
            destroyMap(&m);
            return;
        }
    }
}
