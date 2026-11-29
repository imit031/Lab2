#define _CRT_SECURE_NO_WARNINGS
#include "map.h"
#include "player.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>  
#include "entity.h" 
#define BASE_GOLD_REWARD 10

void generate_map(char*** map_ptr, int* out_height, int* out_width) {
	int height = rand() % 26 + 5; // от 5 до 30
	int width = rand() % 26 + 5;
	*out_height = height;
	*out_width = width;

	char** map = (char**)malloc(height * sizeof(char*));
	for (int i = 0; i < height; i++) {
		map[i] = (char*)malloc(width * sizeof(char));
	}
	*map_ptr = map;

	for (int i = 0; i < height; i++) {
		for (int j = 0; j < width; j++) {
			if (i == 0 || i == height - 1 || j == 0 || j == width - 1) {
				map[i][j] = '#';
			}
			else {
				map[i][j] = '.'; // Генерируем только пустые клетки
			}
		}
	}

	// Находим случайную свободную ячейку  для лестницы вниз 
	int d_y = -1, d_x = -1;
	int attempts = 0;
	while (attempts < 100) { // Пытаемся найти место 
		attempts++;
		int temp_y = rand() % (height - 2) + 1;
		int temp_x = rand() % (width - 2) + 1;
		if (map[temp_y][temp_x] == '.') {
			d_y = temp_y;
			d_x = temp_x;
			break;
		}
	}

	// Если не нашли (например, карта 3х3), ставим в центр
	if (d_y == -1) {
		d_y = height / 2;
		d_x = width / 2;
	}

	map[d_y][d_x] = 'D'; // Ставим лестницу вниз
}

void print_map(char** map, int player_y, int player_x, int level, int height, int width, Entity* entities, int entity_count) {
	system("cls"); //Очищаем экран перед каждым показом
	int radius = 4; // Радиус видимости для тумана
	for (int i = 0; i < height; i++) {
		for (int j = 0; j < width; j++) {
			// Считаем расстояние от игрока до текущей клетки (теорема Пифагора)
			int dy = i - player_y;
			int dx = j - player_x;
			double dist = sqrt(dy * dy + dx * dx);
			// Если это 1-й этаж или клетка в радиусе видимости, показываем её
			if (level == 1 || dist <= radius) {
				int drawn = 0;
				// Проверяем, есть ли на этой клетке сущность
				if (entities != NULL && entity_count > 0) { 
					for (int k = 0; k < entity_count; k++) {
						if (entities[k].is_alive == 1 && entities[k].x == j && entities[k].y == i) {
							if (i == player_y && j == player_x) continue;
							printf("%c", entities[k].symbol); // Рисуем сущность
							drawn = 1; //нарисовали объект 
							break;
						}
					}
					// Если сущности нет, рисуем то, что лежит в карте
				}
				if (!drawn) {
					printf("%c", map[i][j]);
				}
			}
			else {
				printf("?"); // Иначе скрываем туманом
			}
		}
		printf("\n");
	}
}

void free_map(char** map, int height) {
	if (map == NULL) return; //Если карты в памяти и так нет — ничего делать не нужно
	for (int i = 0; i < height; i++) { //высота нужна чтобы компьютер знал, сколько именно строк ему придется удалить в цикле
		free(map[i]); //Освобождаем память, выделенную под каждую строку
	}
	free(map); //Освобождаем память от главного списка, где хранились адреса этих строк
}

void spawn_player(char** map, int height, int width, int level, int* out_y, int* out_x) {
	// Ищем свободную клетку для героя
	while (1) {
		int y = rand() % (height - 2) + 1; // + 1 — сдвигает координату вперёд
		int x = rand() % (width - 2) + 1;
		if (map[y][x] == '.') {
			map[y][x] = '@'; // Ставим героя
			*out_y = y; //Сохраняем координату Y игрока
			*out_x = x;
			break;
		}
	}

	// Если этаж не первый, ставим U (лестницу вверх) рядом с героем
	if (level > 1) {
		int dirs[4][2] = { { -1, 0 },{ 1, 0 },{ 0, -1 },{ 0, 1 } }; //проверяем 4 стороны
		for (int i = 0; i < 4; i++) {
			int ny = *out_y + dirs[i][0];
			int nx = *out_x + dirs[i][1];
			if (ny > 0 && ny < height - 1 && nx > 0 && nx < width - 1 && map[ny][nx] == '.') {
				map[ny][nx] = 'U'; //ставим лестницу в первую свободную клетку
				break;
			}
		}
	}
}

void start_adventure(Player* p, int* current_day, int* current_hour, char item_names[10][32]) {
	char** map = NULL; //Переменная для карты, пока пустая
	int height = 0; //Будущая высота карты
	int width = 0; //Будущая ширина карты
	int player_y = 0; //Строка, на которой стоит фермер 
	int player_x = 0; // Столбец, на котором стоит фермер
	int level = 1; //текущий этаж 

	generate_map(&map, &height, &width); //Вызываем генерацию карты и спавн игрока
	spawn_player(map, height, width, level, &player_y, &player_x);
	Entity* entities = NULL; // Массив для сущностей
	int entity_count = 0;    // Сколько сущностей создано
	entities = generate_entities(map,height, width, level, &entity_count); // Создаем сущностей
	char last_event[100] = "Поход начался..."; //
	int gathered_resources = 0; //счетчик добытых ресурсов 
	int killed_monsters = 0;//счетчик убитых монтсров 
	while (1) {
		char original_cell = map[player_y][player_x];
		map[player_y][player_x] = '@';
		print_map(map, player_y, player_x, level, height, width, entities, entity_count);

		// HUD (Интерфейс)
		printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n", p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, level, *current_hour);
		printf("Последнее событие: %s\n", last_event);
		printf("=== Глубина: %d ===\n", level);
		printf("\nУправление: W-вверх, A-влево, S-вниз, D-вправо, Q-вернуться домой\n");

		// Возвращаем на место то, что было под игроком
		if (original_cell == '@') {
			map[player_y][player_x] = '.';
		}
		else {
			map[player_y][player_x] = original_cell;
		}

		printf("Ваш ход: ");
		char choice;
		if (scanf_s(" %c", &choice, 1) != 1) {
			clear_buffer();
			continue;
		}
		clear_buffer();
		if (choice == 'q' || choice == 'Q') {
			// Разрешаем выход, если мы на лестнице вверх или если это первый этаж
			if (original_cell == 'U' || level == 1) {

				// запись в дневник 
				FILE* diary = fopen("diary.txt", "a");
				if (diary != NULL) {
					fprintf(diary, "[День %d, Этаж %d] ВЫХОД. Ресурсов: %d, Монстров: %d\n", *current_day, level, gathered_resources, killed_monsters);
					fclose(diary);
				}
				printf("\nОтчет записан в diary.txt!\n");
				system("pause");

				free_map(map, height);
				free(entities);
				break;
			}
			else {
				printf("\nВыход домой возможен только на лестнице вверх (U)!\n");
				system("pause");
				continue;
			}
		}



		int next_y = player_y;
		int next_x = player_x;

		if (choice == 'w' || choice == 'W') next_y--; //Шаг вверх
		else if (choice == 's' || choice == 'S') next_y++; // Шаг вниз
		else if (choice == 'a' || choice == 'A') next_x--; //Шаг влево
		else if (choice == 'd' || choice == 'D') next_x++; // Шаг вправо

		if (next_y >= 0 && next_y < height && next_x >= 0 && next_x < width) {
			char target = map[next_y][next_x];
			if (target == '#') {
				printf("\nТам препятствие! Путь заблокирован\n");
				system("pause");
			}
			else if (target == 'D') { // Если наступили на лестницу вниз
				free_map(map, height);
				level++;
				generate_map(&map, &height, &width);
				spawn_player(map, height, width, level, &player_y, &player_x);
				free(entities); // Очищаем старый массив сущностей
				entities = generate_entities(map,height, width, level, &entity_count); // Создаем новые
				p->stamina -= 5;
				if (p->stamina < 0) p->stamina = 0;

				*current_hour += 1;
				if (*current_hour >= 24) {
					*current_hour = 0;
					*current_day += 1;
				}
				// Награда за исследование
				int reward = BASE_GOLD_REWARD * level;
				p->gold += reward;
				printf("\nВы спустились на %d этаж! Награда: %d золота.\n", level, reward);
			}
			else {
				// Ищем, есть ли на клетке сущность
				int found_entity = -1;
				for (int k = 0; k < entity_count; k++) {
					if (entities[k].is_alive == 1 && entities[k].x == next_x && entities[k].y == next_y) {
						found_entity = k;
						break;
					}
				}

				if (found_entity != -1) {
					interact_with_entity(p, &entities[found_entity], item_names, level); //передаем игрока и сущность(адрес в памяти), список предметов и этаж
					// Если объект уничтожен,убираем его с карты
					if (entities[found_entity].is_alive == 0) {
						map[next_y][next_x] = '.';
						// Обновляем статистику для дневника и строки события
						if (entities[found_entity].type == ENT_TREE || entities[found_entity].type == ENT_ROCK) { //если это дерево или камень 
							gathered_resources++; //увеличиваем список ресурсов 
							sprintf(last_event, "Вы добыли: %s", item_names[entities[found_entity].drop_item_id]);//Мы записываем в строку last_event текст
						}
						else if (entities[found_entity].type == ENT_MONSTER) {
							killed_monsters++;
							sprintf(last_event, "Вы победили монстра!");
						}
						else if (entities[found_entity].type == ENT_ANIMAL) {
							killed_monsters++;
							sprintf(last_event, "Вы поймали зверька!");
						}
						else if (entities[found_entity].type == ENT_HEAL) {
							sprintf(last_event, "Вы подобрали аптечку!");
						}
				}
				else {
					// Если объект жив 
					if (entities[found_entity].type == ENT_MONSTER || entities[found_entity].type == ENT_ANIMAL) { //монстр или зверек 
						sprintf(last_event, "Вы нанесли %d урона! Ваше HP: %d", p->attack - (entities[found_entity].defense / 2), p->hp); //записываем событие 
					}
					else if (entities[found_entity].type == ENT_TREE) {
						sprintf(last_event, "Вы нанесли %d урона Дереву! Осталось: %d", p->attack, entities[found_entity].hp);
					}
					else if (entities[found_entity].type == ENT_ROCK) { //камень 
						sprintf(last_event, "Вы нанесли %d урона Камню! Осталось: %d", p->attack, entities[found_entity].hp);
					}
					else {
						sprintf(last_event, "Вы ударили %c", entities[found_entity].symbol);
					}
				}

					system("pause");
				}
				else {
					// Если пусто, просто шагаем
					player_y = next_y;
					player_x = next_x;
					p->stamina -= 1;
					if (p->stamina < 0) p->stamina = 0;
				}
			}
			// убагание зверьков 
			for (int k = 0; k < entity_count; k++) {
				if (entities[k].is_alive == 1 && entities[k].type == ENT_ANIMAL) {
					int dx = entities[k].x - player_x; //насколько зверек правее или левее игрока
					int dy = entities[k].y - player_y; //насколько зверек выше или ниже игрокa
					// Проверяем расстояние
					if (abs(dx) <= 3 && abs(dy) <= 3) { //если расстояние по горизонтали и вертикали <=3 
						int step_x = 0; //предполагаем что зверек стоит на нулевых координатах 
						int step_y = 0;

						if (dx > 0) step_x = 1; // Игрок слева, бежим вправо
						else if (dx < 0) step_x = -1; // Игрок справа, бежим влево
						if (dy > 0) step_y = 1;
						else if (dy < 0) step_y = -1;
						int new_x = entities[k].x + step_x; //новые координты, куда зверек хочет шагнуть 
						int new_y = entities[k].y + step_y;

						if (new_x > 0 && new_x < width - 1 && new_y > 0 && new_y < height - 1) { //не выходит ли зверек за границы карты
							if (map[new_y][new_x] == '.') {
								int occupied = 0; //0-свободно, 1-занято 
								for (int j = 0; j < entity_count; j++) { //перебирает всех существ 
									if (entities[j].is_alive == 1 && entities[j].x == new_x && entities[j].y == new_y) { //tсли мы нашли существо, которое живо и стоит на тех же координатах
										occupied = 1;
										break;
									}
								}
								if (!occupied) {
									entities[k].x = new_x; //сдвигаем зверька 
									entities[k].y = new_y;
								}
							}
						}
					}
				}
			}
			// экстренная эвакуация 
			if (p->hp <= 0 || p->stamina <= 0 || (*current_hour == 2 && *current_day >= 1)) {

				if (p->hp <= 0) {
					printf("\nВы погибли в бою! Спасатели забирают половину золота...\n");
					
				}
				else if (p->stamina > 0 && *current_hour == 2) {
					printf("\nНаступило 02:00 ночи! Фермер падает без сил.\n");
				}
				else {
					printf("\nВы упали без сил! Спасательная служба доставляет вас домой.\n");
				}
				*current_day += 1;
				*current_hour = 8;
				p->hp = p->max_hp;
				p->stamina = p->max_stamina;
				int lost_gold = p->gold / 2;
				p->gold -= lost_gold;
				printf("За услуги забрали %d золота. У вас осталось %d золота.\n", lost_gold, p->gold);

				free_map(map, height);
				system("pause");
				break;
			}
		}
	}
}
