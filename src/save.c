#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ТЕКСТОВАЯ СЕРИАЛИЗАЦИЯ

void save_player_text(struct Player* p, int day, int hour, const char* filename) {
    FILE* f = fopen(filename, "w");
    if (!f) {
        printf("Ошибка: не удалось открыть файл %s для записи!\n", filename);
        return;
    }

    fprintf(f, "NAME %s\n", p->name);
    fprintf(f, "STATS %d %d %d %d\n", p->hp, p->max_hp, p->stamina, p->max_stamina);
    fprintf(f, "COMBAT %d %d %d\n", p->attack, p->defense, p->gold);
    fprintf(f, "POS %d %d\n", p->x, p->y);
    fprintf(f, "MAPS %d\n", p->maps_drawn);
    fprintf(f, "TIME %d %d\n", day, hour);

    fprintf(f, "INVENTORY");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, " %d", p->inventory[i]);
    }
    fprintf(f, "\n");

    fprintf(f, "STATS_DATA %d %d %d %d %d %d %d %.2f %.2f\n",
        p->stats.total_steps,
        p->stats.resources_gathered,
        p->stats.heals_collected,
        p->stats.monsters_defeated,
        p->stats.max_depth,
        p->stats.max_damage_dealt,
        p->stats.max_damage_taken,
        p->stats.min_floor_time,
        p->stats.total_play_time);

    fclose(f);
    printf("Персонаж сохранён в текстовый файл %s\n", filename);
}

bool load_player_text(struct Player** p, int* day, int* hour, const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("Ошибка: файл сохранения %s не найден!\n", filename);
        return false;
    }

    struct Player* np = (struct Player*)malloc(sizeof(struct Player));
    if (!np) {
        printf("Ошибка выделения памяти!\n");
        fclose(f);
        return false;
    }
    memset(np, 0, sizeof(struct Player));

    char tag[32];
    while (fscanf(f, "%31s", tag) == 1) {
        if (strcmp(tag, "NAME") == 0) {
            fscanf(f, "%31s", np->name);
        }
        else if (strcmp(tag, "STATS") == 0) {
            fscanf(f, "%d %d %d %d", &np->hp, &np->max_hp, &np->stamina, &np->max_stamina);
        }
        else if (strcmp(tag, "COMBAT") == 0) {
            fscanf(f, "%d %d %d", &np->attack, &np->defense, &np->gold);
        }
        else if (strcmp(tag, "POS") == 0) {
            fscanf(f, "%d %d", &np->x, &np->y);
        }
        else if (strcmp(tag, "MAPS") == 0) {
            fscanf(f, "%d", &np->maps_drawn);
        }
        else if (strcmp(tag, "TIME") == 0) {
            fscanf(f, "%d %d", day, hour);
        }
        else if (strcmp(tag, "INVENTORY") == 0) {
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                fscanf(f, "%d", &np->inventory[i]);
            }
        }
        else if (strcmp(tag, "STATS_DATA") == 0) {
            fscanf(f, "%d %d %d %d %d %d %d %lf %lf",
                &np->stats.total_steps,
                &np->stats.resources_gathered,
                &np->stats.heals_collected,
                &np->stats.monsters_defeated,
                &np->stats.max_depth,
                &np->stats.max_damage_dealt,
                &np->stats.max_damage_taken,
                &np->stats.min_floor_time,
                &np->stats.total_play_time);
        }
    }
    fclose(f);

    if (*p) {
        destroy_player(*p);
    }
    *p = np;
    printf("Персонаж загружен из текстового файла %s\n", filename);
    return true;
}

// БИНАРНАЯ СЕРИАЛИЗАЦИЯ (вариант 9)

void save_player_bin(struct Player* p, int day, int hour, const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (!f) {
        printf("Ошибка: не удалось открыть файл %s для записи!\n", filename);
        return;
    }

    // Записываем структуру целиком (без указателей внутри — их нет)
    fwrite(p, sizeof(struct Player), 1, f);
    fwrite(&day, sizeof(int), 1, f);
    fwrite(&hour, sizeof(int), 1, f);

    fclose(f);
    printf("Персонаж сохранён в бинарный файл %s\n", filename);
}

bool load_player_bin(struct Player** p, int* day, int* hour, const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        printf("Ошибка: бинарный файл %s не найден!\n", filename);
        return false;
    }

    struct Player* np = (struct Player*)malloc(sizeof(struct Player));
    if (!np) {
        printf("Ошибка выделения памяти!\n");
        fclose(f);
        return false;
    }

    size_t read1 = fread(np, sizeof(struct Player), 1, f);
    size_t read2 = fread(day, sizeof(int), 1, f);
    size_t read3 = fread(hour, sizeof(int), 1, f);
    fclose(f);

    if (read1 != 1 || read2 != 1 || read3 != 1) {
        printf("Ошибка: повреждённый бинарный файл!\n");
        free(np);
        return false;
    }

    if (*p) {
        destroy_player(*p);
    }
    *p = np;
    printf("Персонаж загружен из бинарного файла %s\n", filename);
    return true;
}

// СРАВНЕНИЕ РАЗМЕРОВ ФАЙЛОВ (вариант 9)

void compare_save_sizes(const char* text_file, const char* bin_file) {
    FILE* ft = fopen(text_file, "rb");
    FILE* fb = fopen(bin_file, "rb");
    long size_t = 0, size_b = 0;

    if (ft) {
        fseek(ft, 0, SEEK_END);
        size_t = ftell(ft);
        fclose(ft);
    }
    if (fb) {
        fseek(fb, 0, SEEK_END);
        size_b = ftell(fb);
        fclose(fb);
    }

    printf("\n--- Сравнение размеров сохранений ---\n");
    printf("Текстовый файл (%s): %ld байт\n", text_file, size_t);
    printf("Бинарный файл (%s): %ld байт\n", bin_file, size_b);
}