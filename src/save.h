#ifndef SAVE_H
#define SAVE_H

#include "player.h"

// Сохранение в текстовый файл
void save_player_text(struct Player* p, int day, int hour, const char* filename);

// Загрузка из текстового файла
bool load_player_text(struct Player** p, int* day, int* hour, const char* filename);

// Сохранение в бинарный файл (вариант 9)
void save_player_bin(struct Player* p, int day, int hour, const char* filename);

// Загрузка из бинарного файла (вариант 9)
bool load_player_bin(struct Player** p, int* day, int* hour, const char* filename);

// Сравнение размеров файлов (вариант 9)
void compare_save_sizes(const char* text_file, const char* bin_file);

#endif // SAVE_H