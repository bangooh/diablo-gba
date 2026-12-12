/* Exercise the EZ4 page interface instead of the generic host flash mock. */
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include "flash.h"

static int alias, page, writes = -1;
static uint8_t backup[FLASH_BYTES], raw[FLASH_BYTES];

void ez4_host_page(unsigned code) {
    assert(code == 0x10 || code == 0x20);
    page = !alias && code == 0x20;
}
uint8_t ez4_host_read(unsigned i) {
    assert(i < 65536);
    return raw[page * 65536 + i];
}
void ez4_host_write(unsigned i, uint8_t b) {
    assert(i < 65536);
    if (writes == 0) return;
    if (writes > 0) writes--;
    raw[page * 65536 + i] = b;
}

int main(void) {
    const unsigned n = 65448, v = 131;
    memset(raw, 255, FLASH_BYTES);
    assert(flash_save_empty());
    uint8_t old = 9, now = 19, prev;
    FlashPatch p = { n - 1, 1, &old };
    assert(flash_save_patch(n, v, &p, 1, 1));
    assert(flash_save_read_range(&prev, n, v, n - 1, 1) && prev == old);
    memcpy(backup, raw, FLASH_BYTES);

    /* Firmware exposing the same physical page twice must never erase it. */
    p.data = &now;
    alias = 1;
    assert(!flash_save_patch(n, v, &p, 1, 0));
    assert(!memcmp(raw, backup, FLASH_BYTES));
    alias = 0;

    const unsigned cuts[] = {0, 1, 2, 3, 5, 48000, 65539, 65540, 65541, 100000,
                             131000, 131003, 131004, 131005, 131006, 131007};
    for (unsigned i = 0; i < sizeof(cuts) / sizeof(*cuts); i++) {
        memcpy(raw, backup, FLASH_BYTES);
        writes = cuts[i];
        assert(!flash_save_patch(n, v, &p, 1, 0));
        assert(flash_save_read_range(&prev, n, v, n - 1, 1) && prev == old);
        writes = -1;
    }
    assert(flash_save_patch(n, v, &p, 1, 0));
    assert(flash_save_read_range(&prev, n, v, n - 1, 1) && prev == now);
    raw[65536 + 32] ^= 1;
    assert(flash_save_read_range(&prev, n, v, n - 1, 1) && prev == old);
    puts("EZ4 page selection, alias protection, 16 interrupted writes and checksum recovery passed");
}
