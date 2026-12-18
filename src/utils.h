#ifndef UTILS_H
#define UTILS_H

#include "player.h"

// Работа с файлами
void load_item_catalog(void);
void save_diary(struct Player* p, int day, int hour);
void process_bulletin_board(int current_day, struct Player* p);

// Время
void advance_time(int* day, int* hour, int hours_to_add);

// Ввод (защита от дурака)
int safe_input_int(int min, int max, const char* prompt);
void clear_input_buffer(void);

#endif // UTILS_H