#include "player.h"

struct Player* createPlayer(void) {
    struct Player *p = (struct Player*)malloc(sizeof(struct Player));
    if (!p) return NULL;

    getValidatedString(p->name, MAX_NAME_LEN, "Введите имя фермера: ");
    p->max_hp = 100; p->hp = 100;
    p->max_stamina = 50; p->stamina = 50;
    p->gold = 50;
    p->x = 0; p->y = 0;
    
    p->attack = 5;
    p->defense = 2;
    p->exp = 0;
    p->level = 1;

    int start_inv[INVENTORY_SIZE] = {1, 2, 1, 3, 2, 1, 4, 2, 3, 0};
    memcpy(p->inventory, start_inv, sizeof(start_inv));

    p->lantern.oil = 50;
    p->lantern.max_oil = 100;
    p->lantern.mode = LIGHT_OFF;

    printf("Персонаж %s успешно создан!\n", p->name);
    return p;
}

void destroyPlayer(struct Player **p) {
    if (*p != NULL) {
        printf("Память структуры по адресу %p освобождена\n", (void*)*p);
        free(*p);
        *p = NULL;
    }
}

void addExperience(struct Player *p, int amount) {
    p->exp += amount;
    
    // Проверяем: level * 20. Для 1 уровня это 1 * 20 = 20 опыта. Для 2 уровня 2 * 20 = 40 опыта.
    int exp_needed = p->level * 20; 
    
    // Цикл while нужен на случай, если игрок получил сразу много опыта (например, 50),
    // и этого хватит на повышение сразу двух уровней.
    while (p->exp >= exp_needed) {
        p->exp -= exp_needed; // Вычитаем потраченный опыт
        p->level++;           // Повышаем уровень
        
        // Улучшаем характеристики
        p->max_hp += 10;
        p->hp = p->max_hp; // Полное восстановление
        p->stamina = p->max_stamina;
        p->attack += 2;
        p->defense += 1;
        
        printf("\n*** ПОЗДРАВЛЯЕМ! ВЫ ДОСТИГЛИ %d УРОВНЯ! ***\n", p->level);
        printf("Макс. HP +10, Атака +2, Защита +1. Здоровье восстановлено!\n");
        
        // Пересчитываем опыт для следующего уровня
        exp_needed = p->level * 20; 
    }
}

void buyLanternOil(struct Player *p) {
    printf("\n=== МАГАЗИН МАСЛА ===\n");
    printf("У вас %d золота. 1 ед. масла стоит 1 золото.\n", p->gold);
    printf("В фонаре: %d/%d\n", p->lantern.oil, p->lantern.max_oil);
    if (p->lantern.oil >= p->lantern.max_oil) { printf("Фонарь полон!\n"); return; }
    printf("Сколько купить? (0 - отмена): ");
    int amount = getValidatedInput();
    if (amount <= 0) return;
    if (amount > p->gold) { printf("Недостаточно золота!\n"); return; }
    if (p->lantern.oil + amount > p->lantern.max_oil) { printf("Столько не влезет!\n"); return; }
    p->gold -= amount;
    p->lantern.oil += amount;
    printf("Куплено %d ед. Остаток золота: %d\n", amount, p->gold);
}

void printPlayerCard(struct Player *p, int day, int hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("\n=== КАРТОЧКА ПЕРСОНАЖА ===\n");
    printf("Имя: %s (Уровень %d, Опыт: %d/%d)\n", p->name, p->level, p->exp, p->level * 20);
    printf("Время: День %d, %02d:00\n", day, hour);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    printf("Атака: %d | Защита: %d\n", p->attack, p->defense);
    printf("Фонарь: Масло %d/%d\n", p->lantern.oil, p->lantern.max_oil);
    showInventory(p, item_names);
}

void showInventory(struct Player *p, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("\n=== ИНВЕНТАРЬ ===\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) printf("Слот %d: [%d] - %s\n", i, p->inventory[i], getItemName(p->inventory[i], item_names));
    printf("=================\n");
}

void putItemInSlot(struct Player *p, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("Индекс слота (0-%d): ", INVENTORY_SIZE - 1);
    int slot = getValidatedInput();
    if (slot < 0 || slot >= INVENTORY_SIZE) { printf("Ошибка!\n"); return; }
    
    printf("ID предмета (0-%d): ", MAX_ITEM_ID);
    int id = getValidatedInput();
    if (id < 0 || id > MAX_ITEM_ID) { printf("Ошибка!\n"); return; }
    
    p->inventory[slot] = id;
    printf("Предмет \"%s\" помещён в слот %d.\n", getItemName(id, item_names), slot);
}

void throwItemFromSlot(struct Player *p, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("Индекс слота (0-%d): ", INVENTORY_SIZE - 1);
    int slot = getValidatedInput();
    if (slot < 0 || slot >= INVENTORY_SIZE) { printf("Ошибка!\n"); return; }
    
    if (p->inventory[slot] != EMPTY_SLOT) {
        printf("Предмет \"%s\" выброшен.\n", getItemName(p->inventory[slot], item_names));
        p->inventory[slot] = EMPTY_SLOT;
    } else printf("Слот уже пуст.\n");
}

void invertInventory(struct Player *p, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    for (int i = 0, j = INVENTORY_SIZE - 1; i < j; i++, j--) {
        int temp = p->inventory[i]; p->inventory[i] = p->inventory[j]; p->inventory[j] = temp;
    }
    printf("Инвентарь перевёрнут!\n");
    showInventory(p, item_names);
}

void searchItemByName(struct Player *p, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    char name[MAX_NAME_LEN];
    getValidatedString(name, MAX_NAME_LEN, "Введите название предмета: ");
    int id = findItemIdByName(name, item_names);
    if (id < 0) { printf("Предмет \"%s\" не найден в каталоге.\n", name); return; }
    
    printf("ID предмета = %d. Найден в слотах: ", id);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == id) { printf("%d ", i); found++; }
    }
    printf(found > 0 ? "\n" : "нет\n");
}
