#define _CRT_SECURE_NO_WARNINGS
#include "map.h"
#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Выделение памяти под карту
char** alloc_map(int height, int width) {
    char** map = (char**)malloc(height * sizeof(char*));
    if (!map) {
        printf("Ошибка выделения памяти!\n");
        exit(1);
    }
    for (int i = 0; i < height; i++) {
        map[i] = (char*)malloc(width * sizeof(char));
        if (!map[i]) {
            printf("Ошибка выделения памяти!\n");
            exit(1);
        }
    }
    return map;
}

// Освобождение памяти
void free_map(char** map, int height) {
    if (!map) return;
    for (int i = 0; i < height; i++) {
        free(map[i]);
    }
    free(map);
}

// Выбор случайного биома 
void generate_biome(struct MapInfo* info) {
    int r = rand() % 4;
    switch (r) {
    case 0:
        info->biome = BIOME_FOREST;
        info->obstacle_percent = 20;
        info->gold_multiplier = 1;
        strcpy(info->name, "Редколесье");
        break;
    case 1:
        info->biome = BIOME_SWAMP;
        info->obstacle_percent = 30;
        info->gold_multiplier = 1;
        strcpy(info->name, "Топь");
        break;
    case 2:
        info->biome = BIOME_RUINS;
        info->obstacle_percent = 25;
        info->gold_multiplier = 2;
        strcpy(info->name, "Каменные руины");
        break;
    case 3:
        info->biome = BIOME_CRYSTAL_CAVE;
        info->obstacle_percent = 15;
        info->gold_multiplier = 3;
        strcpy(info->name, "Кристальная пещера");
        break;
    }
}

// Генерация карты с учётом биома
void generate_map(struct Map* m, struct Player* p) {
    m->height = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    m->width = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    m->grid = alloc_map(m->height, m->width);
    m->depth = 1;

    generate_biome(&m->info);

    // Заполняем карту
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1) {
                m->grid[y][x] = WALL;
            }
            else {
                int r = rand() % 100;
                if (r < m->info.obstacle_percent) {
                    if (m->info.biome == BIOME_FOREST) m->grid[y][x] = TREE;
                    else if (m->info.biome == BIOME_RUINS) m->grid[y][x] = ROCK;
                    else m->grid[y][x] = TREE;
                }
                else if (r < m->info.obstacle_percent + 15) {
                    m->grid[y][x] = ICE;
                }
                else {
                    m->grid[y][x] = FLOOR;
                }
            }
        }
    }

    // Ставим героя (только внутри, не на границе)
    int placed = 0;
    while (!placed) {
        int x = 1 + rand() % (m->width - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->grid[y][x] == FLOOR) {
            m->grid[y][x] = HERO;
            p->x = x;
            p->y = y;
            placed = 1;
        }
    }

    // Лестница вверх U — рядом с героем
    int dirs[4][2] = { { -1, 0 },{ 1, 0 },{ 0, -1 },{ 0, 1 } };
    int u_placed = 0;
    while (!u_placed) {
        int d = rand() % 4;
        int ux = p->x + dirs[d][1];
        int uy = p->y + dirs[d][0];
        if (ux > 0 && ux < m->width - 1 && uy > 0 && uy < m->height - 1 && m->grid[uy][ux] == FLOOR) {
            m->grid[uy][ux] = STAIRS_UP;
            u_placed = 1;
        }
    }

    // Лестница вниз D — в случайном свободном месте
    int d_placed = 0;
    while (!d_placed) {
        int x = 1 + rand() % (m->width - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->grid[y][x] == FLOOR) {
            m->grid[y][x] = STAIRS_DOWN;
            d_placed = 1;
        }
    }

    // Под героем — пол
    p->under_hero = FLOOR;

    // Создаём массив сущностей для этажа
    m->entities = (struct EntityArray*)malloc(sizeof(struct EntityArray));
    if (m->entities) {
        generate_entities(m, m->entities, m->depth);
    }
}

// Отрисовка карты
void print_map(struct Map* m) {
    printf("\nБиом: %s | Этаж: %d\n", m->info.name, m->depth);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            putchar(m->grid[y][x]);
        }
        putchar('\n');
    }
    printf("\n");
}

// Проверка проходимости
bool is_walkable(char cell) {
    return cell != WALL && cell != TREE && cell != ROCK;
}

int move_hero(struct Map* m, struct Player* p, char dir) {
    int nx = p->x;
    int ny = p->y;

    switch (dir) {
    case 'w': case 'W': ny--; break;
    case 's': case 'S': ny++; break;
    case 'a': case 'A': nx--; break;
    case 'd': case 'D': nx++; break;
    case 'q': case 'Q':
        if (p->under_hero == STAIRS_UP) return -1;
        printf("Выход домой работает только на лестнице вверх (U)!\n");
        return 0;
    default: return 0;
    }

    // ЖЁСТКАЯ проверка границ ДО любого обращения к массиву
    if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height) {
        printf("За границей карты!\n");
        return 0;
    }
    if (!is_walkable(m->grid[ny][nx])) {
        printf("Туда нельзя пройти!\n");
        return 0;
    }

    char target = m->grid[ny][nx];

    // Возвращаем под героя то, что там было
    m->grid[p->y][p->x] = p->under_hero;
    m->grid[ny][nx] = HERO;
    p->x = nx;
    p->y = ny;
    p->under_hero = target;

    // Скольжение по льду
    while (p->under_hero == ICE) {
        int sx = p->x;
        int sy = p->y;
        switch (dir) {
        case 'w': case 'W': sy--; break;
        case 's': case 'S': sy++; break;
        case 'a': case 'A': sx--; break;
        case 'd': case 'D': sx++; break;
        }

        if (sx < 0 || sx >= m->width || sy < 0 || sy >= m->height) {
            printf("Вы скользите и чуть не вылетели за край!\n");
            break;
        }
        if (!is_walkable(m->grid[sy][sx])) {
            printf("Вы врезались в препятствие и остановились.\n");
            break;
        }

        char next = m->grid[sy][sx];
        m->grid[p->y][p->x] = p->under_hero;
        m->grid[sy][sx] = HERO;
        p->x = sx;
        p->y = sy;
        p->under_hero = next;
        printf("Вы скользите по льду...\n");
    }

    if (p->under_hero == STAIRS_DOWN) {
        printf("Вы нашли лестницу вниз!\n");
        return 2;
    }

    return 1;
}
// Генерация сущностей для карты 
void generate_entities_for_map(struct Map* m, int depth) {
    if (!m->entities) {
        m->entities = (struct EntityArray*)malloc(sizeof(struct EntityArray));
    }
    if (m->entities) {
        // Если уже были сущности — освобождаем
        if (m->entities->items) {
            free_entities(m->entities);
        }
        generate_entities(m, m->entities, depth);
    }
}

// Освобождение сущностей карты
void free_map_entities(struct Map* m) {
    if (m->entities) {
        free_entities(m->entities);
        free(m->entities);
        m->entities = NULL;
    }
}