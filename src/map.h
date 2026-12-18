#ifndef MAP_H
#define MAP_H

#include "player.h"  // чтобы видеть struct Player

// Константы для карты
#define MAP_MIN_SIZE 5
#define MAP_MAX_SIZE 30
#define WALL '#'
#define FLOOR '.'
#define TREE 'T'
#define ROCK 'R'
#define ICE '~'
#define HERO '@'
#define STAIRS_DOWN 'D'
#define STAIRS_UP 'U'

// Перечисления (enum), Биомы
enum Biome {
    BIOME_FOREST = 0,      // Редколесье
    BIOME_SWAMP,           // Топь
    BIOME_RUINS,           // Каменные руины
    BIOME_CRYSTAL_CAVE     // Кристальная пещера
};

// Информация о биоме
struct MapInfo {
    enum Biome biome;
    int obstacle_percent;   // процент препятствий
    int gold_multiplier;    // множитель золота
    char name[32];          // название биома для вывода
};

// Структура карты
struct Map {
    char** grid;            // двумерный динамический массив
    int width;
    int height;
    int depth;              // счётчик этажей
    struct MapInfo info;    // информация о биоме
};

// Прототипы функций для карты
char** alloc_map(int height, int width);
void free_map(char** map, int height);
void generate_biome(struct MapInfo* info);
void generate_map(struct Map* m, struct Player* p);
void print_map(struct Map* m);
bool is_walkable(char cell);
int move_hero(struct Map* m, struct Player* p, char dir);

#endif // MAP_H