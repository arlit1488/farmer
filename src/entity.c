#include "entity.h"
#include <time.h>

#define ENTITY_DENSITY 0.15   // 15% карты заполнено объектами
#define MONSTER_STR_MULT 1.2  // Множитель силы монстров

// Генерация сущностей для этажа
struct Entity* generateEntities(int map_width, int map_height, int depth, int *out_count) {
    int max_ents = (int)(map_width * map_height * ENTITY_DENSITY);
    struct Entity *entities = (struct Entity*)malloc(max_ents * sizeof(struct Entity));
    *out_count = 0;

    for (int i = 0; i < max_ents; i++) {
        int x = 1 + rand() % (map_width - 2);
        int y = 1 + rand() % (map_height - 2);
        int type = rand() % 100;
        
        struct Entity e;
        e.x = x; e.y = y; e.is_alive = 1;
        
        if (type < 40) { // Дерево
            e.type = ENT_TREE; e.symbol = 'T'; 
            e.max_hp = 5 + depth * 2; e.hp = e.max_hp; 
            e.attack = 0; e.drop_item_id = 1;
        } else if (type < 70) { // Камень
            e.type = ENT_ROCK; e.symbol = 'R'; 
            e.max_hp = 8 + depth * 3; e.hp = e.max_hp; 
            e.attack = 0; e.drop_item_id = 2;
        } else if (type < 85) { // Аптечка
            e.type = ENT_HEAL; e.symbol = '+'; 
            e.max_hp = 1; e.hp = 1; 
            e.attack = 0; e.drop_item_id = 0;
        } else { // Монстр
            e.type = ENT_MONSTER; e.symbol = 'M'; 
            e.max_hp = 10 + (int)(depth * 5 * MONSTER_STR_MULT); e.hp = e.max_hp; 
            e.attack = 3 + (int)(depth * 2 * MONSTER_STR_MULT); e.drop_item_id = 5; // Золото
        }
        
        // Проверка, чтобы не спавнить друг на друге
        int overlap = 0;
        for (int j = 0; j < *out_count; j++) {
            if (entities[j].x == x && entities[j].y == y) { overlap = 1; break; }
        }
        if (!overlap) {
            entities[*out_count] = e;
            (*out_count)++;
        }
    }
    return entities;
}

// Освобождение памяти массива сущностей
void destroyEntities(struct Entity **entities) {
    if (*entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)*entities);
        free(*entities);
        *entities = NULL;
    }
}

// Поиск сущности по координатам
struct Entity* getEntityAt(struct Entity *entities, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

// Взаимодействие с сущностью (бой, добыча, лечение)
void interactWithEntity(struct Player *p, struct Entity *ent, int depth, char item_names[MAX_ITEMS][MAX_NAME_LEN], char *last_event) {
    p->stamina -= 2; // Трата стамины на действие
    
    if (ent->type == ENT_TREE || ent->type == ENT_ROCK) {
        int dmg = p->attack;
        ent->hp -= dmg;
        sprintf(last_event, "Вы ударили %s на %d урона. (Осталось HP: %d)", 
                ent->symbol == 'T' ? "дерево" : "камень", dmg, ent->hp > 0 ? ent->hp : 0);
        
        if (ent->hp <= 0) {
            ent->is_alive = 0;
            
            // Начисляем опыт ЗА УНИЧТОЖЕНИЕ (всегда, даже если рюкзак полон)
            addExperience(p, 5); 
            
            // Ищем свободный слот
            int slot = -1;
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                if (p->inventory[i] == 0) { slot = i; break; }
            }
            
            if (slot != -1) {
                p->inventory[slot] = ent->drop_item_id;
                sprintf(last_event, "Вы разрушили объект и получили: %s! (+5 опыта)", getItemName(ent->drop_item_id, item_names));
            } else {
                sprintf(last_event, "Рюкзак полон! Ресурс потерян, но вы получили +5 опыта.");
            }
        }
    } else if (ent->type == ENT_HEAL) {
        p->hp += 20; 
        if (p->hp > p->max_hp) p->hp = p->max_hp;
        p->stamina += 10; 
        if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
        
        ent->is_alive = 0;
        sprintf(last_event, "Вы съели ягоды и восстановили силы!");
        addExperience(p, 2);
    } else if (ent->type == ENT_MONSTER) {
        // Расчет урона по формуле: Атака - (Защита / 2), но не менее 1
        int dmg_to_monster = p->attack - (ent->attack / 2);
        if (dmg_to_monster < 1) dmg_to_monster = 1;
        
        int dmg_to_player = ent->attack - (p->defense / 2);
        if (dmg_to_player < 1) dmg_to_player = 1;
        
        ent->hp -= dmg_to_monster;
        p->hp -= dmg_to_player;
        
        sprintf(last_event, "Бой! Вы нанесли %d урона. Монстр нанес вам %d урона.", dmg_to_monster, dmg_to_player);
        
        if (ent->hp <= 0) {
            ent->is_alive = 0;
            int gold_reward = 10 * depth;
            p->gold += gold_reward;
            
            // Награда опытом за монстра
            addExperience(p, 15); 
            
            sprintf(last_event, "Монстр побежден! Вы получили %d золота и 15 опыта!", gold_reward);
        }
    }
}