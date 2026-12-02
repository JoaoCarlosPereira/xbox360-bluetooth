#ifndef XBOX360_BT_HCI_LE_H
#define XBOX360_BT_HCI_LE_H

#include "hci_core.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* HCI LE Controller Commands (OGF = 0x08 -> opcode base 0x2000) */
#define HCI_OP_LE_SET_EVENT_MASK        0x2001u
#define HCI_OP_LE_SET_SCAN_PARAMS       0x200Bu
#define HCI_OP_LE_SET_SCAN_ENABLE       0x200Cu
#define HCI_OP_LE_CREATE_CONNECTION     0x200Du
#define HCI_OP_LE_CREATE_CONN_CANCEL    0x200Eu
#define HCI_OP_LE_START_ENCRYPTION      0x2019u

/* HCI LE Meta Event */
#define HCI_EVT_LE_META                 0x3Eu
#define HCI_LE_SUBEVT_CONN_COMPLETE     0x01u
#define HCI_LE_SUBEVT_ADV_REPORT        0x02u

/* BLE Address Types */
#define HCI_LE_ADDR_PUBLIC              0x00u
#define HCI_LE_ADDR_RANDOM              0x01u

/* GAP Appearance & Service UUIDs for HID Gamepad discovery */
#define BLE_APPEARANCE_HID_GENERIC      0x03C0u
#define BLE_APPEARANCE_JOYSTICK         0x03C3u
#define BLE_APPEARANCE_GAMEPAD          0x03C4u
#define BLE_UUID_HID_SERVICE            0x1812u

typedef struct {
    uint8_t  status;
    uint16_t handle;
    uint8_t  role;
    uint8_t  peer_addr_type;
    uint8_t  peer_addr[6];
    uint16_t conn_interval;
    uint16_t conn_latency;
    uint16_t supervision_timeout;
} hci_le_conn_complete_t;

typedef struct {
    uint8_t  event_type;
    uint8_t  addr_type;
    uint8_t  bd_addr[6];
    int8_t   rssi;
    uint16_t appearance;
    bool     has_hid_service;
    char     name[32];
} hci_le_adv_item_t;

/* Builders de parametros HCI LE (retornam tamanho dos parametros escritos em out). */
uint8_t hci_le_params_set_event_mask(uint8_t out[8]);
uint8_t hci_le_params_set_scan(uint8_t out[7], bool active,
                               uint16_t interval_slots, uint16_t window_slots);
uint8_t hci_le_params_scan_enable(uint8_t out[2], bool enable, bool filter_duplicates);
uint8_t hci_le_params_create_conn(uint8_t out[25], uint8_t peer_addr_type,
                                  const uint8_t peer_addr[6]);
uint8_t hci_le_params_start_encryption(uint8_t out[28], uint16_t handle,
                                       const uint8_t rand8[8], uint16_t ediv,
                                       const uint8_t ltk[16]);

/* Decoders de HCI_EVT_LE_META (evt[0] == 0x3E). */
int hci_le_decode_conn_complete(const uint8_t *evt, size_t len,
                                hci_le_conn_complete_t *out);
int hci_le_decode_adv_reports(const uint8_t *evt, size_t len,
                              hci_le_adv_item_t *out_items, size_t max_items);

/* Retorna true quando o anuncio BLE e um gamepad HID (Appearance 0x03C4, UUID 0x1812 ou nome Xbox). */
bool hci_le_adv_is_gamepad(const hci_le_adv_item_t *item);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_HCI_LE_H */
