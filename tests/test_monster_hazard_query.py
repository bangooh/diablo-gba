"""Compare the actual reordered AI predicate with its former behavior."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
def function(path,marker):
 s=path.read_text();a=s.index(marker);b=s.index('{',a);n=1;e=b+1
 while n:n+=(s[e]=='{')-(s[e]=='}');e+=1
 return s[a:e]
hazard=function(root/'game-source/src/monster_ai.c','static int monster_hazard_free(')
lookup=function(root/'game-source/src/spells.c','int game_spell_firewall_at(')
program=r'''
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
enum {MAP_W=80,MAP_H=80,PERSISTENT_SLOTS=16,SPELL_FIREWALL=6,MONSTER_DIABLO=44};
typedef struct {unsigned kind;} Enemy;
typedef struct {Enemy enemies[2];} Game;
static struct {uint8_t spell,x,y;} persistent[16];
static unsigned effect_mask,immunity,base_kind,immunity_calls;
static unsigned game_monster_immunities(unsigned kind){(void)kind;immunity_calls++;return immunity;}
static unsigned game_monster_base_kind(unsigned kind){(void)kind;return base_kind;}
''' + lookup + '\n' + hazard + r'''
static int legacy(const Game*g,int i,int x,int y){
 unsigned kind=g->enemies[i].kind;
 return ((game_monster_immunities(kind)&2)&&game_monster_base_kind(kind)!=MONSTER_DIABLO)||!game_spell_firewall_at(x,y);
}
int main(void){
 unsigned cases=0;
 for(unsigned layout=0;layout<4;layout++){
  memset(persistent,0,sizeof persistent);effect_mask=layout?4:0;
  for(unsigned i=0;i<16;i++)if(layout>=2||i==0){persistent[i].spell=i%3?SPELL_FIREWALL:7;persistent[i].x=i*5;persistent[i].y=i*3;}
  persistent[0].spell=SPELL_FIREWALL;
  if(layout==3)effect_mask|=3; /* unrelated stone/effect bits */
  for(unsigned kind=0;kind<242;kind++)for(immunity=0;immunity<8;immunity++)for(unsigned alias=0;alias<2;alias++){
   base_kind=alias?MONSTER_DIABLO:kind;Game game={{{kind},{kind}}},saved=game;
   for(int cell=-2;cell<18;cell++){
    int x=cell*5,y=cell*3;unsigned before=immunity_calls;
    int result=monster_hazard_free(&game,0,x,y);
    if(!game_spell_firewall_at(x,y))assert(immunity_calls==before);
    assert(result==legacy(&game,0,x,y));assert(!memcmp(&game,&saved,sizeof game));cases++;
   }
  }
 }
 printf("Monster firewall predicate: %u exact comparisons, no-firewall immunity bypass PASS\n",cases);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(program)
 subprocess.run(['cc','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-fsanitize=undefined','-fno-sanitize-recover=all',str(p/'test.c'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
