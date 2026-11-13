#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <windows.h>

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

int main() {
    SetConsoleOutputCP(65001); // для вывода русских букв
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

     // Функция загрузки каталога названий предметов из файла items.txt
    void load_item_catalog(); {
        FILE *file = fopen("items.txt", "r");
        if (!file) {
            printf("Ошибка: не удалось открыть файл '%s'.\nИспользуем стандартные названия.\n", items.txt);
            
            strcpy(item_names[ITEM_EMPTY], "Пусто");
            strcpy(item_names[ITEM_WOOD], "Дерево");
            strcpy(item_names[ITEM_STONE], "Камень");
            strcpy(item_names[ITEM_SEEDS], "Семена");
            strcpy(item_names[ITEM_WATER], "Вода");
            strcpy(item_names[ITEM_FOOD], "Еда");
            strcpy(item_names[ITEM_TOOL], "Инструмент");
            strcpy(item_names[ITEM_HOE], "Мотыга");
            strcpy(item_names[ITEM_APPLE], "Яблоко");
            strcpy(item_names[ITEM_FLOWER], "Цветок");
            return; 
        }
        int i;
        while (fscanf(file, "%d %[^\n]", &i, item_names[i]) == 2 && i < MAX_ITEMS) {
        }
        fclose(file);
    }

    while (1) {
        printf("\n--- Меню ---\n");
        printf("Приветствую тебяб %s!\n", player_name);
        printf("[0] Выход\n");
        printf("[1] Посмотреть на часы\n");
        printf("[2] Промотать время (Поработать)\n");
        printf("[3] Посмотреть инвентарь\n");
        printf("[4] Положить предмет в слот\n");
        printf("[5] Выбросить предмет\n");
        printf("[6] Очистка от мусора (по ID)\n");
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
                printf("Очищено слотов: %d\n", cleared_count);
                break;
            default:
                printf("Неверный пункт меню. Попробуйте снова.\n");
                break;
        }
    }
    return 0;
}