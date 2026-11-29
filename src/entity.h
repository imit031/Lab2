#include "player.h"
#ifndef ENTITY_H
#define ENTITY_H
#define TREE_HP_BASE 10
#define ROCK_HP_BASE 15
#define MONSTER_HP_BASE 20
#define MONSTER_ATTACK_BASE 5
typedef enum {
    ENT_TREE = 0,  // Дерево
    ENT_ROCK = 1,  // Камень
    ENT_HEAL = 2,    // Аптечка/целебный куст
    ENT_MONSTER = 3,
    ENT_ANIMAL = 4  
} EntityType;
typedef struct {
    EntityType type;  // Тип объекта
    char symbol;      // Символ для отрисовки
    int x, y;         
    int hp, max_hp;  
    int attack;       // Урон
    int drop_item_id; // ID предмета, который выпадет при уничтожении
    int is_alive;     // 1 - существует, 0 - уничтожен/собран
    int defense; // Защита монстра
} Entity;
Entity* generate_entities(char** map, int height, int width, int level, int* count);
void interact_with_entity(Player* p, Entity* e, char item_names[10][32],int level);
#endif
