#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "map.h"

// Константы для сущностей
#define MAX_ENTITIES 200          // максимум сущностей на этаже
#define ENTITY_TREE_HP 10
#define ENTITY_ROCK_HP 15
#define ENTITY_MONSTER_HP 20
#define ENTITY_MONSTER_ATTACK 4
#define ENTITY_DROP_CHANCE 50     // шанс дропа трофея с монстра (%)

// Типы сущностей
enum EntityType {
    ENT_TREE = 0,     // дерево
    ENT_ROCK,         // камень
    ENT_HEAL,         // аптечка/ягода
    ENT_MONSTER,      // монстр
    ENT_BUNNY         // пугливый зверёк (вариант 4)
};

// Структура сущности
struct Entity {
    enum EntityType type;
    char symbol;          // 'T', 'R', '+', 'M', 'r'
    int x, y;             // координаты на карте
    int hp, max_hp;       // прочность/здоровье
    int attack;           // урон (0 для мирных)
    int drop_item_id;     // ID предмета, который упадёт в рюкзак
    int is_alive;         // 1 — жив, 0 — уничтожен
};

// Массив сущностей этажа
struct EntityArray {
    struct Entity* items;
    int count;
};

// Прототипы функций
void generate_entities(struct Map* m, struct EntityArray* ea, int depth);
void free_entities(struct EntityArray* ea);
int find_entity_at(struct EntityArray* ea, int x, int y);
void update_bunnies(struct Map* m, struct Player* p, struct EntityArray* ea);
bool handle_entity_interaction(struct Map* m, struct Player* p, struct EntityArray* ea, int idx, char* last_event);

#endif // ENTITY_H