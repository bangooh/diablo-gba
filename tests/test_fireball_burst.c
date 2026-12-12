/* Compare the production fireball burst to the original nine-ray loop.
 * Link with --gc-sections as for test_monster_hazards.c. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HAZARD_ROM
#include "arrows.c"

ItemEffects item_effects;
HeroProgress hero_progress;
unsigned dungeon_level=13, coop_active, coop_turn, coop_members;
CoopPlayer coop_players[4];
const MonsterDef monster_defs[MONSTER_TYPES] = {0};
unsigned game_monster_level(unsigned kind){(void)kind;return 40;}
unsigned game_monster_base_level(unsigned kind){(void)kind;return 26;}
unsigned game_monster_accuracy(unsigned kind,int secondary){(void)kind;(void)secondary;return 45;}
unsigned game_armor(void){return 0;}
unsigned game_block_chance(const Game *g,unsigned level){(void)g;(void)level;return 20;}
unsigned game_recovery_duration(unsigned cls,int block){(void)cls;return block?3:4;}
unsigned game_hero_class(void){return 0;}
unsigned game_spell_absorb(Game *g,unsigned d){(void)g;return d;}
unsigned game_spell_absorb_q6(Game *g,unsigned d){(void)g;return d;}
void coop_capture(Game *g,unsigned p){coop_players[p].hero.hp=g->hp;}
void coop_select(Game *g,unsigned p){g->hp=coop_players[p].hero.hp;g->x=coop_players[p].x;g->y=coop_players[p].y;coop_turn=p;}
int game_monster_missile_target(const Game *g,int i){(void)g;(void)i;return 1;}
int game_finale_protected(unsigned kind){(void)kind;return 0;}
unsigned game_monster_immunities(unsigned kind){(void)kind;return 0;}
unsigned game_monster_armor(unsigned kind){(void)kind;return 0;}
int game_spell_stoned(unsigned i){(void)i;return 0;}
void game_damage_enemy_environment(Game *g,int i,int d,unsigned e){(void)e;g->enemies[i].hp-=d;}

static unsigned checks;
int game_walkable(const Game *g,int x,int y){
    ++checks;
    if((unsigned)x>=MAP_W||(unsigned)y>=MAP_H||!g->map[y][x])return 0;
    for(int i=0;i<MAX_PROPS;i++)
        if(game_prop_blocks(&g->props[i],x,y))return 0;
    return 1;
}

static void nine_rays(Game *g,Arrow *a){
    int x=(a->x+128)>>8,y=(a->y+128)>>8;
    static const int8_t dx[9]={0,0,0,1,1,1,-1,-1,-1},dy[9]={0,1,-1,0,-1,1,0,1,-1};
    for(unsigned i=0;i<9;i++)
        if(hostile_line(g,a->start_x,a->start_y,x+dx[i],y+dy[i]))
            hostile_hit(g,a,x+dx[i],y+dy[i]);
    a->last_x=x;a->last_y=y;a->vx=a->vy=0;
    a->direction|=HOSTILE_BURST;
    a->life=9;
}

int main(void){
    unsigned cases=0, old_checks=0, new_checks=0, hp_changes=0, second_hits=0;
    hero_progress.level=15;
    for(unsigned mode=0;mode<3;mode++) /* solo, four players, trap */
    for(int wall=0;wall<8;wall++)
    for(int s=0;s<8;s++)
    for(int yy=-2;yy<=2;yy++)
    for(int xx=-2;xx<=2;xx++)
    for(int roll=0;roll<8;roll++){
        int x=wall==6?1:wall==7?MAP_W-2:40,y=40;
        static const int8_t sx[8]={3,2,0,-3,-3,-2,0,3},sy[8]={0,3,3,2,0,-3,-3,-2};
        int dx=sx[s],dy=sy[s];
        if((unsigned)(x+dx)>=MAP_W)dx=-dx;
        if((unsigned)(x+xx)>=MAP_W)continue;
        Game g={.x=x+xx,.y=y+yy,.hp=roll==0?0:roll==1?4:100,.swing_target=-1};
        memset(g.map,1,sizeof g.map);
        if(wall==1)g.map[y][x]=0;
        if(wall==2)g.map[y+1][x]=0;
        if(wall==3)g.map[y][x-1]=0;
        if(wall==4||wall==5)g.props[0]=(Prop){x,y,PROP_DOOR_L,wall==5};
        g.enemies[1]=(Enemy){.x=x+1,.y=y,.hp=100,.alive=1};
        Arrow a={.x=x*256+roll*32-128,.y=y*256+127-roll*32,.vx=120,.vy=-32,
                 .start_x=x+dx,.start_y=y+dy,.owner=mode==2?HOSTILE_TRAP_OWNER:2,
                 .direction=HOSTILE_PROJECTILE,.reserved=mode==2?GAME_TRAP_FIREBOLT:0,
                 .damage=12,.fire=SPELL_FIREBALL};
        coop_active=mode==1;coop_turn=0;coop_members=15;
        for(int i=0;i<4;i++){
            coop_players[i].x=i?x+i-2:g.x;
            coop_players[i].y=i?y+1:g.y;
            coop_players[i].hero.hp=i?70:g.hp;
        }
        item_effects.resist[0]=(roll&1)?50:0;
        item_effects.usable=(roll&2)?(1u<<EQUIP_SHIELD):0;
        bow_rng=0x9e3779b9u*(1u+cases);
        int direct=xx==0&&yy==0&&hostile_hit(&g,&a,x,y);
        Game expected;
        Arrow expected_arrow;
        CoopPlayer initial[4],expected_players[4];
        memcpy(&expected,&g,sizeof g);
        memcpy(&expected_arrow,&a,sizeof a);
        memcpy(initial,coop_players,sizeof initial);
        unsigned initial_rng=bow_rng,initial_turn=coop_turn;
        checks=0;
        nine_rays(&expected,&expected_arrow);
        unsigned expected_rng=bow_rng,expected_turn=coop_turn;
        memcpy(expected_players,coop_players,sizeof expected_players);
        if(!mode)old_checks+=checks;
        unsigned expected_checks=checks;
        memcpy(coop_players,initial,sizeof initial);
        bow_rng=initial_rng;coop_turn=initial_turn;checks=0;
        hp_changes+=expected.hp!=g.hp;
        second_hits+=!mode&&direct&&expected.hp!=g.hp;
        hostile_burst(&g,&a,a.x-a.vx,a.y-a.vy);
        if(!mode)new_checks+=checks;
        else assert(checks==expected_checks);
        assert(!memcmp(&g,&expected,sizeof g));
        assert(!memcmp(&a,&expected_arrow,sizeof a));
        assert(!memcmp(coop_players,expected_players,sizeof expected_players));
        assert(bow_rng==expected_rng&&coop_turn==expected_turn);
        ++cases;
    }
    assert(hp_changes&&second_hits&&new_checks<old_checks);
    printf("Enemy fireballs: %u bursts, %u hero HP changes, %u second center hits, solo walk checks %u -> %u PASS\n",
           cases,hp_changes,second_hits,old_checks,new_checks);
}
