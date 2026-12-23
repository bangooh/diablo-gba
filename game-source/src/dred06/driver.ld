/* Partial link. The game's normal linker places flash.o in ROM. */
OUTPUT_ARCH(arm)
SECTIONS {
 .text : { *(.text*) *(.leaf) *(.extra) }
 /DISCARD/ : { *(.comment*) *(.ARM.attributes*) }
}
