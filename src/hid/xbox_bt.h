#ifndef XBOX360_BT_XBOX_H
#define XBOX360_BT_XBOX_H

#include "ds4_bt.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Tamanho do payload de vibracao Xbox HID (8 bytes sem cabecalho HIDP). */
#define XBOX_BT_RUMBLE_PAYLOAD_LEN 8u
/** Tamanho do quadro HIDP DATA|OUTPUT 0x03 para Xbox BR/EDR (0xA2 + 0x03 + 8 bytes). */
#define XBOX_BT_OUTPUT_REPORT_LEN  10u

/**
 * Retorna true quando o nome Bluetooth indica um controle da familia Xbox.
 */
bool xbox_bt_name_matches(const char *name);

/**
 * Decodifica um relatorio de entrada Xbox BLE/HOGP (15..16 bytes crus da
 * caracteristica GATT HID Report 0x2A4D, sem cabecalho 0xA1 nem Report ID).
 * Retorna 0 em sucesso, negativo se truncado/invalido.
 */
int xbox_bt_parse_ble_report(const uint8_t *payload, size_t len,
                             const bt_button_map_t *map,
                             x360_gamepad_state_t *out_state,
                             uint32_t *out_raw_mask);

/**
 * Decodifica um relatorio Bluetooth Classico (BR/EDR) HIDP DATA|INPUT do Xbox
 * (0xA1 0x01 ... para controle principal ou 0xA1 0x02 ... para botao Guide).
 * Quando chega 0xA1 0x02, atualiza apenas o bit X360_BTN_GUIDE em *out_state.
 * Retorna 0 em sucesso, negativo se invalido.
 */
int xbox_bt_parse_hidp_report(const uint8_t *hidp, size_t len,
                              x360_gamepad_state_t *out_state);

/**
 * Monta os 8 bytes de payload do relatorio de vibracao Xbox (Report ID 0x03),
 * usado tanto em GATT Write Command (BLE) quanto dentro do quadro 0xA2 0x03 (BR/EDR).
 */
size_t xbox_bt_build_rumble_payload(uint8_t *out, size_t out_len,
                                    uint8_t small_motor, uint8_t large_motor);

/**
 * Monta o quadro HIDP DATA|OUTPUT completo (10 bytes: 0xA2, 0x03, 8 bytes)
 * para vibracao em controles Xbox BR/EDR.
 */
size_t xbox_bt_build_hidp_rumble(uint8_t *out, size_t out_len,
                                 uint8_t small_motor, uint8_t large_motor);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_XBOX_H */
