/* Host fixture for the production weighted A* search. The world is deterministic;
 * no map or monster art, rendering or simulation state is needed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "coop.h"

#define AI_ROM
#define MONSTER_PATH_PROFILE
static uint8_t walk[MAX_ENEMIES], from_x[MAX_ENEMIES], from_y[MAX_ENEMIES];
static uint8_t monster71_path[MONSTER_TYPES];
unsigned coop_active, coop_members;
CoopPlayer coop_players[4];
static struct { int x, y, active; } golems[4];
static uint8_t fire[MAP_H][MAP_W];
static unsigned immune, allowed_steps;

unsigned game_monster_base_kind(unsigned kind) { return kind; }
unsigned game_monster_immunities(unsigned kind) { (void)kind; return immune; }
int game_spell_firewall_at(int x, int y) {
    return (unsigned)x < MAP_W && (unsigned)y < MAP_H && fire[y][x];
}
int game_spell_golem_position(unsigned n, int *x, int *y) {
    *x = golems[n].x;
    *y = golems[n].y;
    return golems[n].active;
}
int game_spell_golem_at(int x, int y, unsigned damage) {
    assert(!damage);
    for (unsigned n = 0; n < 4; n++)
        if (golems[n].active && golems[n].x == x && golems[n].y == y) return 1;
    return 0;
}
#include "path_directions.inc"

/* Model the additional first-step restrictions, including closed doors that
 * the search may allow on later moves. Other occupancy comes from the search. */
static int open_cell(const Game *g, int x, int y) {
    if ((unsigned)x >= MAP_W || (unsigned)y >= MAP_H || !g->map[y][x]) return 0;
    for (int p = 0; p < MAX_PROPS; ++p)
        if (game_prop_blocks(&g->props[p], x, y)) return 0;
    return 1;
}
static int can_step(const Game *g, int i, int dir) {
    int x = g->enemies[i].x, y = g->enemies[i].y;
    int dx = vx[dir], dy = vy[dir];
    return (allowed_steps & (1u << dir)) && open_cell(g, x + dx, y + dy)
        && (!dx || !dy || (open_cell(g, x + dx, y) && open_cell(g, x, y + dy)));
}
#include "path_search.inc"

static uint32_t seed;
static unsigned pick(unsigned limit) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % limit;
}
static int nearby(int center, int radius, int limit) {
    int x = center + (int)pick(2 * radius + 1) - radius;
    return x < 0 ? 0 : x >= limit ? limit - 1 : x;
}

static void run_case(unsigned id) {
    static const uint8_t props[] = {
        PROP_SARC, PROP_PURIFYING_FOUNTAIN, PROP_MURKY_FOUNTAIN,
        PROP_DOOR_L, PROP_DOOR_R, PROP_L2_DOOR_L, PROP_L2_DOOR_R,
        PROP_L3_DOOR_L, PROP_L3_DOOR_R, PROP_BARREL, PROP_CHEST, PROP_SHRINE_L
    };
    Game g = {0};
    seed = 0xd1a0979u ^ (id * 0x9e3779b9u);
    unsigned mode = id % 8;
    unsigned actor = pick(MAX_ENEMIES);
    int x = pick(MAP_W), y = pick(MAP_H);
    if (mode == 0) { x = 40; y = 40; }  /* Open and boxed-in targets. */
    if (mode == 1) x = pick(2) ? 0 : MAP_W - 1;
    if (mode == 2) y = pick(2) ? 0 : MAP_H - 1;
    int tx = nearby(x, mode == 3 ? 1 : mode == 4 ? 7 : 39, MAP_W);
    int ty = nearby(y, mode == 3 ? 1 : mode == 4 ? 7 : 39, MAP_H);
    if (mode == 0) { tx = 40 + (int)(id / 8 % 3) + 19; ty = 40; }
    g.x = tx;
    g.y = ty;

    memset(fire, 0, sizeof fire);
    memset(g.map, 1, sizeof g.map);
    if (mode == 0 && id & 8) {
        for (int row = 0; row < MAP_H; ++row) g.map[row][50] = 0;
    } else if (mode) {
        unsigned density = pick(50);
        for (int row = 0; row < MAP_H; ++row)
            for (int col = 0; col < MAP_W; ++col)
                g.map[row][col] = pick(100) >= density ? (uint8_t)(1 + pick(255)) : 0;
    }
    g.map[y][x] = g.map[ty][tx] = 1;
    for (unsigned n = 0; mode && n < 16; n++) {
        int fx = nearby(x, 5, MAP_W), fy = nearby(y, 5, MAP_H);
        fire[fy][fx] = 1;
    }
    if (mode == 3) fire[y][x] = 1; /* The start must not become a safe diagonal corner. */
    immune = pick(2) * 2;
    allowed_steps = mode == 4 ? pick(256) : 255;
    for (int p = 0; mode && p < MAX_PROPS; p++) {
        Prop *prop = &g.props[p];
        prop->x = nearby(x, 15, MAP_W);
        prop->y = nearby(y, 15, MAP_H);
        prop->kind = props[pick(sizeof props)];
        prop->state = pick(2);
    }
    memset(walk, 0, sizeof walk);
    for (int i = 0; mode && i < MAX_ENEMIES; ++i) {
        Enemy *e = &g.enemies[i];
        e->alive = pick(3);
        e->x = nearby(x, 11, MAP_W);
        e->y = nearby(y, 11, MAP_H);
        walk[i] = pick(2);
        from_x[i] = nearby(e->x, 1, MAP_W);
        from_y[i] = nearby(e->y, 1, MAP_H);
    }
    Enemy *e = &g.enemies[actor];
    e->kind = pick(3) ? 1 : MONSTER_DIABLO;
    monster71_path[e->kind] = pick(2) ? MONSTER_PATH_DOORS : 0;
    e->alive = 1;
    e->x = x;
    e->y = y;
    walk[actor] = 0;
    coop_active = mode && pick(2);
    coop_members = pick(16);
    for (unsigned n = 0; n < 4; ++n) {
        coop_players[n].x = nearby(x, 3, MAP_W);
        coop_players[n].y = nearby(y, 3, MAP_H);
        coop_players[n].hero.hp = pick(3);
        golems[n].x = nearby(x, 3, MAP_W);
        golems[n].y = nearby(y, 3, MAP_H);
        golems[n].active = mode && pick(2);
    }
    Game before;
    memcpy(&before, &g, sizeof g);
    int dir = monster_path_step(&g, actor, tx, ty);
    assert(!memcmp(&before, &g, sizeof g));
    assert(dir >= -1 && dir <= 7);
    assert(monster_path_expanded <= 384 && monster_path_frontier_peak <= 128);
    assert((monster_path_expanded == 0) == (monster_path_frontier_peak == 0));
    assert(dir == -1 || monster_path_expanded != 0);
    printf("%d %u %u\n", dir, monster_path_expanded, monster_path_frontier_peak);
    assert(monster_path_step(&g, actor, -1, ty) == -1);
    assert(monster_path_step(&g, actor, tx, MAP_H) == -1);
}

/* A sealed target cannot be reached diagonally. Reopen its only access
 * with fire immunity, then check that Diablo still refuses that fire. */
static void check_sealed_target(void) {
    Game g = {.x = 35, .y = 30};
    memset(g.map, 1, sizeof g.map);
    g.enemies[0] = (Enemy){.x = 30, .y = 30, .alive = 1, .kind = 1};
    g.map[29][35] = 0;
    g.enemies[1] = (Enemy){.x = 36, .y = 30, .alive = 1};
    golems[2].active = 1;
    golems[2].x = 35;
    golems[2].y = 31;
    fire[30][34] = 1;
    allowed_steps = 255;
    assert(monster_path_step(&g, 0, g.x, g.y) == -1);
    assert(monster_path_expanded == 0 && monster_path_frontier_peak == 0);
    immune = 2;
    assert(monster_path_step(&g, 0, g.x, g.y) == 0);
    assert(monster_path_expanded == 6 && monster_path_frontier_peak == 19);
    g.enemies[0].kind = MONSTER_DIABLO;
    assert(monster_path_step(&g, 0, g.x, g.y) == -1);
    assert(monster_path_expanded == 0 && monster_path_frontier_peak == 0);

    /* One tile beyond the search window, even a sealed target may yield
     * a valid partial path. At the edge itself it must not. */
    for (int tx = 50; tx <= 51; ++tx) {
        memset(g.map, 1, sizeof g.map);
        g.x = tx;
        g.map[30][tx - 1] = g.map[30][tx + 1] = 0;
        g.map[29][tx] = g.map[31][tx] = 0;
        int dir = monster_path_step(&g, 0, tx, 30);
        if (tx == 50) assert(dir == -1 && monster_path_expanded == 0);
        else assert(dir != -1 && monster_path_expanded == 384);
    }
}

int main(void) {
    check_sealed_target();
    for (unsigned id = 0; id < 8192; ++id) run_case(id);
    return 0;
}
