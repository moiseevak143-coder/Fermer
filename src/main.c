#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include "player.h"
#include "map.h"
#include "utils.h"
#include "save.h"

void adventure_mode(struct Player* p, int* day, int* hour);

void adventure_mode(struct Player* p, int* day, int* hour) {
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

    int maps_drawn_this_floor = 0;
    time_t floor_start = time(NULL);
    time_t adventure_start = time(NULL);
    char last_event[128] = "Вы отправились в приключение!";

    printf("\n=== ПРИКЛЮЧЕНИЕ ===\n");

    while (1) {
        // RENDER (отрисовка)
        printf("\nБиом: %s | Этаж: %d\n", m.info.name, m.depth);
        print_map(&m);
        printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
            p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m.depth, *hour);
        printf("Последнее событие: %s\n", last_event);
        printf("Движение (W/A/S/D), M — зарисовать карту, Q — выйти (на U): ");

        // INPUT (ввод)
        char cmd;
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        if (scanf(" %c", &cmd) != 1) continue;

        // Обработка M
        if (cmd == 'm' || cmd == 'M') {
            if (maps_drawn_this_floor) {
                sprintf(last_event, "Этаж уже зарисован!");
            }
            else if (p->stamina < 5) {
                sprintf(last_event, "Не хватает выносливости для зарисовки (нужно 5)!");
            }
            else {
                p->stamina -= 5;
                p->maps_drawn++;
                maps_drawn_this_floor = 1;
                sprintf(last_event, "Вы зарисовали этаж! Карт в коллекции: %d", p->maps_drawn);
            }
            continue;
        }

        // вычисляем целевую клетку
        int nx = p->x;
        int ny = p->y;
        switch (cmd) {
        case 'w': case 'W': ny--; break;
        case 's': case 'S': ny++; break;
        case 'a': case 'A': nx--; break;
        case 'd': case 'D': nx++; break;
        case 'q': case 'Q':
            if (p->under_hero == STAIRS_UP) {
                printf("Вы вышли домой!\n");
                // Запись отчёта в дневник
                FILE* f = fopen("diary.txt", "a");
                if (f) {
                    fprintf(f, "--- Отчёт о походе ---\n");
                    fprintf(f, "День %d, этаж %d\n", *day, m.depth);
                    fprintf(f, "Золото: %d, карт зарисовано: %d\n", p->gold, p->maps_drawn);
                    fprintf(f, "\n");
                    fclose(f);
                }
                free_map_entities(&m);
                free_map(m.grid, m.height);
                return;
            }
            else {
                sprintf(last_event, "Выход домой работает только на лестнице вверх (U)!");
                continue;
            }
        default:
            sprintf(last_event, "Неизвестная команда.");
            continue;
        }

        if (nx < 0 || nx >= m.width || ny < 0 || ny >= m.height) {
            sprintf(last_event, "За границей карты!");
            continue;
        }

        // Проверяем, есть ли сущность на целевой клетке
        int ent_idx = find_entity_at(m.entities, nx, ny);
        if (ent_idx != -1) {
            // Взаимодействие вместо шага
            p->stamina -= 2;
            if (p->stamina < 0) p->stamina = 0;
            handle_entity_interaction(&m, p, m.entities, ent_idx, last_event);

            // Обновляем зверьков 
            update_bunnies(&m, p, m.entities);

            // Проверка обморока
            if (p->hp <= 0 || p->stamina == 0 || *hour == 2) {
                printf("Вы упали без сил! Спасатели доставили вас домой и забрали половину золота.\n");
                p->gold /= 2;
                free_map_entities(&m);
                free_map(m.grid, m.height);
                return;
            }
            continue;
        }

        // Если сущности нет — обычный шаг
        int res = move_hero(&m, p, cmd);
        if (res == -1) {
            printf("Вы вышли домой!\n");
            free_map_entities(&m);
            free_map(m.grid, m.height);
            time_t adventure_end = time(NULL);
            p->stats.total_play_time += difftime(adventure_end, adventure_start);
            return;
        }

        if (res == 1) {
            int cost = (m.info.biome == BIOME_SWAMP) ? 2 : 1;
            p->stamina -= cost;
            if (p->stamina < 0) p->stamina = 0;
            p->stats.total_steps++;

            // Обновляем зверьков после шага
            update_bunnies(&m, p, m.entities);

            if (p->stamina == 0 || *hour == 2) {
                printf("Вы упали без сил! Спасатели доставили вас домой и забрали половину золота.\n");
                p->gold /= 2;
                time_t adventure_end = time(NULL);
                p->stats.total_play_time += difftime(adventure_end, adventure_start);
                free_map_entities(&m);
                free_map(m.grid, m.height);
                return;
            }
        }
        else if (res == 2) {
            // Переход на новый этаж
            free_map_entities(&m);
            free_map(m.grid, m.height);
            generate_map(&m, p);
            m.depth++;

            p->stamina -= 5;
            if (p->stamina < 0) p->stamina = 0;

            // Обновляем рекорд глубины
            if (m.depth > p->stats.max_depth) {
                p->stats.max_depth = m.depth;
            }
            // Замер времени этажа
            time_t floor_end = time(NULL);
            double elapsed = difftime(floor_end, floor_start);
            if (p->stats.min_floor_time == 0 || elapsed < p->stats.min_floor_time) {
                p->stats.min_floor_time = elapsed;
            }
            floor_start = time(NULL); // сброс таймера для нового этажа

            (*hour)++;
            if (*hour >= HOURS_PER_DAY) {
                *hour -= HOURS_PER_DAY;
                (*day)++;
            }

            int reward = BASE_GOLD * m.depth * m.info.gold_multiplier;
            p->gold += reward;
            sprintf(last_event, "Вы спустились на этаж %d! Награда: %d золота.", m.depth, reward);

            maps_drawn_this_floor = 0;

            if (p->stamina == 0 || *hour == 2) {
                printf("Вы упали без сил! Спасатели доставили вас домой и забрали половину золота.\n");
                p->gold /= 2;
                free_map_entities(&m);
                free_map(m.grid, m.height);
                time_t adventure_end = time(NULL);
                p->stats.total_play_time += difftime(adventure_end, adventure_start);
                return;
            }
        }
    }
}
int main(int argc, char* argv[]) {
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    struct Player* player = NULL;
    int current_day = 1;
    int current_hour = 8;

    // Автозагрузка из аргумента командной строки 
    if (argc > 1) {
        printf("Загружаем профиль из файла: %s\n", argv[1]);
        // Попробуем загрузить текстовый, если не выйдет — бинарный
        if (!load_player_text(&player, &current_day, &current_hour, argv[1])) {
            load_player_bin(&player, &current_day, &current_hour, argv[1]);
        }
    }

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
        printf("[S] Сохранить персонажа\n");
        printf("[L] Загрузить персонажа\n");
        printf("[P] Показать статистику\n");
        printf("Выберите пункт меню: ");

        char choice;
        scanf(" %c", &choice);
        clear_input_buffer();

        switch (choice) {
        case '0':
            if (player) {
                printf("\n--- Итоговая статистика ---\n");
                printf("Шагов: %d\n", player->stats.total_steps);
                printf("Ресурсов добыто: %d\n", player->stats.resources_gathered);
                printf("Аптечек собрано: %d\n", player->stats.heals_collected);
                printf("Монстров побеждено: %d\n", player->stats.monsters_defeated);
                printf("Макс. этаж: %d\n", player->stats.max_depth);
                printf("Макс. нанесённый урон: %d\n", player->stats.max_damage_dealt);
                printf("Макс. полученный урон: %d\n", player->stats.max_damage_taken);
                printf("Рекорд скорости этажа: %.2f сек\n", player->stats.min_floor_time);
                printf("Суммарное время в игре: %.2f сек\n", player->stats.total_play_time);
            }
            if (player) destroy_player(player);
            printf("Выход из программы.\n");
            return 0;
        case '1':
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
        case '2':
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
        case '3': {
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
        case '4': {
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
        case '5':
            if (!player) { printf("Персонаж не создан!\n"); break; }
            save_diary(player, current_day, current_hour);
            break;
        case '6':
            if (!player) { printf("Персонаж не создан!\n"); break; }
            process_bulletin_board(current_day, player);
            break;
        case '7':
            adventure_mode(player, &current_day, &current_hour);
            break;
        default:
            printf("Неверный пункт меню.\n");
            break;
        case '8':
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
        case 'S': case 's':
            if (!player) { printf("Персонаж не создан!\n"); break; }
            save_player_text(player, current_day, current_hour, "save.txt");
            save_player_bin(player, current_day, current_hour, "save.bin");
            compare_save_sizes("save.txt", "save.bin");
            break;

        case 'L': case 'l':
            if (load_player_text(&player, &current_day, &current_hour, "save.txt")) {
                printf("Загрузка из save.txt успешна!\n");
            }
            else {
                printf("Не удалось загрузить save.txt. Пробуем save.bin...\n");
                load_player_bin(&player, &current_day, &current_hour, "save.bin");
            }
            break;

        case 'P': case 'p':
            if (!player) { printf("Персонаж не создан!\n"); break; }
            printf("\n--- Статистика персонажа ---\n");
            printf("Шагов пройдено: %d\n", player->stats.total_steps);
            printf("Ресурсов добыто: %d\n", player->stats.resources_gathered);
            printf("Аптечек собрано: %d\n", player->stats.heals_collected);
            printf("Монстров побеждено: %d\n", player->stats.monsters_defeated);
            printf("Макс. этаж: %d\n", player->stats.max_depth);
            printf("Макс. нанесённый урон: %d\n", player->stats.max_damage_dealt);
            printf("Макс. полученный урон: %d\n", player->stats.max_damage_taken);
            printf("Рекорд скорости этажа: %.2f сек\n", player->stats.min_floor_time);
            printf("Суммарное время в игре: %.2f сек\n", player->stats.total_play_time);
            break;
        }
    }
    return 0;
}