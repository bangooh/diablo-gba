#include <assert.h>
#include <stdio.h>
#include "coop.h"

unsigned coop_active, dungeon_level;
static unsigned cls;
unsigned game_hero_class(void) { return cls; }
ItemEffects item_effects;
const ItemDef item_defs[ITEM_COUNT] = {0};
const BaseItemDef base_item_defs[BASE_ITEM_COUNT] = {
    {.misc=21, .spell=SPELL_HEAL},
    {.misc=22, .spell=SPELL_RESURRECT},
    {.misc=22, .spell=SPELL_LIGHTNING},
    {.misc=22, .spell=SPELL_RESURRECT},
};
const BaseItemDef *item_base(unsigned kind) { (void)kind; return base_item_defs; }
int item_is_staff(const Item *it) { return it->kind==ITEM_STAFF; }
#include "loot_and_armor.inc"

/* Isolate maximum life drain from random damage, gear and other hit effects.
 * A Mana Shield can keep the character alive throughout the drain. */
static const uint8_t monster71_native[MONSTER_TYPES] = {3, 1};
#define game_block_chance(...) 50
#define game_items_recalc() ((void)0)
#define game_max_hp() (hero_progress.max_hp_q6 >> 6)
#define game_player_damage(...) 0
#define game_damage_enemy(...) ((void)0)
#define game_recovery_duration(...) 1
#include "physical_hit.inc"
#undef game_block_chance
#undef game_items_recalc
#undef game_max_hp
#undef game_player_damage
#undef game_damage_enemy
#undef game_recovery_duration

static void check_life_drain(void) {
    Game g = {.hp=31};
    hero_progress.level=2;
    hero_progress.max_hp_q6=1985;
    for(unsigned i=0;i<31;i++)receive_physical(&g,0,0,0,0,1,99,1);
    assert(g.hp==1 && hero_progress.max_hp_q6==64);
    for(unsigned hp=64;hp<=192;hp++){
        hero_progress.max_hp_q6=hp;
        receive_physical(&g,0,0,0,0,1,0,1);  /* blocked */
        receive_physical(&g,0,0,0,0,1,99,0); /* projectile */
        receive_physical(&g,0,1,0,0,1,99,1); /* another monster */
        assert(hero_progress.max_hp_q6==hp);
        receive_physical(&g,0,0,0,0,1,99,1);
        assert(hero_progress.max_hp_q6==(hp>128?hp-64:64));
    }
}

static void check_loot(void) {
    unsigned replaced_books=0, replaced_scrolls=0;
    for(dungeon_level=1;dungeon_level<=16;dungeon_level++){
        unsigned books[SPELL_MAX], count=0;
        for(unsigned s=1;s<=SPELL_MAX;s++)
            if(spell_defs[s].book&&spell_defs[s].book<=dungeon_level)books[count++]=s;
        for(unsigned seed=0;seed<1024;seed++){
            /* Original order and duplicate scroll entries matter to stored seeds. */
            unsigned expected=books[item_seed(seed)%count];
            if(!(item_seed(seed^0x87u)&3))
                expected=128|base_item_defs[item_seed(seed^0x99u)%4].spell;
            coop_active=1;
            Item party=item_create_level(ITEM_BOOK_FIRE,seed,2*dungeon_level);
            assert(party.flags==expected);
            coop_active=0;
            Item solo=item_create_level(ITEM_BOOK_FIRE,seed,2*dungeon_level);
            assert((solo.flags&128)==(expected&128));
            assert(game_spell_supported(solo.flags&127));
            assert((solo.flags&127)!=SPELL_HEAL_OTHER&&(solo.flags&127)!=SPELL_RESURRECT);
            if(expected==SPELL_HEAL_OTHER)replaced_books++;
            else if(expected==(128|SPELL_RESURRECT))replaced_scrolls++;
            else assert(solo.flags==expected);
        }
    }
    assert(replaced_books&&replaced_scrolls);
    assert(game_spell_supported(SPELL_HEAL_OTHER)&&game_spell_supported(SPELL_RESURRECT));
}

int main(void) {
    check_life_drain();
    check_loot();
    ItemEffects preview={.armor=-8,.stats={0,0,20,0}};
    item_effects=(ItemEffects){.armor=12,.stats={0,0,19,0}};
    assert(game_armor_for(&preview)==0&&game_armor()==15);
    item_effects=preview;
    assert(game_armor()==0);
    for(cls=0;cls<3;cls++){
        game_progress_init(&hero_progress,cls);
        assert(!game_has_spendable_points());
        hero_progress.points=1;
        assert(game_has_spendable_points());
        hero_progress.strength=game_stat_limit(cls,0);
        hero_progress.magic=game_stat_limit(cls,1);
        hero_progress.dexterity=game_stat_limit(cls,2);
        hero_progress.vitality=game_stat_limit(cls,3);
        assert(!game_has_spendable_points()&&hero_progress.points==1);
        hero_progress.magic--;
        assert(game_has_spendable_points());
    }
    puts("Item checks passed for Black Death HP, 16,384 paired solo/co-op rolls, armor and all class caps.");
}
