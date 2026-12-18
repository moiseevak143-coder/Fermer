#include "map.h"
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
                else {
                    m->grid[y][x] = FLOOR;
                }
            }
        }
    }

    // Ставим героя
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