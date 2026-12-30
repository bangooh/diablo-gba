#pragma once
#include <stdint.h>
typedef struct {
 unsigned role,members,active,errors,packets;
 uint8_t radio,slave,search,error;
} LinkState;
extern LinkState link_state;
void link_open(void);
void link_close(void);
int link_host(void);
int link_search(void);
int link_find(void);
void w_disconnect(unsigned slot);
void w_host_io(const uint16_t *tx,unsigned n,uint16_t rx[4][8]);
int w_guest_io(const uint16_t *reply,uint16_t *rx);
int w_radio_present(void);
void w_radio_stop(void);
int w_radio_host(void);
int w_radio_search(void);
int w_radio_find(void);
void w_radio_kick(unsigned slot);
int w_radio_send(const uint16_t *data,unsigned words);
int w_radio_recv(uint16_t *data,unsigned host);
int w_radio_scan(void);
