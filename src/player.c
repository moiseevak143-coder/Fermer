#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Создание игрока (выделение динамической памяти)
struct Player* create_player(void) {
    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (!p) {
        printf("Ошибка выделения памяти под игрока!\n");
        exit(1);
    }

    printf("Введите имя персонажа: ");
    fgets(p->name, MAX_NAME_LEN, stdin);
    size_t len = strlen(p->name);
    if (len > 0 && p->name[len - 1] == '\n')
        p->name[len - 1] = '\0';

    p->max_hp = 100;
    p->hp = 100;
    p->max_stamina = 50;
    p->stamina = 50;
    p->gold = 0;
    p->x = 0;
    p->y = 0;
    p->maps_drawn = 0;
    p->attack = 5;
    p->defense = 2;
    memset(&p->stats, 0, sizeof(struct Stats));
    p->stats.min_floor_time = 0;
    p->under_hero = '.';

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        p->inventory[i] = 0;
    }

    printf("Персонаж %s создан! Адрес: %p\n", p->name, (void*)p);
    return p;
}

// Удаление игрока (освобождение памяти с отладочным сообщением)
void destroy_player(struct Player* p) {
    if (!p) return;
    printf("Память структуры по адресу %p освобождена\n", (void*)p);
    free(p);
}