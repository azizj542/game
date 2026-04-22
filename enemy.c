#include "enemy.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* ══════════════════════════════ MAZE ══════════════════════════════ */

static const int level_1_maze[ROWS][COLS] __attribute__((unused)) = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,1,0,1,0,0,0,0,1,1,0,1,1,1,0,1,0,1},
    {1,0,1,0,0,0,0,1,0,1,0,1,1,0,1,0,0,0,0,1,0,1,0,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1},
    {1,1,1,0,1,0,1,1,1,1,0,1,1,0,1,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,1,1,0,1},
    {1,0,1,1,0,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
    {1,1,1,0,1,0,1,1,1,1,0,1,1,0,1,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,1,0,0,0,0,1,0,1,0,1,1,0,1,0,0,0,0,1,0,1,0,1},
    {1,0,1,1,0,1,1,1,0,1,0,0,0,0,1,1,0,1,1,1,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

static const int level_2_maze[ROWS][COLS] __attribute__((unused)) = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1},
    {1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,1,1,0,1,0,1,1,0,1},
    {1,0,1,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,1},
    {1,0,1,1,1,0,1,0,1,1,1,1,1,1,0,1,0,1,1,1,0,1,0,1},
    {1,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,1,0,1,0,0,0,1},
    {1,1,1,0,1,1,1,0,1,0,1,1,0,1,1,1,0,1,0,1,1,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,1,0,1},
    {1,0,1,1,1,0,1,1,1,0,1,0,1,1,0,1,1,1,1,1,0,1,0,1},
    {1,0,0,0,1,0,0,0,1,0,1,0,0,1,0,0,0,0,0,1,0,0,0,1},
    {1,1,1,0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,1,0,0,0,0,1},
    {1,0,1,1,1,0,1,1,1,1,0,1,1,1,0,1,0,1,1,0,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1},
    {1,1,1,0,1,1,1,1,0,1,1,1,0,1,1,1,0,1,0,1,1,1,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

int maze[ROWS][COLS];
/* Cached random mazes so we can regenerate both levels together on reset. */
static int maze_level_1_cache[ROWS][COLS];
static int maze_level_2_cache[ROWS][COLS];
int door_open_state = 0;
int current_level = 1;
static int dynamic_wall_r = -1;
static int dynamic_wall_c = -1;

enum {
    CELL_ROWS   = (ROWS - 1) / 2,
    CELL_COLS   = (COLS - 1) / 2,
    CELL_TOTAL  = CELL_ROWS * CELL_COLS
};

static void maze_generate_random_into(int out[ROWS][COLS], int level) {
    /* Start fully walled. We'll carve passages like a classic odd-grid maze. */
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            out[r][c] = 1;
        }
    }

    int visited[CELL_ROWS][CELL_COLS];
    for (int r = 0; r < CELL_ROWS; r++) {
        for (int c = 0; c < CELL_COLS; c++) {
            visited[r][c] = 0;
        }
    }

    int stack_r[CELL_TOTAL];
    int stack_c[CELL_TOTAL];
    int top = 0;

    /* Two levels start from different corners for variety. */
    int start_cell_r = (level == 2) ? (CELL_ROWS - 1) : 0;
    int start_cell_c = (level == 2) ? (CELL_COLS - 1) : 0;
    if (start_cell_r < 0) start_cell_r = 0;
    if (start_cell_c < 0) start_cell_c = 0;

    visited[start_cell_r][start_cell_c] = 1;
    out[2*start_cell_r + 1][2*start_cell_c + 1] = 0;
    stack_r[top] = start_cell_r;
    stack_c[top] = start_cell_c;
    top++;

    while (top > 0) {
        int cr = stack_r[top - 1];
        int cc = stack_c[top - 1];

        int cand_r[4];
        int cand_c[4];
        int cand_count = 0;

        if (cr > 0 && !visited[cr - 1][cc]) {
            cand_r[cand_count] = cr - 1;
            cand_c[cand_count] = cc;
            cand_count++;
        }
        if (cr + 1 < CELL_ROWS && !visited[cr + 1][cc]) {
            cand_r[cand_count] = cr + 1;
            cand_c[cand_count] = cc;
            cand_count++;
        }
        if (cc > 0 && !visited[cr][cc - 1]) {
            cand_r[cand_count] = cr;
            cand_c[cand_count] = cc - 1;
            cand_count++;
        }
        if (cc + 1 < CELL_COLS && !visited[cr][cc + 1]) {
            cand_r[cand_count] = cr;
            cand_c[cand_count] = cc + 1;
            cand_count++;
        }

        if (cand_count == 0) {
            top--;
            continue;
        }

        int pick = rand() % cand_count;
        int nr = cand_r[pick];
        int nc = cand_c[pick];

        visited[nr][nc] = 1;

        int tr = 2*cr + 1;
        int tc = 2*cc + 1;
        int ntr = 2*nr + 1;
        int ntc = 2*nc + 1;
        int br = (tr + ntr) / 2;
        int bc = (tc + ntc) / 2;

        out[br][bc]   = 0; /* carve corridor */
        out[ntr][ntc] = 0; /* carve next cell */

        stack_r[top] = nr;
        stack_c[top] = nc;
        top++;
    }

    /* Ensure important fixed spawn tiles are always empty.
       (Enemies/player spawn positions are hard-coded in main.c.) */
    const int SAFE_HALF = 2; /* 5x5 carved safe zone */
    for (int dr = -SAFE_HALF; dr <= SAFE_HALF; dr++) {
        for (int dc = -SAFE_HALF; dc <= SAFE_HALF; dc++) {
            int rr = 1 + dr;   int cc = 1 + dc;  /* player spawn tile (1,1) */
            if (rr > 0 && rr < ROWS-1 && cc > 0 && cc < COLS-1) out[rr][cc] = 0;
        }
    }
    for (int dr = -SAFE_HALF; dr <= SAFE_HALF; dr++) {
        for (int dc = -SAFE_HALF; dc <= SAFE_HALF; dc++) {
            int rr = 14 + dr;  int cc = 22 + dc; /* dragon spawn tile */
            if (rr > 0 && rr < ROWS-1 && cc > 0 && cc < COLS-1) out[rr][cc] = 0;
        }
    }
    for (int dr = -SAFE_HALF; dr <= SAFE_HALF; dr++) {
        for (int dc = -SAFE_HALF; dc <= SAFE_HALF; dc++) {
            int rr = 13 + dr;  int cc = 3 + dc;  /* dragon2 spawn tile */
            if (rr > 0 && rr < ROWS-1 && cc > 0 && cc < COLS-1) out[rr][cc] = 0;
        }
    }

    /* Make sure the tiles just below both door columns are reachable. */
    int door_above_row = DOOR_ROW + 1;
    if (door_above_row >= 0 && door_above_row < ROWS) {
        out[door_above_row][DOOR_COL1] = 0;
        out[door_above_row][DOOR_COL2] = 0; /* note: DOOR_COL2 is even, so we force it */
    }

    /* Also guarantee the player start tile is empty. */
    if (ROWS > 1 && COLS > 1) out[1][1] = 0;
}

static void maze_copy_from_cache(int level) {
    current_level = (level == 2) ? 2 : 1;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            maze[r][c] = (current_level == 2)
                ? maze_level_2_cache[r][c]
                : maze_level_1_cache[r][c];
        }
    }
}

void maze_set_level(int level) {
    const int (*src)[COLS] = (level == 2) ? level_2_maze : level_1_maze;
    current_level = (level == 2) ? 2 : 1;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            maze[r][c] = src[r][c];
        }
    }
}

int maze_get_level(void) {
    return current_level;
}

void maze_regenerate_all(void) {
    maze_set_level(1);
}

void maze_init(void) {
    maze_set_level(1);
}

void maze_set_dynamic_wall(int r, int c) {
    if (r < 0 || c < 0) {
        dynamic_wall_r = -1;
        dynamic_wall_c = -1;
        return;
    }
    dynamic_wall_r = r;
    dynamic_wall_c = c;
}

void maze_draw(SDL_Renderer* ren, int door_open) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            SDL_Rect tile = { c*TILE_SIZE, r*TILE_SIZE, TILE_SIZE, TILE_SIZE };
            int is_door   = (r == DOOR_ROW &&
                            (c == DOOR_COL1 || c == DOOR_COL2));
            int is_dyn = (r == dynamic_wall_r && c == dynamic_wall_c);
            if (is_dyn) {
                SDL_SetRenderDrawColor(ren, 35, 55, 95, 255);
                SDL_RenderFillRect(ren, &tile);
                SDL_SetRenderDrawColor(ren, 60, 90, 150, 255);
                SDL_RenderDrawRect(ren, &tile);
            } else if (is_door) {
                if (door_open) {
                    /* open — golden passable tile */
                    SDL_SetRenderDrawColor(ren, 255, 200, 0, 255);
                    SDL_RenderFillRect(ren, &tile);
                } else {
                    /* closed — dark gold wall */
                    SDL_SetRenderDrawColor(ren, 120, 80, 0, 255);
                    SDL_RenderFillRect(ren, &tile);
                    SDL_SetRenderDrawColor(ren, 180, 120, 0, 255);
                    SDL_RenderDrawRect(ren, &tile);
                }
            } else if (maze[r][c] == 1) {
                SDL_SetRenderDrawColor(ren, 35, 55, 95, 255);
                SDL_RenderFillRect(ren, &tile);
                SDL_SetRenderDrawColor(ren, 60, 90, 150, 255);
                SDL_RenderDrawRect(ren, &tile);
            } else {
                SDL_SetRenderDrawColor(ren, 12, 12, 18, 255);
                SDL_RenderFillRect(ren, &tile);
            }
        }
    }
}

int is_wall(float x, float y, int w, int h) {
    int pts[4][2] = {
        {(int)x,       (int)y      },
        {(int)(x+w-1), (int)y      },
        {(int)x,       (int)(y+h-1)},
        {(int)(x+w-1), (int)(y+h-1)},
    };
    for (int i = 0; i < 4; i++) {
        int col = pts[i][0] / TILE_SIZE;
        int row = pts[i][1] / TILE_SIZE;
        if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return 1;

        /* Moving wall always blocks movement. */
        if (row == dynamic_wall_r && col == dynamic_wall_c) return 1;

        /* door tiles: only block when door is closed */
        if (row == DOOR_ROW && (col == DOOR_COL1 || col == DOOR_COL2)) {
            if (!door_open_state) return 1;
            else continue;
        }

        if (maze[row][col] == 1) return 1;
    }
    return 0;
}

/* ══════════════════════════════ ANIMATION ══════════════════════════════ */

void anim_update(Anim* a) {
    a->timer++;
    if (a->timer >= a->anim_speed) {
        a->timer = 0;
        a->frame = (a->frame + 1) % a->frame_count;
    }
}

void anim_draw(SDL_Renderer* ren, SDL_Texture* tex,
               Anim* a, SDL_Rect* dst, int flip) {
    SDL_Rect src = {
        a->frame * a->frame_w,
        0,
        a->frame_w,
        a->frame_h
    };
    SDL_RendererFlip f = flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderCopyEx(ren, tex, &src, dst, 0, NULL, f);
}

/* ══════════════════════════════ ITEMS ══════════════════════════════ */

void items_init(Item items[], int count) {
    int placed   = 0;
    int attempts = 0;

    while (placed < count && attempts < 10000) {
        attempts++;
        int col = 1 + rand() % (COLS - 2);
        int row = 1 + rand() % (ROWS - 2);

        if (maze[row][col] == 1)  continue;
        if (row <= 2 && col <= 2) continue;

        int x = col * TILE_SIZE + (TILE_SIZE - ITEM_SIZE) / 2;
        int y = row * TILE_SIZE + (TILE_SIZE - ITEM_SIZE) / 2;

        if (is_wall(x, y, ITEM_SIZE, ITEM_SIZE)) continue;

        int overlap = 0;
        for (int i = 0; i < placed; i++) {
            if (items[i].x == x && items[i].y == y) {
                overlap = 1; break;
            }
        }
        if (overlap) continue;

        items[placed].x      = x;
        items[placed].y      = y;
        items[placed].active = 1;
        placed++;
    }
}

void items_draw(Item items[], int count, SDL_Renderer* ren) {
    for (int i = 0; i < count; i++) {
        if (!items[i].active) continue;
        SDL_SetRenderDrawColor(ren, 255, 220, 0, 255);
        SDL_Rect r = { items[i].x, items[i].y, ITEM_SIZE, ITEM_SIZE };
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, 200, 160, 0, 255);
        SDL_RenderDrawRect(ren, &r);
    }
}

int items_collect(Item items[], int count, SDL_Rect* player) {
    int collected = 0;
    for (int i = 0; i < count; i++) {
        if (!items[i].active) continue;
        SDL_Rect ir = { items[i].x, items[i].y, ITEM_SIZE, ITEM_SIZE };
        if (check_collision_BB(player, &ir)) {
            items[i].active = 0;
            collected++;
        }
    }
    return collected;
}

/* ══════════════════════════════ ENEMY ══════════════════════════════ */

void enemy_init(Enemy* e, float x, float y, SDL_Texture* tex) {
    e->x          = x;
    e->y          = y;
    e->vx         = ENEMY_BASE_SPEED;
    e->vy         = 0;
    e->speed      = ENEMY_BASE_SPEED;
    e->slow_timer = 0;
    e->roam_timer = 0;
    e->hp         = ENEMY_MAX_HP;
    e->state      = STATE_ALIVE;
    e->ai         = AI_ROAM;
    e->active     = 1;
    e->texture    = tex;
    e->hit_timer  = 0;
    e->rect       = (SDL_Rect){ (int)x, (int)y, ENEMY_WIDTH, ENEMY_HEIGHT };

    e->anim.frame       = 0;
    e->anim.frame_count = 4;
    e->anim.frame_w     = 155;
    e->anim.frame_h     = 173;
    e->anim.timer       = 0;
    e->anim.anim_speed  = 8;
}

void enemy_pick_direction_pub(Enemy* e) {
    int dirs[4][2] = {
        { e->speed, 0}, {-e->speed, 0},
        {0,  e->speed}, {0, -e->speed}
    };
    /* shuffle */
    for (int i = 3; i > 0; i--) {
        int j = rand() % (i + 1);
        int tx = dirs[i][0], ty = dirs[i][1];
        dirs[i][0] = dirs[j][0]; dirs[i][1] = dirs[j][1];
        dirs[j][0] = tx;         dirs[j][1] = ty;
    }
    /* AND — both axes must be free */
    for (int i = 0; i < 4; i++) {
        if (!is_wall(e->x + dirs[i][0], e->y, ENEMY_WIDTH, ENEMY_HEIGHT) &&
            !is_wall(e->x, e->y + dirs[i][1], ENEMY_WIDTH, ENEMY_HEIGHT)) {
            e->vx = dirs[i][0];
            e->vy = dirs[i][1];
            return;
        }
    }
    /* fallback: try each axis independently */
    for (int i = 0; i < 4; i++) {
        if (!is_wall(e->x + dirs[i][0], e->y, ENEMY_WIDTH, ENEMY_HEIGHT)) {
            e->vx = dirs[i][0];
            e->vy = 0;
            return;
        }
        if (!is_wall(e->x, e->y + dirs[i][1], ENEMY_WIDTH, ENEMY_HEIGHT)) {
            e->vx = 0;
            e->vy = dirs[i][1];
            return;
        }
    }
}

/* ══════════════════════════════ CHASE PATHFINDING ═══════════════════════ */
static int tile_is_wall(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return 1;

    /* Doors are special: they only become passable when opened. */
    if (r == DOOR_ROW && (c == DOOR_COL1 || c == DOOR_COL2)) {
        return door_open_state ? 0 : 1;
    }

    return maze[r][c] == 1;
}

/* Choose the next tile toward the player using BFS on the tile grid. */
static int chase_choose_next_tile(int sr, int sc, int tr, int tc,
                                   int* out_nr, int* out_nc) {
    if (sr == tr && sc == tc) {
        *out_nr = sr;
        *out_nc = sc;
        return 1;
    }
    if (tile_is_wall(sr, sc) || tile_is_wall(tr, tc)) return 0;

    const int N = ROWS * COLS;
    int queue[N];
    int qh = 0, qt = 0;

    int prev[N];
    for (int i = 0; i < N; i++) prev[i] = -1;

    int start = sr * COLS + sc;
    int target = tr * COLS + tc;
    prev[start] = start; /* mark visited */
    queue[qt++] = start;

    const int drs[4] = { 0, 0, 1, -1 };
    const int dcs[4] = { 1, -1, 0, 0 };

    while (qh < qt) {
        int cur = queue[qh++];
        if (cur == target) break;
        int cr = cur / COLS;
        int cc = cur % COLS;
        for (int k = 0; k < 4; k++) {
            int nr = cr + drs[k];
            int nc = cc + dcs[k];
            if (tile_is_wall(nr, nc)) continue;
            int ni = nr * COLS + nc;
            if (prev[ni] != -1) continue;
            prev[ni] = cur;
            queue[qt++] = ni;
        }
    }

    if (prev[target] == -1) return 0;

    /* Reconstruct: walk backwards from target to find the tile after start. */
    int cur = target;
    while (prev[cur] != start && prev[cur] != cur) {
        cur = prev[cur];
    }
    int nr = cur / COLS;
    int nc = cur % COLS;
    *out_nr = nr;
    *out_nc = nc;
    return 1;
}

void enemy_update(Enemy* e, float px, float py) {
    if (!e->active || e->state == STATE_DEAD) return;
    if (e->hit_timer > 0) e->hit_timer--;

    /* speed restore after slow */
    if (e->slow_timer > 0) {
        e->slow_timer--;
        e->speed = SLOW_SPEED;
        if (e->slow_timer == 0)
            e->speed = ENEMY_BASE_SPEED;
    }

    /* AI state */
    float dx   = px - e->x;
    float dy   = py - e->y;
    float dist = sqrtf(dx*dx + dy*dy);
    e->ai = (dist < CHASE_RADIUS) ? AI_CHASE : AI_ROAM;

    if (e->ai == AI_CHASE) {
        /* chase player */
        float nx  = e->x + (dx > 0 ?  e->speed : -e->speed);
        float ny  = e->y + (dy > 0 ?  e->speed : -e->speed);
        int moved = 0;

        if (fabsf(dx) > fabsf(dy)) {
            if (!is_wall(nx, e->y, ENEMY_WIDTH, ENEMY_HEIGHT))
                { e->x = nx; moved = 1; }
            else if (!is_wall(e->x, ny, ENEMY_WIDTH, ENEMY_HEIGHT))
                { e->y = ny; moved = 1; }
        } else {
            if (!is_wall(e->x, ny, ENEMY_WIDTH, ENEMY_HEIGHT))
                { e->y = ny; moved = 1; }
            else if (!is_wall(nx, e->y, ENEMY_WIDTH, ENEMY_HEIGHT))
                { e->x = nx; moved = 1; }
        }
        if (!moved) enemy_pick_direction_pub(e);

    } else {
        /* roam randomly */
        e->roam_timer--;
        if (e->roam_timer <= 0) {
            enemy_pick_direction_pub(e);
            e->roam_timer = ROAM_CHANGE + rand() % 60;
        }

        float nx = e->x + e->vx;
        float ny = e->y + e->vy;

        if (!is_wall(nx, e->y, ENEMY_WIDTH, ENEMY_HEIGHT))
            e->x = nx;
        else {
            e->vx = -e->vx;
            e->roam_timer = 0;
        }

        if (!is_wall(e->x, ny, ENEMY_WIDTH, ENEMY_HEIGHT))
            e->y = ny;
        else {
            e->vy = -e->vy;
            e->roam_timer = 0;
        }
    }

    e->rect.x = (int)e->x;
    e->rect.y = (int)e->y;
}

void enemy_on_hit_player(Enemy* e) {
    e->slow_timer = SLOW_DURATION;
    e->speed      = SLOW_SPEED;
}

void enemy_take_damage(Enemy* e, int dmg) {
    if (!e->active || e->state == STATE_DEAD) return;
    e->hp -= dmg;
    e->hit_timer = 20;
    printf("Dragon touché ! HP: %d/%d\n", e->hp, ENEMY_MAX_HP);
    if (e->hp <= 0) {
        e->hp     = 0;
        e->state  = STATE_DEAD;
        e->active = 0;
        printf("Dragon neutralisé !\n");
    } else if (e->hp <= ENEMY_MAX_HP / 2) {
        e->state = STATE_HURT;
    }
}

void enemy_draw_healthbar(Enemy* e, SDL_Renderer* ren) {
    if (!e->active) return;
    int bx    = e->rect.x;
    int by    = e->rect.y - 10;
    int seg_w = ENEMY_WIDTH / ENEMY_MAX_HP;

    for (int i = 0; i < ENEMY_MAX_HP; i++) {
        SDL_Rect seg = { bx + i*seg_w+1, by, seg_w-2, 7 };
        if (i < e->hp) {
            switch (e->hp) {
                case 4:  SDL_SetRenderDrawColor(ren,   0,220,  0,255); break;
                case 3:  SDL_SetRenderDrawColor(ren, 180,220,  0,255); break;
                case 2:  SDL_SetRenderDrawColor(ren, 220,140,  0,255); break;
                default: SDL_SetRenderDrawColor(ren, 220, 40,  0,255); break;
            }
        } else {
            SDL_SetRenderDrawColor(ren, 50, 50, 50, 255);
        }
        SDL_RenderFillRect(ren, &seg);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderDrawRect(ren, &seg);
    }
}

void enemy_draw(Enemy* e, SDL_Renderer* ren) {
    if (!e->active) return;

    if (e->hit_timer > 0 && (e->hit_timer/3)%2)
        SDL_SetTextureColorMod(e->texture, 255, 255, 255);
    else if (e->state == STATE_HURT)
        SDL_SetTextureColorMod(e->texture, 255, 80, 80);
    else
        SDL_SetTextureColorMod(e->texture, 255, 255, 255);

    anim_update(&e->anim);
    int flip = (e->vx < 0);
    anim_draw(ren, e->texture, &e->anim, &e->rect, flip);
    enemy_draw_healthbar(e, ren);
}

/* ════════════════════════════ COLLISION ════════════════════════════ */

int check_collision_BB(SDL_Rect* a, SDL_Rect* b) {
    return SDL_HasIntersection(a, b);
}

void handle_player_enemy_collision(SDL_Rect* player, Enemy* e, int* player_hp) {
    if (!e->active) return;
    if (check_collision_BB(player, &e->rect)) {
        *player_hp -= 1;
        enemy_on_hit_player(e);
    }
}		
