#ifndef ENEMY_H
#define ENEMY_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#define SCREEN_W         960
#define SCREEN_H         640
#define TILE_SIZE         40
#define COLS             (SCREEN_W / TILE_SIZE)
#define ROWS             (SCREEN_H / TILE_SIZE)

#define ENEMY_WIDTH       34
#define ENEMY_HEIGHT      34
#define ENEMY_MAX_HP       4
#define ENEMY_BASE_SPEED   3
#define SLOW_SPEED         1
#define SLOW_DURATION    150
#define CHASE_RADIUS     250
#define ROAM_CHANGE       90
#define MAX_ITEMS         10
#define ITEM_SIZE         16
#define DOOR_COL1         11
#define DOOR_COL2         12
#define DOOR_ROW           0

extern int door_open_state;
extern int current_level;

typedef struct {
    int frame;
    int frame_count;
    int frame_w;
    int frame_h;
    int timer;
    int anim_speed;
} Anim;

typedef struct { int x, y, active; } Item;

typedef enum { STATE_ALIVE, STATE_HURT, STATE_DEAD } EnemyState;
typedef enum { AI_ROAM, AI_CHASE }                   AIState;

typedef struct {
    float x, y;
    float vx, vy;
    int   speed;
    int   slow_timer;
    int   roam_timer;
    int   hp;
    EnemyState state;
    AIState    ai;
    int active;
    SDL_Texture* texture;
    SDL_Rect rect;
    int hit_timer;
    Anim anim;
} Enemy;

/* Maze */
extern int maze[ROWS][COLS];
void maze_init(void);
void maze_set_level(int level);
int  maze_get_level(void);
void maze_draw(SDL_Renderer* ren, int door_open);
int  is_wall(float x, float y, int w, int h);
void maze_set_dynamic_wall(int r, int c);

/* Animation */
void anim_update(Anim* a);
void anim_draw(SDL_Renderer* ren, SDL_Texture* tex,
               Anim* a, SDL_Rect* dst, int flip);

/* Items */
void items_init(Item items[], int count);
void items_draw(Item items[], int count, SDL_Renderer* ren);
int  items_collect(Item items[], int count, SDL_Rect* player);

/* Enemy */
void enemy_init(Enemy* e, float x, float y, SDL_Texture* tex);
void enemy_update(Enemy* e, float px, float py);
void enemy_take_damage(Enemy* e, int dmg);
void enemy_on_hit_player(Enemy* e);
void enemy_draw(Enemy* e, SDL_Renderer* ren);
void enemy_draw_healthbar(Enemy* e, SDL_Renderer* ren);
void enemy_pick_direction_pub(Enemy* e);

/* Collision */
int  check_collision_BB(SDL_Rect* a, SDL_Rect* b);
void handle_player_enemy_collision(SDL_Rect* player, Enemy* e, int* player_hp);

#endif
