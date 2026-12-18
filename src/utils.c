#define _CRT_SECURE_NO_WARNINGS
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Глобальный массив названий предметов 
char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN];

// Загрузка каталога названий предметов из items.txt
void load_item_catalog(void) {
    FILE* file = fopen("items.txt", "r");
    if (!file) {
        printf("Ошибка: не удалось открыть файл 'items.txt'.\nИспользуем стандартные названия.\n");
        strcpy(item_names[0], "Empty");
        strcpy(item_names[1], "Wood");
        strcpy(item_names[2], "Stone");
        strcpy(item_names[3], "Seeds");
        strcpy(item_names[4], "Water");
        strcpy(item_names[5], "Food");
        strcpy(item_names[6], "Tool");
        strcpy(item_names[7], "Hoe");
        strcpy(item_names[8], "Apple");
        strcpy(item_names[9], "Flower");
        return;
    }
    int id = 0;
    while (id < MAX_ITEMS && fscanf(file, "%31s", item_names[id]) == 1) {
        id++;
    }
    fclose(file);

    printf("\n--- Каталог загружен ---\n");
    for (int i = 0; i < MAX_ITEMS; i++) {
        printf("ID %d: [%s]\n", i, item_names[i]);
    }
}

// Запись дневника 
void save_diary(struct Player* p, int day, int hour) {
    FILE* file = fopen("diary.txt", "a");
    if (!file) {
        printf("Ошибка: не удалось открыть файл diary.txt\n");
        return;
    }
    fprintf(file, "--- Запись фермы ---\n");
    fprintf(file, "Фермер: %s\n", p->name);
    fprintf(file, "Время: День %d, %02d:00\n", day, hour);
    fprintf(file, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(file, "  Слот %d: [%d] (%s)\n", i, p->inventory[i], item_names[p->inventory[i]]);
    }
    fprintf(file, "\n");
    fclose(file);
    printf("Дневник сохранён в файл diary.txt\n");
}

// Доска объявлений 
void process_bulletin_board(int current_day, struct Player* p) {
    FILE* in = fopen("input.txt", "r");
    if (!in) {
        printf("Ошибка: не найден файл input.txt\n");
        return;
    }
    FILE* out = fopen("output.txt", "w");
    if (!out) {
        printf("Ошибка: не удалось создать output.txt\n");
        fclose(in);
        return;
    }

    printf("\n--- Активные квесты (День %d) ---\n", current_day);
    fprintf(out, "--- Активные квесты (День %d) ---\n", current_day);

    char line[128];
    while (fgets(line, sizeof(line), in)) {
        int quest_day;
        char customer[32];
        char item_name[32];
        int reward;
        int parsed = sscanf(line, "%d | %31[^|] | %31[^|] | %d",
            &quest_day, customer, item_name, &reward);
        if (parsed != 4) continue;

        size_t clen = strlen(customer);
        if (clen > 0 && customer[clen - 1] == ' ') customer[clen - 1] = '\0';
        size_t ilen = strlen(item_name);
        if (ilen > 0 && item_name[ilen - 1] == ' ') item_name[ilen - 1] = '\0';

        if (quest_day > current_day) continue;

        bool has_item = false;
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (strcmp(item_names[p->inventory[i]], item_name) == 0) {
                has_item = true;
                break;
            }
        }

        if (has_item) {
            printf("%s | %s | %d [ГОТОВО К СДАЧЕ]\n", customer, item_name, reward);
            fprintf(out, "%s | %s | %d [ГОТОВО К СДАЧЕ]\n", customer, item_name, reward);
        }
        else {
            printf("%s | %s | %d [В ПРОЦЕССЕ]\n", customer, item_name, reward);
            fprintf(out, "%s | %s | %d [В ПРОЦЕССЕ]\n", customer, item_name, reward);
        }
    }

    printf("\n");
    fprintf(out, "\n");
    fclose(in);
    fclose(out);
    printf("Результат также сохранён в output.txt\n");
}

// Продвижение времени 
void advance_time(int* day, int* hour, int hours_to_add) {
    *hour += hours_to_add;
    while (*hour >= HOURS_PER_DAY) {
        *hour -= HOURS_PER_DAY;
        (*day)++;
    }
}

// Очистка буфера ввода
void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// Безопасный ввод целого числа (защита от дурака)
int safe_input_int(int min, int max, const char* prompt) {
    int value;
    printf("%s", prompt);
    while (scanf("%d", &value) != 1 || value < min || value > max) {
        clear_input_buffer();
        printf("Ошибка ввода. Введите число от %d до %d: ", min, max);
    }
    clear_input_buffer();
    return value;
}