#include "entity.h"
#include <stdlib.h>
#include <stdio.h>
#include <windows.h>
// Функция генерации массива сущностей для этажа
Entity* generate_entities(char** map, int height, int width, int level, int* count) { //возвращает указатель на массив чтобы получить доступ к динамически созданным объектам 
	int max_entities = (height * width) / 5; //количество объектов на карте 
	Entity* entities = (Entity*)malloc(max_entities * sizeof(Entity)); //Выделяем память под массив сущностей (max_entities штук)
	if (max_entities <= 0) { // <--- ВОТ ТВОЯ ПРОВЕРКА
		*count = 0;
		return NULL;
	}
	if (entities == NULL) {
		*count = 0;
		return NULL;
	}
	// Если память есть, то выводим отладку и работаем дальше
	printf("DEBUG: Выделено памяти под %d объектов\n", max_entities);
	*count = 0;
	for (int i = 0; i < max_entities; i++) { 
		int x, y;
		do {
			x = rand() % (width - 2) + 1;
			y = rand() % (height - 2) + 1;
		} while (map[y][x] == 'D' || map[y][x] == 'U' || map[y][x] == '@');
		Entity e; //в е хранятся значения полей для одного объекта 
		e.x = x;
		e.y = y;
		e.is_alive = 1; //объект жив(существует)
		e.attack = 0; //урон 0(Деревья, камни и аптечки не могут драться)
		int chance = rand() % 100; // получаем число от 1 до 99(задаем веротяность сущности) 
		if (chance < 40) {
			e.type = ENT_TREE;
			e.symbol = 'T';
			e.max_hp = TREE_HP_BASE * level; //прочноть дерева 
			e.hp = e.max_hp; //текущая прочность-максимальная 
			e.drop_item_id = 1; //Записывает ID предмета, который выпадет при уничтожении дерева
		}
		else if (chance < 70) {
			e.type = ENT_ROCK; //Устанавливает тип объекта как «Камень»  
			e.symbol = 'R'; //символ отрисовки 
			e.max_hp = ROCK_HP_BASE * level;
			e.hp = e.max_hp;
			e.drop_item_id = 2; //Записывает ID предмета, который выпадет при добыче
		}
		else if (chance < 85) {
			e.type = ENT_HEAL;
			e.symbol = '+';
			e.max_hp = 1; //прочность аптечки 1 
			e.hp = 1;
			e.drop_item_id = 0; //Ставит ID предмета равным 0
		}
		else if (chance < 95) { // 10% шанс, что появится зверек
			e.type = ENT_ANIMAL;
			e.symbol = 'r'; 
			e.max_hp = 5 * level;
			e.hp = e.max_hp;
			e.attack = 0; // Он не бьет
			e.defense = 0; //сила атаки 
			e.drop_item_id = 3; // Выдадим ему Семена (ID 3) как ценный ресурс
		}
		else {
			// Монстр (15% шанс)
			e.type = ENT_MONSTER;
			e.symbol = 'M';
			e.max_hp = MONSTER_HP_BASE * level;
			e.hp = e.max_hp; //текущее здоровье макисмальное 
			e.attack = MONSTER_ATTACK_BASE * level; // Задает силу атаки монстра
			e.drop_item_id = 0;
			e.defense = 2 * level; // Защита растет с уровнем
		}
		if (*count < max_entities) { // Проверяем, есть ли еще место в массиве
			entities[*count] = e;    // Кладем объект
			(*count)++;              // Увеличиваем счетчик
		}
	}
	return entities; //возвращаем адрес на наш готовый массив
}
//функция взаимодействия с объектами 
void interact_with_entity(Player* p, Entity* e, char item_names[10][32],int level) { //принимает указатель на игрока, на сущность, массив строк
	SetConsoleOutputCP(1251); // Принудительно ставим кодировку для вывода
	if (p == NULL || e == NULL || e->is_alive == 0) return;
	if (e->type == ENT_TREE || e->type == ENT_ROCK) { //если объект является деревом или камнем 
		printf("\nВы бьете объект! Урон: %d\n", p->attack); //берем значение поля attack (сила удара) 
		e->hp -= p->attack; // Уменьшаем прочность
		p->stamina -= 2;    // Тратим 2 выносливости
		if (e->hp <= 0) {
			e->is_alive = 0; // Объект уничтожен
			printf("Объект уничтожен! Вы получили: %s\n", item_names[e->drop_item_id]);
			int free_slot = -1;
			for (int i = 0; i < INVENTORY_SIZE; i++) { //цикл по рюкзаку 
				if (p->inventory[i] == 0) { //если в текущем слоте 0
					free_slot = i;
					break;
				}
			}
			if (free_slot != -1) {
				p->inventory[free_slot] = e->drop_item_id; // Кладем предмет в пустой слот 
				printf("Предмет добавлен в слот %d.\n", free_slot);
			}
			else {
				printf("[Рюкзак полон!] Ресурс %s потерян.\n", item_names[e->drop_item_id]);
			}
		}
		else {
			printf("Осталось прочности: %d\n", e->hp);
		}
	}
	// Если это аптечка
	else if (e->type == ENT_HEAL) {
		p->hp += 20;
		if (p->hp > p->max_hp) p->hp = p->max_hp;
		p->stamina += 10; // Добавляем выносливость
		if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
		e->is_alive = 0;
		printf("\nВы подобрали аптечку! HP: %d/%d, Stamina: %d/%d\n", p->hp, p->max_hp, p->stamina, p->max_stamina);
	}
	// Обработка пугливого зверька
	else if (e->type == ENT_ANIMAL) {
		e->hp -= p->attack; // Наносим урон

		if (e->hp <= 0) {
			e->is_alive = 0;
			int reward_gold = 50 * level;
			p->gold += reward_gold;
			printf("\nВы поймали пугливого зверька! Получено %d золота.\n", reward_gold);
			// Выдаем ресурс
			int free_slot = -1;
			for (int i = 0; i < INVENTORY_SIZE; i++) {
				if (p->inventory[i] == 0) { free_slot = i; break; }
			}
			if (free_slot != -1) {
				p->inventory[free_slot] = e->drop_item_id;
				printf("Вы получили ценный ресурс: %s\n", item_names[e->drop_item_id]);
			}
			else {
				printf("[Рюкзак полон!] Ресурс потерян.\n");
			}
		}
		else {
			printf("\nВы пытаетесь поймать зверька, но он вырывается! (Осталось HP: %d)\n", e->hp);
		}
	}
	// Если это монстр
	else if (e->type == ENT_MONSTER) {
		// Считаем урон по монстру с учетом его защиты
		int damage_to_monster = p->attack - (e->defense / 2); // Считаем урон, который игрок наносит монстру
		if (damage_to_monster < 1) damage_to_monster = 1; // Минимум 1 урон
		e->hp -= damage_to_monster; //Отнимаем у монстра здоровье на посчитанный урон
		printf("\nВы ударили монстра! Урон: %d. У него осталось %d HP.\n", damage_to_monster, e->hp);
		if (e->hp <= 0) { //убит ли монстр 
			e->is_alive = 0;
			printf("Монстр побежден!\n");
			int monster_reward = 10 * level;
			p->gold += monster_reward;
			printf("Вы получили %d золота!\n", monster_reward);
			int drop_chance = rand() % 100; // выпадет ли трофей 
			if (drop_chance < 40) { // 40% шанс, что выпадет трофей
				// Ищем пустой слот в рюкзаке
				int free_slot = -1;
				for (int i = 0; i < INVENTORY_SIZE; i++) {
					if (p->inventory[i] == 0) {
						free_slot = i;
						break;
					}
				}
				if (free_slot != -1) {
					// Даем игроку, например, ID 3 или любой другой предмет
					int trophy_id = 3; // ID предмета, который выпадет
					p->inventory[free_slot] = trophy_id;
					printf("С монстра выпал трофей: %s! (Добавлен в слот %d)\n", item_names[trophy_id], free_slot);
				}
				else {
					printf("Монстр выронил трофей, но [Рюкзак полон!] Трофей потерян.\n");
				}
			}
		}
		else {
			int damage = e->attack - (p->defense / 2); //Урон=атака монстра минус (Защита игрока / 2)-бьет в ответ 
			if (damage < 1) damage = 1; //Минимум 1 урон (защита от нуля)
			p->hp -= damage;
			printf("\nМонстр ударил вас! Потеряно %d HP.\n", damage);
		}
	}
}

