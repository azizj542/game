
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string.h>
#include "enemy.h"


#define PLAYER_FRAME_W   186
#define PLAYER_FRAME_H   259
#define PLAYER_FRAME_N     7
#define PLAYER_ANIM_SPD    6   /* frames SDL entre chaque frame sprite */

typedef struct {
    int frame;
    int timer;
    int moving;   /* 1 si le joueur bouge ce tick */
    int flip;     /* 1 si on va à gauche */
} PlayerAnim;

void player_anim_update(PlayerAnim* a)
{
    if (a->moving) {
        a->timer++;
        if (a->timer >= PLAYER_ANIM_SPD) {
            a->timer = 0;
            a->frame = (a->frame + 1) % PLAYER_FRAME_N;
        }
    } else {
        /* immobile → frame 0 (pose neutre) */
        a->frame  = 0;
        a->timer  = 0;
    }
}

void player_draw(SDL_Renderer* ren, SDL_Texture* tex,
                 PlayerAnim* a, SDL_Rect* dst)
{
    SDL_Rect src = {
        a->frame * PLAYER_FRAME_W, 0,
        PLAYER_FRAME_W, PLAYER_FRAME_H
    };
    SDL_RendererFlip flip = a->flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderCopyEx(ren, tex, &src, dst, 0, NULL, flip);
}


void fill_rect(SDL_Renderer* ren, int x, int y, int w, int h,
               Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, r, g, b, a);
    SDL_Rect rc = { x, y, w, h };
    SDL_RenderFillRect(ren, &rc);
}

void draw_border(SDL_Renderer* ren, int x, int y, int w, int h,
                 Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, r, g, b, a);
    SDL_Rect rc = { x, y, w, h };
    SDL_RenderDrawRect(ren, &rc);
}


#define MM_CELL     9
#define MM_VIEW_R   5
#define MM_DIAMETER (MM_VIEW_R * 2 + 1)
#define MM_SIZE     (MM_DIAMETER * MM_CELL)
#define MM_X0       (SCREEN_W - MM_SIZE - 12)
#define MM_Y0       12

void draw_minimap(SDL_Renderer* ren,
                  Item items[], int item_count,
                  Enemy* d1, Enemy* d2,
                  SDL_Rect* player)
{
    int pcol = (player->x + player->w / 2) / TILE_SIZE;
    int prow = (player->y + player->h / 2) / TILE_SIZE;

    /* Fond semi-transparent */
    fill_rect(ren, MM_X0-3, MM_Y0-3, MM_SIZE+6, MM_SIZE+6, 0,0,0,170);

    /* Tuiles */
    for (int dr = -MM_VIEW_R; dr <= MM_VIEW_R; dr++) {
        for (int dc = -MM_VIEW_R; dc <= MM_VIEW_R; dc++) {
            int mr = prow + dr;
            int mc = pcol + dc;
            int px = MM_X0 + (dc + MM_VIEW_R) * MM_CELL;
            int py = MM_Y0 + (dr + MM_VIEW_R) * MM_CELL;

            int is_wl = (mr < 0 || mr >= ROWS || mc < 0 || mc >= COLS)
                       ? 1 : (maze[mr][mc] == 1);
            int is_door = (mr == DOOR_ROW &&
                           (mc == DOOR_COL1 || mc == DOOR_COL2));
            if (is_door && !door_open_state) is_wl = 1;

            if (is_wl)
                fill_rect(ren, px, py, MM_CELL, MM_CELL, 35,55,95,180);
            else
                fill_rect(ren, px, py, MM_CELL, MM_CELL, 12,12,18,120);

            if (is_door && door_open_state && mr >= 0 && mr < ROWS)
                fill_rect(ren, px, py, MM_CELL, MM_CELL, 255,215,0,200);
        }
    }

    for (int i = 0; i < item_count; i++) {
        if (!items[i].active) continue;
        int kc = items[i].x / TILE_SIZE;
        int kr = items[i].y / TILE_SIZE;
        int dc = kc - pcol, dr = kr - prow;
        if (dc < -MM_VIEW_R || dc > MM_VIEW_R ||
            dr < -MM_VIEW_R || dr > MM_VIEW_R) continue;
        int px = MM_X0 + (dc+MM_VIEW_R)*MM_CELL + MM_CELL/3;
        int py = MM_Y0 + (dr+MM_VIEW_R)*MM_CELL + MM_CELL/3;
        fill_rect(ren, px, py, MM_CELL/3+1, MM_CELL/3+1, 255,220,0,220);
    }

    Enemy* es[2] = { d1, d2 };
    Uint8 ecols[2][4] = { {230,80,80,220}, {200,80,30,220} };
    for (int k = 0; k < 2; k++) {
        if (!es[k] || !es[k]->active) continue;
        int ec = (es[k]->rect.x + es[k]->rect.w/2) / TILE_SIZE;
        int er = (es[k]->rect.y + es[k]->rect.h/2) / TILE_SIZE;
        int dc = ec - pcol, dr = er - prow;
        if (dc < -MM_VIEW_R || dc > MM_VIEW_R ||
            dr < -MM_VIEW_R || dr > MM_VIEW_R) continue;
        int px = MM_X0 + (dc+MM_VIEW_R)*MM_CELL + MM_CELL/4;
        int py = MM_Y0 + (dr+MM_VIEW_R)*MM_CELL + MM_CELL/4;
        int sz = MM_CELL/2+1;
        fill_rect(ren, px, py, sz, sz,
                  ecols[k][0], ecols[k][1], ecols[k][2], ecols[k][3]);
        draw_border(ren, px-1, py-1, sz+2, sz+2, 255,255,255,160);
    }
    {
        int px = MM_X0 + MM_VIEW_R*MM_CELL + MM_CELL/4;
        int py = MM_Y0 + MM_VIEW_R*MM_CELL + MM_CELL/4;
        int sz = MM_CELL/2+2;
        fill_rect(ren, px, py, sz, sz, 80,220,80,255);
        fill_rect(ren, px+sz/2-1, py,        2,  sz, 255,255,255,200);
        fill_rect(ren, px,        py+sz/2-1, sz,   2, 255,255,255,200);
    }


    draw_border(ren, MM_X0,   MM_Y0,   MM_SIZE,   MM_SIZE,   60,130,200,220);
    draw_border(ren, MM_X0-2, MM_Y0-2, MM_SIZE+4, MM_SIZE+4, 30, 80,160,180);
}

void draw_score_hud(SDL_Renderer* ren, int score, int total)
{
    int bar_w  = 200;
    int bar_h  = 14;
    int bar_x  = 10;
    int bar_y  = SCREEN_H - bar_h - 10;
    int filled = (total > 0) ? (score * bar_w / total) : 0;

    fill_rect(ren, bar_x-2, bar_y-2, bar_w+4, bar_h+4, 0,0,0,180);
    fill_rect(ren, bar_x, bar_y, bar_w, bar_h, 40,40,40,200);
    fill_rect(ren, bar_x, bar_y, filled, bar_h, 255,210,0,230);
    draw_border(ren, bar_x, bar_y, bar_w, bar_h, 120,120,120,200);

    for (int i = 0; i < total && i < 20; i++) {
        int cx = bar_x + i * (bar_w / total);
        int cy = bar_y - 14;
        if (i < score)
            fill_rect(ren, cx, cy, 8, 8, 255,210,0,230);
        else
            fill_rect(ren, cx, cy, 8, 8, 60,60,60,180);
    }
}

/* ── Main ─────────────────────────────────────────────────────────── */
int main(void)
{
    srand((unsigned)SDL_GetTicks());

    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);

    SDL_Window*   win = SDL_CreateWindow("Minimap Demo",
                            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                            SCREEN_W, SCREEN_H, 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1,
                            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    maze_set_level(1);
    door_open_state = 0;

 
    SDL_Rect player = { TILE_SIZE + 4, TILE_SIZE + 4, 20, 30 };
    SDL_Texture* player_tex = IMG_LoadTexture(ren, "carrr.png");
    if (!player_tex)
        SDL_Log("Erreur carrr.png : %s", IMG_GetError());

    PlayerAnim panim = { 0, 0, 0, 0 };

   
    Item items[MAX_ITEMS];
    items_init(items, MAX_ITEMS);
    int score = 0;

    /* ── Sprite sheet ennemi : 4 frames 155x173 ── */
    SDL_Texture* sheet = IMG_LoadTexture(ren, "monster_sheet.png");
    if (!sheet)
        SDL_Log("Erreur monster_sheet.png : %s", IMG_GetError());

    /* ── Ennemis ── */
    Enemy dragon, dragon2;
    memset(&dragon,  0, sizeof(Enemy));
    memset(&dragon2, 0, sizeof(Enemy));
    enemy_init(&dragon,  10.0f * TILE_SIZE, 5.0f * TILE_SIZE, sheet);
    enemy_init(&dragon2,  6.0f * TILE_SIZE, 8.0f * TILE_SIZE, sheet);
    dragon2.anim.frame = 2; /* décalage de phase */

    int running = 1;
    SDL_Event ev;

    while (running) {

        /* ── Événements ── */
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            if (ev.type == SDL_KEYDOWN &&
                ev.key.keysym.sym == SDLK_ESCAPE) running = 0;
        }

        /* ── Déplacement joueur ── */
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        int spd = 3;
        int nx = player.x, ny = player.y;
        int moved = 0;

        if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A])
            { nx -= spd; panim.flip = 1; moved = 1; }
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D])
            { nx += spd; panim.flip = 0; moved = 1; }
        if (keys[SDL_SCANCODE_UP]    || keys[SDL_SCANCODE_W])
            { ny -= spd; moved = 1; }
        if (keys[SDL_SCANCODE_DOWN]  || keys[SDL_SCANCODE_S])
            { ny += spd; moved = 1; }

        if (!is_wall(nx, player.y, player.w, player.h)) player.x = nx;
        if (!is_wall(player.x, ny, player.w, player.h)) player.y = ny;

        panim.moving = moved;
        player_anim_update(&panim);

  
        score += items_collect(items, MAX_ITEMS, &player);

   
        float cx = player.x + player.w / 2.0f;
        float cy = player.y + player.h / 2.0f;
        enemy_update(&dragon,  cx, cy);
        enemy_update(&dragon2, cx, cy);

   
        SDL_SetRenderDrawColor(ren, 20, 20, 30, 255);
        SDL_RenderClear(ren);

        maze_draw(ren, door_open_state);
        items_draw(items, MAX_ITEMS, ren);

 
        if (player_tex) {
            player_draw(ren, player_tex, &panim, &player);
        } else {
            SDL_SetRenderDrawColor(ren, 80, 220, 80, 255);
            SDL_RenderFillRect(ren, &player);
        }

 
        enemy_draw(&dragon,  ren);
        enemy_draw(&dragon2, ren);

   
        draw_minimap(ren, items, MAX_ITEMS, &dragon, &dragon2, &player);

   
        draw_score_hud(ren, score, MAX_ITEMS);

        SDL_RenderPresent(ren);
    }

 
    if (player_tex) SDL_DestroyTexture(player_tex);
    if (sheet)      SDL_DestroyTexture(sheet);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
