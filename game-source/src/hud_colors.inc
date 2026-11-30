/* Devilution PrintChar remaps the font's brightest gray240 to blue178,
 * yellow194 or red224. These RGB5 targets come from the original Town.PAL.
 * Use the nearest immutable scene color; never modify terrain palette slots
 * or select a dungeon water-animation entry. Gamma remains a display step. */
enum { HUD_WHITE=0, HUD_BLUE=1, HUD_GOLD=2, HUD_RED=3, HUD_MENU=4 };
static UI_FN unsigned hud_color_index(unsigned color){return fixed_ui_index(color<5?color:HUD_WHITE);}
