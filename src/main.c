#include "map.h"
#include "save.h"
#include <time.h>
#include <string.h>

// Перечисление для пунктов меню
enum MenuAction {
    ACT_EXIT = 0,
    ACT_CREATE = 1,
    ACT_CARD = 2,
    ACT_INVENTORY = 3,
    ACT_PUT = 4,
    ACT_THROW = 5,
    ACT_INVERT = 6,
    ACT_SEARCH = 7,
    ACT_TIME_MENU = 8,
    ACT_DIARY = 9,
    ACT_NPC = 10,
    ACT_ADVENTURE = 11,
    ACT_BUY_OIL = 12,
    ACT_STATS = 13,
    ACT_SAVE = 14,
    ACT_LOAD = 15
};

void timeMenu(int *day, int *hour, struct Player *p) {
    printf("\n--- ВРЕМЯ И СОН ---\n");
    printf("1. Посмотреть на часы\n");
    printf("2. Ждать\n");
    printf("3. Спать\n");
    printf("Выбор: ");
    
    int choice = getValidatedInput();
    
    if (choice == 1) {
        printf("Текущее время: День %d, %02d:00\n", *day, *hour);
    } else if (choice == 2) {
        printf("Сколько часов ждать? ");
        int h = getValidatedInput();
        if (h <= 0) return;
        int target = *hour + h;
        if ((*hour < 2 && target >= 2) || (*hour >= 2 && target >= 26)) { 
            printf("Нельзя ждать до утра, нужно спать!\n"); return; 
        }
        *hour += h;
        if (*hour >= 24) { *day += *hour / 24; *hour %= 24; }
        printf("Время продвинулось. Теперь День %d, %02d:00\n", *day, *hour);
    } else if (choice == 3) {
        if (p == NULL) { printf("Сначала создайте персонажа!\n"); return; }
        (*day)++; *hour = 8;
        p->hp = p->max_hp; 
        p->stamina = p->max_stamina; 
        printf("Вы отдохнули. HP и Выносливость полностью восстановлены!\n"); 
    } else {
        printf("Неверный пункт меню!\n");
    }
}

int main(int argc, char *argv[]) {
    srand(time(NULL));
    int day = 1, hour = 8;
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    loadItemNames(item_names);

    struct Player *player = NULL; 
    int action = -1;

    // Обработка аргументов командной строки (Быстрая загрузка)
    if (argc > 1) {
        printf("Попытка авто-загрузки профиля из файла: %s\n", argv[1]);
        player = loadGame(&day, &hour, argv[1]);
        if (player) {
            printf("Профиль успешно загружен. Нажмите Enter, чтобы продолжить...");
            getchar();
        } else {
            printf("Не удалось загрузить файл. Нажмите Enter...");
            getchar();
        }
    }

    while (action != ACT_EXIT) {
        clearScreen();
        printf("=== ВЕСЁЛЫЙ ФЕРМЕР | День %d, %02d:00 ===\n", day, hour);
        
        if (player) {
            printf("Игрок: %s (Ур. %d) | HP: %d/%d | Золото: %d\n", player->name, player->level, player->hp, player->max_hp, player->gold);
        } else {
            printf("Игрок: НЕ СОЗДАН\n");
        }
        printf("--------------------------------------------------\n");
        
        printf("[1] Создать / пересоздать персонажа\n");
        printf("[2] Карточка персонажа\n");
        printf("[3] Инвентарь\n");
        printf("[4] Положить предмет\n");
        printf("[5] Выбросить предмет\n");
        printf("[6] Инверсия карманов\n");
        printf("[7] Поиск по названию\n");
        printf("[8] Время и сон\n");
        printf("[9] Записать дневник\n");
        printf("[10] Расшифровать записи (NPC)\n");
        printf("[11] Отправиться в приключение\n");
        printf("[12] Купить масло для фонаря\n");
        printf("--------------------------------------------------\n");
        printf("[13] Посмотреть статистику\n");
        printf("[14] Сохранить игру (save.txt)\n");
        printf("[15] Загрузить игру (save.txt)\n");
        printf("[0] Выход\n");
        printf("Выберите действие: ");
        
        action = getValidatedInput();

        
        if (((action >= 2 && action <= 12 && action != 8) || action == 20 || action == 21) && player == NULL) {
            printf("Сначала создайте или загрузите персонажа!\n");
            printf("Нажмите Enter..."); getchar();
            continue;
        }

        switch(action) {
            case ACT_CREATE:
                if (player != NULL) {
                    printf("Персонаж уже существует. Точно удалить? (1 - Да, 0 - Нет): ");
                    if (getValidatedInput() == 1) {
                        destroyPlayer(&player);
                        player = createPlayer();
                    }
                } else {
                    player = createPlayer();
                }
                break;
                
            case ACT_CARD: printPlayerCard(player, day, hour, item_names); break;
            case ACT_INVENTORY: showInventory(player, item_names); break;
            case ACT_PUT: putItemInSlot(player, item_names); break;
            case ACT_THROW: throwItemFromSlot(player, item_names); break;
            case ACT_INVERT: invertInventory(player, item_names); break;
            case ACT_SEARCH: searchItemByName(player, item_names); break;
            case ACT_TIME_MENU: timeMenu(&day, &hour, player); break;
            case ACT_DIARY: writeDiary(player->name, day, hour, player->inventory, item_names); break;
            case ACT_NPC: processNpcTemplate(player->name, day, player->inventory, item_names); break;
            case ACT_ADVENTURE: playAdventure(player, &day, &hour, item_names); break;
            case ACT_BUY_OIL: buyLanternOil(player); break;
            
            case ACT_STATS:
                showStats(player);
                break;
                
            case ACT_SAVE:
                saveGame(player, day, hour, "save.txt");
                break;
                
            case ACT_LOAD:
                if (player != NULL) {
                    printf("Удалить текущего персонажа и загрузить нового? (1-Да, 0-Нет): ");
                    if (getValidatedInput() == 1) {
                        destroyPlayer(&player);
                    } else {
                        break;
                    }
                }
                player = loadGame(&day, &hour, "save.txt");
                break;
                
            case ACT_EXIT:
                break;
                
            default: 
                printf("Неверный пункт.\n"); 
                break;
        }
        
        if (action != ACT_EXIT) { 
            printf("\nНажмите Enter для продолжения..."); 
            getchar(); 
        }
    }

    // Перед выходом очищаем память
    destroyPlayer(&player);
    return 0;
}
