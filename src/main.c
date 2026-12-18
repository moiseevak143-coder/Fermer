#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include "player.h"
#include "map.h"
#include "utils.h"

void adventure_mode(struct Player* p, int* day, int* hour);

void adventure_mode(struct Player* p, int* day, int* hour) {
    // Допуск к походу
    if (!p) {
        printf("Персонаж не создан!\n");
        return;
    }
    if (p->stamina <= 0) {
        printf("Нет выносливости для похода!\n");
        return;
    }
    if (*hour == 2) {
        printf("Уже 02:00 ночи, фермер должен спать!\n");
        return;
    }

    struct Map m;
    generate_map(&m, p);

    int maps_drawn_this_floor = 0; // зарисована ли карта на этом этаже

    // HUD
    printf("\n=== ПРИКЛЮЧЕНИЕ ===\n");
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
        p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m.depth, *hour);
    print_map(&m);

    char cmd;
    while (1) {
        printf("Движение (W/A/S/D), M — зарисовать карту, Q — выйти (на U): ");
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        if (scanf(" %c", &cmd) != 1) continue;

        if (cmd == 'm' || cmd == 'M') {
            if (maps_drawn_this_floor) {
                printf("Этаж уже зарисован!\n");
            }
            else if (p->stamina < 5) {
                printf("Не хватает выносливости для зарисовки (нужно 5)!\n");
            }
            else {
                p->stamina -= 5;
                p->maps_drawn++;
                maps_drawn_this_floor = 1;
                printf("Вы зарисовали этаж! Карт в коллекции: %d\n", p->maps_drawn);
            }
            continue;
        }

        int res = move_hero(&m, p, cmd);
        if (res == -1) {
            printf("Вы вышли домой!\n");
            free_map_entities(&m);
            free_map(m.grid, m.height);
            return;
        }

        if (res == 1) {
            // Расход стамины: в Топи — 2, иначе 1
            int cost = (m.info.biome == BIOME_SWAMP) ? 2 : 1;
            p->stamina -= cost;
            if (p->stamina < 0) p->stamina = 0;

            // Проверка обморока
            if (p->stamina == 0 || *hour == 2) {
                printf("Вы упали без сил! Спасатели доставили вас домой и забрали половину золота.\n");
                p->gold /= 2;
                free_map(m.grid, m.height);
                return;
            }
            print_map(&m);
        }
        else if (res == 2) {
            // Переход на новый этаж
            free_map_entities(&m);
            free_map(m.grid, m.height);
            generate_map(&m, p);
            m.depth++;

            // Расход стамины за этаж
            p->stamina -= 5;
            if (p->stamina < 0) p->stamina = 0;

            // Время +1 час
            (*hour)++;
            if (*hour >= HOURS_PER_DAY) {
                *hour -= HOURS_PER_DAY;
                (*day)++;
            }

            // Награда золотом
            int reward = BASE_GOLD * m.depth * m.info.gold_multiplier;
            p->gold += reward;
            printf("Вы спустились на этаж %d! Награда: %d золота.\n", m.depth, reward);

            maps_drawn_this_floor = 0; // на новом этаже можно зарисовать снова

            if (p->stamina == 0 || *hour == 2) {
                printf("Вы упали без сил! Спасатели доставили вас домой и забрали половину золота.\n");
                p->gold /= 2;
                free_map(m.grid, m.height);
                return;
            }
            print_map(&m);
        }

        // HUD после каждого шага
        printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
            p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m.depth, *hour);
    }
}

int main() {
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    struct Player* player = NULL;
    int current_day = 1;
    int current_hour = 8;

    load_item_catalog();

    while (1) {
        printf("\n--- Меню ---\n");
        printf("[0] Выход\n");
        printf("[1] Создать / пересоздать персонажа\n");
        printf("[2] Карточка персонажа\n");
        printf("[3] Время (часы, ждать, отдых)\n");
        printf("[4] Инвентарь\n");
        printf("[5] Дневник\n");
        printf("[6] Доска объявлений\n");
        printf("[7] Отправиться в приключение\n");
        printf("[8] Продать карты\n");
        printf("Выберите пункт меню: ");

        int choice;
        while (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("Ошибка ввода. Введите число: ");
        }
        clear_input_buffer();

        switch (choice) {
        case 0:
            if (player) destroy_player(player);
            printf("Выход из программы.\n");
            return 0;
        case 1:
            if (player) {
                printf("Персонаж уже создан. Удалить и создать нового? (1 - да, 0 - нет): ");
                int confirm;
                while (scanf("%d", &confirm) != 1 || (confirm != 0 && confirm != 1)) {
                    clear_input_buffer();
                    printf("Введите 1 или 0: ");
                }
                clear_input_buffer();
                if (confirm == 1) {
                    destroy_player(player);
                    player = NULL;
                }
                else {
                    break;
                }
            }
            player = create_player();
            break;
        case 2:
            if (!player) {
                printf("Персонаж ещё не создан!\n");
                break;
            }
            printf("\n--- Карточка персонажа ---\n");
            printf("Имя: %s\n", player->name);
            printf("HP: %d/%d\n", player->hp, player->max_hp);
            printf("Выносливость: %d/%d\n", player->stamina, player->max_stamina);
            printf("Золото: %d\n", player->gold);
            printf("Карт зарисовано: %d\n", player->maps_drawn);
            printf("Время: День %d, %02d:00\n", current_day, current_hour);
            printf("Инвентарь:\n");
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                printf("  Слот %d: [%d] (%s)\n", i, player->inventory[i], get_item_name(player->inventory[i]));
            }
            break;
        case 3: {
            printf("\n--- Время ---\n");
            printf("[1] Посмотреть на часы\n");
            printf("[2] Ждать (пропустить время)\n");
            printf("[3] Отдых (лечь спать)\n");
            printf("[0] Назад\n");
            printf("Выберите: ");
            int tchoice;
            while (scanf("%d", &tchoice) != 1) {
                clear_input_buffer();
                printf("Ошибка ввода. Введите число: ");
            }
            clear_input_buffer();

            if (tchoice == 1) {
                printf("Текущее время: День %d, %02d:00\n", current_day, current_hour);
            }
            else if (tchoice == 2) {
                printf("Сколько часов ждать? ");
                int h;
                while (scanf("%d", &h) != 1 || h < 1) {
                    clear_input_buffer();
                    printf("Введите положительное число часов: ");
                }
                clear_input_buffer();
                // Проверка: нельзя перейти через 02:00 ночи
                int new_hour = current_hour + h;
                int new_day = current_day;
                while (new_hour >= 24) {
                    new_hour -= 24;
                    new_day++;
                }
                // Если new_hour >= 2 и new_hour < 8 (ночь) — нельзя
                if (new_hour >= 2 && new_hour < 8) {
                    printf("Нельзя ждать до 02:00 ночи! Фермер должен спать.\n");
                }
                else {
                    current_hour = new_hour;
                    current_day = new_day;
                    printf("Вы прождали %d ч. Текущее время: День %d, %02d:00\n", h, current_day, current_hour);
                }
            }
            else if (tchoice == 3) {
                if (!player) {
                    printf("Персонаж не создан!\n");
                }
                else {
                    current_day++;
                    current_hour = 8;
                    player->hp = player->max_hp;
                    player->stamina = player->max_stamina;
                    printf("Вы отдохнули. День %d, 08:00. HP и выносливость восстановлены.\n", current_day);
                }
            }
            break;
        }
        case 4: {
            if (!player) {
                printf("Персонаж не создан!\n");
                break;
            }
            printf("\n--- Инвентарь ---\n");
            printf("[1] Посмотреть инвентарь\n");
            printf("[2] Положить предмет\n");
            printf("[3] Выбросить предмет\n");
            printf("[4] Очистить по ID\n");
            printf("[5] Найти по названию\n");
            printf("[0] Назад\n");
            printf("Выберите: ");
            int ichoice;
            while (scanf("%d", &ichoice) != 1) {
                clear_input_buffer();
                printf("Ошибка ввода. Введите число: ");
            }
            clear_input_buffer();

            if (ichoice == 1) {
                for (int i = 0; i < INVENTORY_SIZE; i++) {
                    printf("  Слот %d: [%d] (%s)\n", i, player->inventory[i], get_item_name(player->inventory[i]));
                }
            }
            else if (ichoice == 2) {
                int slot = safe_input_int(0, INVENTORY_SIZE - 1, "Введите индекс слота: ");
                int id = safe_input_int(0, MAX_ITEMS - 1, "Введите ID предмета: ");
                player->inventory[slot] = id;
                printf("Предмет с ID %d положен в слот %d.\n", id, slot);
            }
            else if (ichoice == 3) {
                int slot = safe_input_int(0, INVENTORY_SIZE - 1, "Введите индекс слота для очистки: ");
                player->inventory[slot] = 0;
                printf("Слот %d очищен.\n", slot);
            }
            else if (ichoice == 4) {
                int target = safe_input_int(0, MAX_ITEMS - 1, "Введите ID для очистки: ");
                int count = 0;
                for (int i = 0; i < INVENTORY_SIZE; i++) {
                    if (player->inventory[i] == target) {
                        player->inventory[i] = 0;
                        count++;
                    }
                }
                printf("Очищено слотов: %d\n", count);
            }
            else if (ichoice == 5) {
                char input[MAX_ITEM_NAME_LEN];
                printf("Введите название предмета для поиска: ");
                fgets(input, sizeof(input), stdin);
                size_t len = strlen(input);
                if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';

                int found_id = -1;
                for (int i = 0; i < MAX_ITEMS; i++) {
                    if (strcmp(get_item_name(i), input) == 0) {
                        found_id = i;
                        break;
                    }
                }
                if (found_id == -1) {
                    printf("Предмет с таким названием не найден в каталоге.\n");
                }
                else {
                    bool has = false;
                    for (int i = 0; i < INVENTORY_SIZE; i++) {
                        if (player->inventory[i] == found_id) {
                            printf("Найден в слоте %d.\n", i);
                            has = true;
                        }
                    }
                    if (!has) printf("Предмет \"%s\" существует, но у вас его нет.\n", get_item_name(found_id));
                }
            }
            break;
        }
        case 5:
            if (!player) { printf("Персонаж не создан!\n"); break; }
            save_diary(player, current_day, current_hour);
            break;
        case 6:
            if (!player) { printf("Персонаж не создан!\n"); break; }
            process_bulletin_board(current_day, player);
            break;
        case 7:
            adventure_mode(player, &current_day, &current_hour);
            break;
        default:
            printf("Неверный пункт меню.\n");
            break;
        case 8:
            if (!player) {
                printf("Персонаж не создан!\n");
                break;
            }
            if (player->maps_drawn == 0) {
                printf("У вас нет зарисованных карт для продажи.\n");
                break;
            }
            printf("У вас %d карт(ы). Продать все по 15 золота за штуку? (1 - да, 0 - нет): ", player->maps_drawn);
            int confirm;
            while (scanf("%d", &confirm) != 1 || (confirm != 0 && confirm != 1)) {
                clear_input_buffer();
                printf("Введите 1 или 0: ");
            }
            clear_input_buffer();
            if (confirm == 1) {
                int earned = player->maps_drawn * 15;
                player->gold += earned;
                player->maps_drawn = 0;
                printf("Вы продали карты и получили %d золота.\n", earned);
            }
            else {
                printf("Продажа отменена.\n");
            }
            break;
        }
    }
    return 0;
}