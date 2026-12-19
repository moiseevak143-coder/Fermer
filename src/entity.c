#define _CRT_SECURE_NO_WARNINGS
#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Внешняя функция для получения названия предмета 
extern const char* get_item_name(int id);

// Генерация массива сущностей на этаже
void generate_entities(struct Map* m, struct EntityArray* ea, int depth) {
    ea->count = 0;
    ea->items = (struct Entity*)malloc(MAX_ENTITIES * sizeof(struct Entity));
    if (!ea->items) {
        printf("Ошибка выделения памяти под сущности!\n");
        exit(1);
    }

    // Проходим по карте и заменяем T, R на сущности, а также ставим +, M, r
    for (int y = 1; y < m->height - 1; y++) {
        for (int x = 1; x < m->width - 1; x++) {
            char c = m->grid[y][x];
            if (c == TREE || c == ROCK) {
                if (ea->count >= MAX_ENTITIES) continue;
                struct Entity* e = &ea->items[ea->count];
                e->x = x;
                e->y = y;
                e->is_alive = 1;
                if (c == TREE) {
                    e->type = ENT_TREE;
                    e->symbol = TREE;
                    e->max_hp = ENTITY_TREE_HP * depth;
                    e->hp = e->max_hp;
                    e->attack = 0;
                    e->drop_item_id = 1; // Дерево
                }
                else {
                    e->type = ENT_ROCK;
                    e->symbol = ROCK;
                    e->max_hp = ENTITY_ROCK_HP * depth;
                    e->hp = e->max_hp;
                    e->attack = 0;
                    e->drop_item_id = 2; // Камень
                }
                ea->count++;
            }
        }
    }

    // Аптечки (+), монстры (M), зверьки (r) — случайно на свободных клетках
    int specials = 5 + depth; // количество особых сущностей
    for (int i = 0; i < specials; i++) {
        int x = 1 + rand() % (m->width - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->grid[y][x] != FLOOR) continue;
        if (ea->count >= MAX_ENTITIES) break;

        struct Entity* e = &ea->items[ea->count];
        e->x = x;
        e->y = y;
        e->is_alive = 1;

        int r = rand() % 100;
        if (r < 30) {
            e->type = ENT_HEAL;
            e->symbol = '+';
            e->max_hp = 1;
            e->hp = 1;
            e->attack = 0;
            e->drop_item_id = 0;
        }
        else if (r < 70) {
            e->type = ENT_MONSTER;
            e->symbol = 'M';
            e->max_hp = ENTITY_MONSTER_HP * depth;
            e->hp = e->max_hp;
            e->attack = ENTITY_MONSTER_ATTACK * depth;
            e->drop_item_id = 2; // трофей — камень
        }
        else {
            e->type = ENT_BUNNY;
            e->symbol = 'r';
            e->max_hp = 3;
            e->hp = 3;
            e->attack = 0;
            e->drop_item_id = 3; // семена/ценный ресурс
        }
        ea->count++;

        // Сразу рисуем символ на карте
        m->grid[y][x] = e->symbol;
    }
}

// Освобождение памяти под сущности
void free_entities(struct EntityArray* ea) {
    if (!ea || !ea->items) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void*)ea->items);
    free(ea->items);
    ea->items = NULL;
    ea->count = 0;
}

// Поиск сущности по координатам
int find_entity_at(struct EntityArray* ea, int x, int y) {
    for (int i = 0; i < ea->count; i++) {
        if (ea->items[i].is_alive && ea->items[i].x == x && ea->items[i].y == y) {
            return i;
        }
    }
    return -1;
}

// Вариант 4: зверьки убегают от игрока (радиус 3)
void update_bunnies(struct Map* m, struct Player* p, struct EntityArray* ea) {
    for (int i = 0; i < ea->count; i++) {
        struct Entity* e = &ea->items[i];
        if (!e->is_alive || e->type != ENT_BUNNY) continue;

        int dx = e->x - p->x;
        int dy = e->y - p->y;
        int dist = abs(dx) + abs(dy);

        if (dist <= 3) {
            // Убегаем в противоположную от игрока сторону
            int nx = e->x;
            int ny = e->y;
            if (dx > 0) nx++;
            else if (dx < 0) nx--;
            if (dy > 0) ny++;
            else if (dy < 0) ny--;

            // Проверяем, можно ли туда шагнуть
            if (nx > 0 && nx < m->width - 1 && ny > 0 && ny < m->height - 1 &&
                m->grid[ny][nx] == FLOOR) {
                m->grid[e->y][e->x] = FLOOR;
                e->x = nx;
                e->y = ny;
                m->grid[ny][nx] = e->symbol;
            }
        }
    }
}

// Взаимодействие с сущностью (рубить, лечить, бой, ловить)
bool handle_entity_interaction(struct Map* m, struct Player* p, struct EntityArray* ea, int idx, char* last_event) {
    if (idx < 0 || idx >= ea->count) return false;
    struct Entity* e = &ea->items[idx];
    if (!e->is_alive) return false;

    if (e->type == ENT_TREE || e->type == ENT_ROCK) {
        int dmg = p->attack;
        e->hp -= dmg;
        sprintf(last_event, "Вы ударили %s на %d урона (прочность %d/%d)",
            e->type == ENT_TREE ? "дерево" : "камень", dmg, e->hp, e->max_hp);
        if (e->hp <= 0) {
            e->is_alive = 0;
            m->grid[e->y][e->x] = FLOOR;
            // Дроп в инвентарь
            int slot = -1;
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                if (p->inventory[i] == 0) { slot = i; break; }
            }
            if (slot == -1) {
                sprintf(last_event, "Рюкзак полон! Ресурс пропал.");
            }
            else {
                p->inventory[slot] = e->drop_item_id;
                sprintf(last_event, "Вы разрушили объект и получили: %s!", get_item_name(e->drop_item_id));
                p->stats.resources_gathered++;
            }
        }
        return true;
    }

    if (e->type == ENT_HEAL) {
        p->hp = p->max_hp;
        p->stamina = p->max_stamina;
        p->stats.heals_collected++;
        e->is_alive = 0;
        m->grid[e->y][e->x] = FLOOR;
        sprintf(last_event, "Вы восстановили HP и выносливость!");
        return true;
    }

    if (e->type == ENT_MONSTER) {
        // Бой: герой бьёт первым
        int dmg_to_monster = p->attack - (e->max_hp / 2);
        if (dmg_to_monster < 1) dmg_to_monster = 1;
        e->hp -= dmg_to_monster;
        if (dmg_to_monster > p->stats.max_damage_dealt) {
            p->stats.max_damage_dealt = dmg_to_monster;
        }
        sprintf(last_event, "Вы нанесли монстру %d урона (HP монстра: %d)", dmg_to_monster, e->hp);

        if (e->hp <= 0) {
            e->is_alive = 0;
            p->stats.monsters_defeated++;
            m->grid[e->y][e->x] = FLOOR;
            p->gold += 10 * e->max_hp / ENTITY_MONSTER_HP;
            sprintf(last_event, "Монстр побеждён! Получено золото.");
            return true;
        }

        // Ответный удар монстра
        int dmg_to_player = e->attack - (p->defense / 2);
        if (dmg_to_player < 1) dmg_to_player = 1;
        p->hp -= dmg_to_player;
        if (dmg_to_player > p->stats.max_damage_taken) {
            p->stats.max_damage_taken = dmg_to_player;
        }
        sprintf(last_event, "Монстр ударил вас на %d урона (ваше HP: %d)", dmg_to_player, p->hp);
        return true;
    }

    if (e->type == ENT_BUNNY) {
        // Ловля зверька
        e->is_alive = 0;
        m->grid[e->y][e->x] = FLOOR;
        p->gold += 25;
        // Даём ценный ресурс
        int slot = -1;
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (p->inventory[i] == 0) { slot = i; break; }
        }
        if (slot != -1) {
            p->inventory[slot] = e->drop_item_id;
            sprintf(last_event, "Вы поймали зверька! Получено 25 золота и %s!", get_item_name(e->drop_item_id));
        }
        else {
            sprintf(last_event, "Вы поймали зверька! Получено 25 золота (рюкзак полон).");
        }
        return true;
    }

    return false;
}