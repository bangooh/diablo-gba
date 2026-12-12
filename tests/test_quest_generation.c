#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "coop.h"
#include "world.h"
#include "world_rooms.h"
#include "theme_rooms.h"

static _Alignas(8) uint8_t arena[160000];
uint8_t *dungeon_workspace=arena;
static Game g;

#ifdef QUEST_FIXTURE
#define QUEST_FN
unsigned dungeon_level,coop_active,coop_campaign_active;
uint32_t campaign_seed;
QuestProgress quest_progress;
uint16_t quest_valor_cell,quest_banner_cell,quest_water_cell,quest_king_cell;
static const uint8_t late_warlord_objects[1][3]={{0}};
uint32_t item_seed(uint32_t s){(void)s;return 0;}
int game_item_space(const Game *game,int x,int y){return game->map[y][x]!=0;}
#include "placement.inc"

int main(void){
    dungeon_level=5;
    quest_progress.state[9]=1;
    assert(game_quest_prop_limit()==MAX_PROPS-2);
    quest_progress.state[0]=2;
    assert(game_quest_prop_limit()==MAX_PROPS-3);
    for(int x=0;x<MAX_PROPS;x++)world_door_add(&g,x,7,12);
    for(int i=0;i<MAX_PROPS;i++)assert(!!g.props[i].kind==(i<MAX_PROPS-3));
    coop_active=1;
    assert(game_quest_prop_limit()==MAX_PROPS-2);
    coop_campaign_active=1;
    assert(game_quest_prop_limit()==MAX_PROPS-3);

    /* The first valid 3x3 in scan order is disconnected. A closed door
     * leads from the stairs to the second room, and stays closed. */
    g=(Game){.x=5,.y=35,.down_x=70,.down_y=70};
    dungeon_level=6;
    quest_progress.state[14]=1;
    quest_valor_cell=55*80+55;
    for(int y=5;y<10;y++)for(int x=5;x<10;x++)g.map[y][x]=1;
    for(int x=5;x<=20;x++)g.map[35][x]=1;
    for(int y=32;y<39;y++)for(int x=20;x<27;x++)g.map[y][x]=1;
    g.props[0]=(Prop){15,35,PROP_L2_DOOR_L,0};
    late_spawn(&g);
    assert(g.props[1].kind==PROP_BONE_BOOK && g.props[1].x>=20 && g.props[1].y>=32);
    assert(g.props[2].kind==PROP_BONE_ENTRY && !g.props[0].state);
    Game saved=g;
    late_spawn(&g);
    assert(!memcmp(&g,&saved,sizeof g));
    puts("Quest slot and disconnected-room fixtures passed");
}
#else
/* Terrain tables are real. These bitmap pointers are never dereferenced. */
uint8_t town_collision[1152];
const uint8_t asset_world_l1[1],asset_world_l2[1],asset_world_l3[1],asset_world_l4[1];
void audio_quest_complete(void){}
int game_region_floor(Game *game,unsigned level){abort();}

static void generate(int level,int seed){
    memset(&g,0,sizeof g);
    g.hp=1;
    campaign_seed=seed;
    dungeon_level=level;
    game_cave_policy=2;
    game_quest_init(&quest_progress,seed);
    game_generate_dungeon(&g,game_floor_seed(seed,level));
}

/* Independent cardinal flood with opened doors and broken barrels. */
static int accessible(const Prop *target,int radius){
    unsigned char seen[80][80]={0};
    int queue[6400],head=0,tail=0;
    queue[tail++]=80*g.y+g.x;
    seen[g.y][g.x]=1;
    while(head<tail){
        int cell=queue[head++],x=cell%80,y=cell/80;
        if(abs(x-target->x)+abs(y-target->y)<=radius)return 1;
        static const int step[][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(int d=0;d<4;d++){
            int nx=x+step[d][0],ny=y+step[d][1];
            if((unsigned)nx>=80||(unsigned)ny>=80||seen[ny][nx]||!game_walkable(&g,nx,ny))continue;
            seen[ny][nx]=1;
            queue[tail++]=80*ny+nx;
        }
    }
    return 0;
}

int main(int argc,char **argv){
    int n=atoi(argv[1]),both=0;
    for(int seed=1;seed<=n;seed++){
        generate(5,seed);
        if(quest_progress.state[0]&&quest_progress.state[9]){
            int stands=0,books=0,pedestals=0,rocks=0;
            both++;
            for(int i=0;i<MAX_PROPS;i++){
                stands+=g.props[i].kind==PROP_ROCK_STAND;
                books+=g.props[i].kind==PROP_VALOR_BOOK;
                pedestals+=g.props[i].kind==PROP_VALOR_PEDESTAL;
            }
            for(int i=0;i<MAX_DROPS;i++)if(g.drops[i].active&&g.drops[i].kind==ITEM_MAGIC_ROCK){
                rocks++;
                assert(game_quest_pickable(&g,&g.drops[i]));
                g.drops[i]=(Drop){0};
            }
            assert(stands==1&&books==1&&pedestals==1&&rocks==1);
            game_quest_spawn(&g);
            for(int i=0;i<MAX_DROPS;i++)assert(!g.drops[i].active||g.drops[i].kind!=ITEM_MAGIC_ROCK);
        }
        generate(6,seed);
        int book=-1,entry=-1;
        for(int i=0;i<MAX_PROPS;i++){
            unsigned k=g.props[i].kind;
            if(game_prop_is_door(k)||game_prop_is_barrel(k))g.props[i].state=1;
            if(k==PROP_BONE_BOOK)book=i;
            if(k==PROP_BONE_ENTRY)entry=i;
        }
        assert(book>=0&&entry>=0&&accessible(&g.props[book],1));
        assert(game_late_use(&g,book)&&accessible(&g.props[entry],0));
    }
    printf("Floor 5 dual quests: %d, floor 6 books and entries: %d passed\n",both,n);
}
#endif
