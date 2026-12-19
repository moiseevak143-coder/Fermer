#ifndef PLAYER_H
#define PLAYER_H
#define HOURS_PER_DAY 24

#include <stdbool.h>

// Константы
#define MAX_NAME_LEN 32
#define INVENTORY_SIZE 10
#define MAX_ITEMS 10
#define MAX_ITEM_NAME_LEN 32

// Пункты меню (enum)
enum MenuOption {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER,
    MENU_CARD,
    MENU_TIME,
    MENU_INVENTORY,
    MENU_ADD_ITEM,
    MENU_DROP_ITEM,
    MENU_CLEAR_ITEMS,
    MENU_FIND_ITEM,
    MENU_SAVE_DIARY,
    MENU_BULLETIN,
    MENU_ADVENTURE,
    MENU_SELL_MAPS    // для варианта 6: продажа карт
};

// Структура статистики 
struct Stats {
    int total_steps;              // общее количество шагов в походах
    int resources_gathered;       // добыто ресурсов (деревья, камни)
    int heals_collected;          // собрано аптечек (+)
    int monsters_defeated;        // побеждено монстров (M)
    int max_depth;                // максимальный достигнутый этаж
    int max_damage_dealt;         // максимальный нанесённый урон за удар
    int max_damage_taken;         // максимальный полученный урон за удар
    double min_floor_time;        // рекорд скорости этажа (в секундах, 0 = нет рекорда)
    double total_play_time;       // суммарное реальное время в игре (секунды)
};

// Структура игрока
struct Player {
    char name[MAX_NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;
    int inventory[INVENTORY_SIZE];
    int maps_drawn;    // сколько карт зарисовано за походы
    int attack;     // базовая сила удара/добычи
    int defense;    // защита
    char under_hero;
    struct Stats stats;
};

// Прототипы функций игрока
struct Player* create_player(void);
void destroy_player(struct Player* p);

#endif // PLAYER_H