#define _CRT_SECURE_NO_WARNINGS //отключаем ругань
#include <stdio.h>
#include <windows.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>   // для malloc, free, rand, srand
#include <time.h>     // для time()



#define HOURS_PER_DAY 24 // кол-во часов в сутках
#define INVENTORY_SIZE 10
#define MAX_ITEM_NAME_LEN 32
#define MAX_ITEMS 10
char item_names[MAX_ITEMS][MAX_ITEM_NAME_LEN];

#define ITEM_EMPTY 0
#define ITEM_WOOD 1
#define ITEM_STONE 2
#define ITEM_SEEDS 3
#define ITEM_WATER 4
#define ITEM_FOOD 5
#define ITEM_TOOL 6
#define ITEM_HOE 7
#define ITEM_APPLE 8
#define ITEM_FLOWER 9

#define MAP_MIN_SIZE 5
#define MAP_MAX_SIZE 30
#define WALL '#'
#define FLOOR '.'
#define TREE 'T'
#define ROCK 'R'
#define ICE '~'     
#define HERO '@'
#define STAIRS_DOWN 'D'
#define STAIRS_UP 'U'


void find_item_by_name(int inv[]);
void save_diary(int inv[], int day, int hour, char name[]);
void process_bulletin_board(int current_day, int inv[]);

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

// Функция загрузки каталога названий предметов из файла items.txt
void load_item_catalog() {
    FILE* file = fopen("items.txt", "r");
    if (!file) {
        printf("Ошибка: не удалось открыть файл '%s'.\nИспользуем стандартные названия.\n", "items.txt");

        strcpy(item_names[ITEM_EMPTY], "Empty");
        strcpy(item_names[ITEM_WOOD], "Wood");
        strcpy(item_names[ITEM_STONE], "Stone");
        strcpy(item_names[ITEM_SEEDS], "Seeds");
        strcpy(item_names[ITEM_WATER], "Water");
        strcpy(item_names[ITEM_FOOD], "Food");
        strcpy(item_names[ITEM_TOOL], "Tool");
        strcpy(item_names[ITEM_HOE], "Hoe");
        strcpy(item_names[ITEM_APPLE], "Apple");
        strcpy(item_names[ITEM_FLOWER], "Flower");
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

char** generate_map(int* height, int* width, int* hero_x, int* hero_y) {
    // Случайный размер от 5 до 30
    *height = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    *width = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);

    char** map = alloc_map(*height, *width);

    // Заполняем: границы — стены, внутри — пол, препятствия и лёд
    for (int y = 0; y < *height; y++) {
        for (int x = 0; x < *width; x++) {
            if (y == 0 || y == *height - 1 || x == 0 || x == *width - 1) {
                map[y][x] = WALL;
            }
            else {
                int r = rand() % 100;
                if (r < 15)       map[y][x] = TREE;   // 15% деревья
                else if (r < 25)  map[y][x] = ROCK;   // 10% камни
                else if (r < 40)  map[y][x] = ICE;    // 15% лёд 
                else              map[y][x] = FLOOR;
            }
        }
    }

    // Ставим героя на случайную свободную клетку 
    int placed = 0;
    while (!placed) {
        int x = 1 + rand() % (*width - 2);
        int y = 1 + rand() % (*height - 2);
        if (map[y][x] == FLOOR) {
            map[y][x] = HERO;
            *hero_x = x;
            *hero_y = y;
            placed = 1;
        }
    }

    // Лестница вверх U — рядом с героем (на соседней клетке)
    // Пробуем поставить в одну из 4 соседних клеток, пока не найдём пол
    int u_placed = 0;
    int dirs[4][2] = { { -1, 0 },{ 1, 0 },{ 0, -1 },{ 0, 1 } }; // вверх, вниз, влево, вправо
    while (!u_placed) {
        int d = rand() % 4;
        int ux = *hero_x + dirs[d][1];
        int uy = *hero_y + dirs[d][0];
        if (ux > 0 && ux < *width - 1 && uy > 0 && uy < *height - 1 && map[uy][ux] == FLOOR) {
            map[uy][ux] = STAIRS_UP;
            u_placed = 1;
        }
    }

    // Лестница вниз D — в случайном месте (не на герое и не на U)
    int d_placed = 0;
    while (!d_placed) {
        int x = 1 + rand() % (*width - 2);
        int y = 1 + rand() % (*height - 2);
        if (map[y][x] == FLOOR) {
            map[y][x] = STAIRS_DOWN;
            d_placed = 1;
        }
    }

    return map;
}

// Отрисовка карты
void print_map(char** map, int height, int width) {
    printf("\n");
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            putchar(map[y][x]);
        }
        putchar('\n');
    }
    printf("\n");
}

// Проверка, можно ли пройти в клетку
bool is_walkable(char cell) {
    return cell != WALL && cell != TREE && cell != ROCK;
}
// Движение героя по карте
int move_hero(char** map, int height, int width, int* hero_x, int* hero_y, char dir, char* under_hero) {
    int nx = *hero_x;
    int ny = *hero_y;

    switch (dir) {
    case 'w': case 'W': ny--; break;
    case 's': case 'S': ny++; break;
    case 'a': case 'A': nx--; break;
    case 'd': case 'D': nx++; break;
    case 'q': case 'Q':
        if (*under_hero == STAIRS_UP) {
            return -1; // выход разрешён
        }
        else {
            printf("Выход домой работает только на лестнице вверх (U)!\n");
            return 0;
        }
    default: return 0;
    }

    if (nx < 0 || nx >= width || ny < 0 || ny >= height) {
        printf("За границей карты!\n");
        return 0;
    }
    if (!is_walkable(map[ny][nx])) {
        printf("Туда нельзя пройти!\n");
        return 0;
    }

    char target = map[ny][nx];

    map[*hero_y][*hero_x] = *under_hero;
    map[ny][nx] = HERO;
    *hero_x = nx;
    *hero_y = ny;
    *under_hero = target;

    // скольжение по льду (аналогично, с обновлением under_hero)
    while (target == ICE) {
        int sx = *hero_x;
        int sy = *hero_y;
        switch (dir) {
        case 'w': case 'W': sy--; break;
        case 's': case 'S': sy++; break;
        case 'a': case 'A': sx--; break;
        case 'd': case 'D': sx++; break;
        }
        if (sx < 0 || sx >= width || sy < 0 || sy >= height) {
            printf("Вы скользите и чуть не вылетели за край!\n");
            break;
        }
        if (!is_walkable(map[sy][sx])) {
            printf("Вы врезались в препятствие и остановились.\n");
            break;
        }
        target = map[sy][sx];
        map[*hero_y][*hero_x] = *under_hero;
        map[sy][sx] = HERO;
        *hero_x = sx;
        *hero_y = sy;
        *under_hero = target;
        printf("Вы скользите по льду...\n");
    }

    // Проверка: встали на D?
    if (*under_hero == STAIRS_DOWN) {
        printf("Вы нашли лестницу вниз! Переход на новый этаж...\n");
        return 2;
    }

    return 1;
}
// Запускаем приключение
void adventure_mode(void) {
    int height, width, hero_x, hero_y;
    int depth = 1;  // счётчик глубины
    char under_hero = FLOOR;

    char** map = generate_map(&height, &width, &hero_x, &hero_y);
    print_map(map, height, width);
    printf("Глубина: %d\n", depth);

    char cmd;
    while (1) {
        printf("Движение (W/A/S/D), Q — выйти домой (только на U): ");
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        if (scanf(" %c", &cmd) != 1) continue;

        int res = move_hero(map, height, width, &hero_x, &hero_y, cmd, &under_hero);
        if (res == -1) {
            printf("Вы сбежали домой!\n");
            free_map(map, height);
            break;
        }
        if (res == 2) {
            // Переход на новый этаж
            free_map(map, height);
            map = generate_map(&height, &width, &hero_x, &hero_y);
            depth++;
            under_hero = FLOOR;
            printf("Вы спустились на этаж %d!\n", depth);
            print_map(map, height, width);
        }
        if (res == 1) {
            print_map(map, height, width);
        }
    }
}
int main() {
    SetConsoleOutputCP(65001); // для вывода русских букв
    srand((unsigned)time(NULL));
    int current_day = 1;
    int current_hour = 8;
    int choice; // переменная для хранения выбора пользователя в меню 
    int work_hours = 0;
    int i;
    int slot_index, item_id;
    int target_id, cleared_count;

    // Инициализация инвентаря
    int inventory[INVENTORY_SIZE] = {
        ITEM_WOOD, ITEM_STONE, ITEM_EMPTY,
        ITEM_WATER, ITEM_FOOD, ITEM_HOE,
        ITEM_SEEDS, ITEM_EMPTY, ITEM_APPLE, ITEM_FLOWER
    };
    char player_name[32];
    printf("Введите ваше имя: ");
    fgets(player_name, sizeof(player_name), stdin);
    size_t len = strlen(player_name);
    if (len > 0 && player_name[len - 1] == '\n')
        player_name[len - 1] = '\0';

    load_item_catalog(); // Вызываем загрузку названий

    while (1) {
        printf("\n--- Меню ---\n");
        printf("Приветствую тебя %s!\n", player_name);
        printf("[0] Выход\n");
        printf("[1] Посмотреть на часы\n");
        printf("[2] Промотать время (Поработать)\n");
        printf("[3] Посмотреть инвентарь\n");
        printf("[4] Положить предмет в слот\n");
        printf("[5] Выбросить предмет\n");
        printf("[6] Очистка от мусора (по ID)\n");
        printf("[7] Найти предмет по названию\n");
        printf("[8] Записать состояние фермы в дневник\n");
        printf("[9] Доска объявлений\n");
        printf("[10] Отправиться в приключение\n");
        printf("Выберите пункт меню: ");

        while (scanf("%d", &choice) != 1) {
            scanf("%*s");
            printf("Ошибка ввода. Введите число: ");
        }

        switch (choice) {
        case 0:
            printf("Выход из программы.\n");
            return 0;
        case 1:
            printf("Текущее время: День %d, %02d:00\n", current_day, current_hour);
            break;
        case 2:
            printf("Сколько часов вы хотите поработать? ");
            while (scanf("%d", &work_hours) != 1 || work_hours < 0) {
                scanf("%*s");
                printf("Ошибка ввода. Введите положительное число часов: ");
            }
            current_hour += work_hours;
            while (current_hour >= HOURS_PER_DAY) {
                current_hour -= HOURS_PER_DAY;
                current_day++;
            }
            printf("Вы успешно поработали. Текущее время: День %d, %02d:00\n", current_day, current_hour);
            break;
        case 3:
            printf("\n--- Инвентарь ---\n");
            for (i = 0; i < INVENTORY_SIZE; i++) {
                // Выводим ID предмета и название из массива item_names[]
                printf("Слот %d: [%d] (%s)\n", i, inventory[i], item_names[inventory[i]]);
            }
            break;
        case 4:
            printf("Введите индекс слота (0-%d): ", INVENTORY_SIZE - 1);
            while (scanf("%d", &slot_index) != 1 || slot_index < 0 || slot_index >= INVENTORY_SIZE) {
                scanf("%*s");
                printf("Ошибка ввода. Введите индекс от 0 до %d: ", INVENTORY_SIZE - 1);
            }
            printf("Введите ID предмета: ");
            while (scanf("%d", &item_id) != 1 || item_id < 0) {
                scanf("%*s");
                printf("Ошибка ввода. Введите положительное число (ID): ");
            }
            inventory[slot_index] = item_id;
            printf("Предмет с ID %d успешно положен в слот %d.\n", item_id, slot_index);
            break;
        case 5:
            printf("Введите индекс слота для очистки (0-%d): ", INVENTORY_SIZE - 1);
            while (scanf("%d", &slot_index) != 1 || slot_index < 0 || slot_index >= INVENTORY_SIZE) {
                scanf("%*s");
                printf("Ошибка ввода. Введите индекс от 0 до %d: ", INVENTORY_SIZE - 1);
            }
            inventory[slot_index] = ITEM_EMPTY;
            printf("Слот %d очищен.\n", slot_index);
            break;
        case 6:
            printf("Введите ID предмета для очистки: ");
            while (scanf("%d", &target_id) != 1) {
                scanf("%*s");
                printf("Ошибка ввода. Введите число (ID): ");
            }
            cleared_count = 0;
            for (i = 0; i < INVENTORY_SIZE; i++) {
                if (inventory[i] == target_id) {
                    inventory[i] = ITEM_EMPTY;
                    cleared_count++;
                }
            }
            break;
        case 7:
            find_item_by_name(inventory);
            break;

            printf("Очищено слотов: %d\n", cleared_count);
            break;
        default:
            printf("Неверный пункт меню. Попробуйте снова.\n");
            break;
        case 8:
            save_diary(inventory, current_day, current_hour, player_name);
            break;
        case 9:
            process_bulletin_board(current_day, inventory);
            break;
        case 10:
            adventure_mode();
            break;
        }
    }
    return 0;
}

// Функция поиска предмета по названию
void find_item_by_name(int inv[])
{
    char input[MAX_ITEM_NAME_LEN];
    int found_id = -1;
    printf("Введите название предмета для поиска: ");

    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        continue;
    }

    fgets(input, sizeof(input), stdin);
    size_t len = strlen(input);
    if (len > 0 && input[len - 1] == '\n')
        input[len - 1] = '\0';

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (strcmp(item_names[i], input) == 0)
        {
            found_id = i;
            break;
        }
    }

    if (found_id != -1)
    {
        bool is_in_inventory = false;

        // Проверяем каждый слот инвентаря
        for (int slot = 0; slot < INVENTORY_SIZE; ++slot)
        {
            if (inv[slot] == found_id)
            {
                is_in_inventory = true;
                break;
            }
        }

        if (is_in_inventory)
            printf("Предмет \"%s\" найден в вашем инвентаре!, предмет находится в слоте: %d\n", item_names[found_id], found_id);

        else
            printf("Предмет \"%s\" существует, но у вас его нет.\n", item_names[found_id]);

    }
    else
    {
        printf("Предмет с таким названием не найден в каталоге.\n");
    }
}
// Пункт 8: Записать состояние фермы в дневник
void save_diary(int inv[], int day, int hour, char name[]) {
    // Если файла нет — он создастся. Если есть — новые записи добавятся в конец.
    FILE* file = fopen("diary.txt", "a");
    if (!file) {
        printf("Ошибка: не удалось открыть файл diary.txt\n");
        return;
    }
    printf("\n--- Запись фермы ---\n");
    fprintf(file, "--- Запись фермы ---\n");

    printf("Фермер: %s\n", name);
    fprintf(file, "Фермер: %s\n", name);

    printf("Время: День %d, %02d:00\n", day, hour);
    fprintf(file, "Время: День %d, %02d:00\n", day, hour);

    printf("Инвентарь:\n");
    fprintf(file, "Инвентарь:\n");

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        // Одна и та же строка уходит и в консоль, и в файл
        printf("  Слот %d: [%d] (%s)\n", i, inv[i], item_names[inv[i]]);
        fprintf(file, "  Слот %d: [%d] (%s)\n", i, inv[i], item_names[inv[i]]);
    }

    printf("\n");
    fprintf(file, "\n");

    fclose(file);

    printf("Дневник сохранён в файл diary.txt\n");
}
// Доска объявлений 
void process_bulletin_board(int current_day, int inv[]) {
    // Открываем входной файл с заказами
    FILE* in = fopen("input.txt", "r");
    if (!in) {
        printf("Ошибка: не найден файл input.txt\n");
        return;
    }

    //Открываем выходной файл (перезаписываем старый результат)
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
            if (strcmp(item_names[inv[i]], item_name) == 0) {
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