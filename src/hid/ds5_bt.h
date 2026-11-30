#ifndef XBOX360_BT_DS5_H
#define XBOX360_BT_DS5_H

#include "ds4_bt.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BT_PAD_DS4 = 0,
    BT_PAD_DUALSENSE = 1,
    BT_PAD_XBOX_CLASSIC = 2,
    BT_PAD_XBOX_BLE = 3
} bt_pad_kind_t;

/** Tamanho do quadro HIDP DATA|OUTPUT 0x31 do DualSense sobre Bluetooth (0xA2 + 78 bytes). */
#define DS5_BT_OUTPUT_REPORT_LEN 79u

/**
 * Retorna true quando o nome Bluetooth indica um controle DualSense (PS5).
 */
bool ds5_bt_name_matches(const char *name);

/**
 * Retorna a mascara dos 5 LEDs de jogador do DualSense para o jogador 1..4.
 */
uint8_t ds5_bt_player_leds(uint8_t player);

/**
 * Parse a DualSense Bluetooth HIDP DATA|INPUT payload (0xA1 0x01 ... or 0xA1 0x31 ...).
 * Returns 0 on success, negative if unsupported or truncated.
 */
int ds5_bt_parse_hidp_report(const uint8_t *hidp, size_t len,
                             x360_gamepad_state_t *out_state);

/**
 * Same as ds5_bt_parse_hidp_report(), applying a custom button mapping table
 * and optionally returning the unmapped raw physical button bitmask (*out_raw_mask).
 */
int ds5_bt_parse_hidp_mapped(const uint8_t *hidp, size_t len,
                             const bt_button_map_t *map,
                             x360_gamepad_state_t *out_state,
                             uint32_t *out_raw_mask);

/**
 * Sela o CRC32 IEEE do quadro de saida Bluetooth 0x31 (79 bytes, bytes 75..78).
 */
void ds5_bt_seal_output(uint8_t *report);

/**
 * Monta o quadro HIDP DATA|OUTPUT 0x31 do DualSense (79 bytes) com motores de
 * vibracao e, opcionalmente, barra de luz RGB + LEDs de jogador.
 * Retorna DS5_BT_OUTPUT_REPORT_LEN em sucesso ou 0 se o buffer for insuficiente.
 */
size_t ds5_bt_build_output_report(uint8_t *out, size_t out_len,
                                  uint8_t seq,
                                  uint8_t small_motor, uint8_t large_motor,
                                  uint8_t player_leds,
                                  uint8_t r, uint8_t g, uint8_t b,
                                  bool set_led);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_DS5_H */
