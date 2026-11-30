#ifndef BT_HID_LINK_H
#define BT_HID_LINK_H

#include "../hid/ds4_bt.h"
#include "../hid/ds5_bt.h"
#include "../hid/xbox_bt.h"
#include "../ble/ble_smp.h"
#include "../ble/ble_hogp.h"
#include <stddef.h>
#include <stdint.h>

#define BT_HID_SLOTS 2

/* Liga o relatorio do controle no estado que o plugin publica no XamInput. */
void bt_hid_link_bind(int slot, x360_gamepad_state_t *report, bool *ps);

/* Informa o modelo conhecido (DS4/DualSense/Xbox) e o jogador (1..4) do slot. */
void bt_hid_link_set_kind(int slot, bt_pad_kind_t kind, uint8_t player);
bt_pad_kind_t bt_hid_link_kind(int slot);

/* Abre HID Control e Interrupt (BR/EDR) no ACL autenticado. 0 se o primeiro L2CAP entrou na fila. */
int bt_hid_link_start(int slot, uint16_t acl_handle);

/* Abre sessao BLE SMP + HOGP (Xbox Series / One S BLE) em um handle LE conectado. */
int bt_hid_link_start_ble(int slot, uint16_t acl_handle,
                          uint8_t local_addr_type, const uint8_t local_addr[6],
                          uint8_t peer_addr_type, const uint8_t peer_addr[6],
                          const uint8_t *stored_ltk, uint16_t stored_ediv,
                          const uint8_t *stored_rand8,
                          ble_smp_start_enc_fn start_enc, void *enc_ctx);
void bt_hid_link_on_ble_encrypted(int slot);
bool bt_hid_link_ble_bonded_keys(int slot, uint8_t out_ltk[16],
                                 uint16_t *out_ediv, uint8_t out_rand8[8]);

void bt_hid_link_stop(int slot);

/* Bytes de um URB bulk IN (um ou mais pacotes HCI ACL, com sobra zerada). */
void bt_hid_link_on_acl(const uint8_t *data, size_t len);

/* Quadro de vibracao 0x11. 0 se o canal HID desse slot aceitou. */
int bt_hid_link_output(int slot, const uint8_t *data, size_t len);

/* Reenvia o quadro de saida enquanto o HID estiver aberto. O DS4 cai sem isso. */
void bt_hid_link_tick(uint64_t now_ms);

#endif
