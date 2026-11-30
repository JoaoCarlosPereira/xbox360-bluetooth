#include "ds5_bt.h"
#include <string.h>

static int16_t u8_to_s16_axis(uint8_t v, bool invert_y) {
    int32_t centered = (int32_t)v - 128;
    int32_t scaled = centered * 256;
    if (invert_y) {
        scaled = -scaled;
    }
    if (scaled > 32767) scaled = 32767;
    if (scaled < -32768) scaled = -32768;
    return (int16_t)scaled;
}

static uint32_t decode_hat_raw(uint8_t hat) {
    switch (hat & 0x0Fu) {
        case 0: return (1u << BT_RAW_BIT_DPAD_UP);
        case 1: return (1u << BT_RAW_BIT_DPAD_UP) | (1u << BT_RAW_BIT_DPAD_RIGHT);
        case 2: return (1u << BT_RAW_BIT_DPAD_RIGHT);
        case 3: return (1u << BT_RAW_BIT_DPAD_RIGHT) | (1u << BT_RAW_BIT_DPAD_DOWN);
        case 4: return (1u << BT_RAW_BIT_DPAD_DOWN);
        case 5: return (1u << BT_RAW_BIT_DPAD_DOWN) | (1u << BT_RAW_BIT_DPAD_LEFT);
        case 6: return (1u << BT_RAW_BIT_DPAD_LEFT);
        case 7: return (1u << BT_RAW_BIT_DPAD_LEFT) | (1u << BT_RAW_BIT_DPAD_UP);
        default: return 0u;
    }
}

static char to_lower_ascii(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

bool ds5_bt_name_matches(const char *name) {
    static const char needle[] = "dualsense";
    if (!name) return false;
    for (size_t i = 0; name[i]; i++) {
        size_t j = 0;
        while (needle[j] && name[i + j] &&
               to_lower_ascii(name[i + j]) == needle[j]) {
            j++;
        }
        if (!needle[j]) return true;
    }
    return false;
}

uint8_t ds5_bt_player_leds(uint8_t player) {
    switch (player) {
        case 1u: return 0x04u; /* centro */
        case 2u: return 0x0Au; /* 2 LEDs */
        case 3u: return 0x15u; /* 3 LEDs */
        case 4u: return 0x1Bu; /* 4 LEDs */
        default: return 0x04u;
    }
}

int ds5_bt_parse_hidp_mapped(const uint8_t *hidp, size_t len,
                             const bt_button_map_t *map,
                             x360_gamepad_state_t *out_state,
                             uint32_t *out_raw_mask) {
    if (!hidp || !out_state || len < 11u) {
        return -1;
    }
    /* Bluetooth HIDP DATA (0xA0) | INPUT (0x01) = 0xA1 */
    if (hidp[0] != 0xA1u) {
        return -2;
    }

    /* Relatorio basico 0x01 do DualSense tem o mesmo layout de 9 bytes do DS4 0x01. */
    if (hidp[1] == 0x01u) {
        return ds4_bt_parse_hidp_mapped(hidp, len, map, out_state, out_raw_mask);
    }

    /* Relatorio estendido 0x31: 0xA1, 0x31, seq_tag, depois struct dualsense_input_report. */
    if (hidp[1] != 0x31u || len < 13u) {
        return -3;
    }

    const uint8_t *gp = hidp + 3u;

    bt_button_map_t default_map;
    if (!map) {
        bt_button_map_init_ds4_default(&default_map);
        map = &default_map;
    }

    memset(out_state, 0, sizeof(*out_state));

    out_state->thumb_lx = u8_to_s16_axis(gp[0], false);
    out_state->thumb_ly = u8_to_s16_axis(gp[1], true);
    out_state->thumb_rx = u8_to_s16_axis(gp[2], false);
    out_state->thumb_ry = u8_to_s16_axis(gp[3], true);

    const uint8_t l2_analog = gp[4];
    const uint8_t r2_analog = gp[5];
    /* gp[6] = seq_number */
    const uint8_t b0 = gp[7];
    const uint8_t b1 = gp[8];
    const uint8_t b2 = gp[9];

    uint32_t raw = decode_hat_raw(b0 & 0x0Fu);
    if (b0 & 0x10u) raw |= (1u << BT_RAW_BIT_SQUARE);
    if (b0 & 0x20u) raw |= (1u << BT_RAW_BIT_CROSS);
    if (b0 & 0x40u) raw |= (1u << BT_RAW_BIT_CIRCLE);
    if (b0 & 0x80u) raw |= (1u << BT_RAW_BIT_TRIANGLE);

    if (b1 & 0x01u) raw |= (1u << BT_RAW_BIT_L1);
    if (b1 & 0x02u) raw |= (1u << BT_RAW_BIT_R1);
    if (b1 & 0x10u) raw |= (1u << BT_RAW_BIT_BACK);   /* Create */
    if (b1 & 0x20u) raw |= (1u << BT_RAW_BIT_START);  /* Options */
    if (b1 & 0x40u) raw |= (1u << BT_RAW_BIT_L3);
    if (b1 & 0x80u) raw |= (1u << BT_RAW_BIT_R3);

    if (b2 & 0x01u) raw |= (1u << BT_RAW_BIT_GUIDE);  /* PS */

    if (out_raw_mask) {
        *out_raw_mask = raw;
    }

    uint16_t btns = 0;
    for (uint8_t s = 0; s < BT_X360_MAP_SLOTS; s++) {
        uint8_t rbit = map->raw_bit_for_x360[s];
        if (rbit < BT_RAW_BIT_COUNT && (raw & (1u << rbit))) {
            btns |= bt_x360_slot_bitmask(s);
        }
    }

    out_state->buttons       = btns;
    out_state->left_trigger  = map->swap_triggers ? r2_analog : l2_analog;
    out_state->right_trigger = map->swap_triggers ? l2_analog : r2_analog;
    if (out_state->left_trigger == 0 && (b1 & 0x04u)) out_state->left_trigger = 255u;
    if (out_state->right_trigger == 0 && (b1 & 0x08u)) out_state->right_trigger = 255u;
    return 0;
}

int ds5_bt_parse_hidp_report(const uint8_t *hidp, size_t len,
                             x360_gamepad_state_t *out_state) {
    return ds5_bt_parse_hidp_mapped(hidp, len, NULL, out_state, NULL);
}

void ds5_bt_seal_output(uint8_t *report) {
    ds4_bt_seal_output(report);
}

size_t ds5_bt_build_output_report(uint8_t *out, size_t out_len,
                                  uint8_t seq,
                                  uint8_t small_motor, uint8_t large_motor,
                                  uint8_t player_leds,
                                  uint8_t r, uint8_t g, uint8_t b,
                                  bool set_led) {
    if (!out || out_len < DS5_BT_OUTPUT_REPORT_LEN) {
        return 0u;
    }
    memset(out, 0, DS5_BT_OUTPUT_REPORT_LEN);
    out[0] = 0xA2u; /* HIDP DATA | OUTPUT */
    out[1] = 0x31u; /* DualSense BT Output Report ID */
    out[2] = (uint8_t)((seq & 0x0Fu) << 4);
    out[3] = 0x10u; /* DS_OUTPUT_TAG */
    out[4] = 0x03u; /* valid_flag0: compatible vibration (0x01) | haptics select (0x02) */
    out[6] = small_motor; /* motor_right (alta frequencia / pequeno) */
    out[7] = large_motor; /* motor_left  (baixa frequencia / grande) */
    if (set_led) {
        out[5]  = 0x14u; /* valid_flag1: lightbar (0x04) | player LEDs (0x10) */
        out[42] = 0x02u; /* valid_flag2: lightbar setup control enable */
        out[45] = 0x02u; /* lightbar_setup: fade out default blue */
        out[46] = 0x00u; /* led_brightness: high */
        out[47] = player_leds;
        out[48] = r;
        out[49] = g;
        out[50] = b;
    }
    ds5_bt_seal_output(out);
    return DS5_BT_OUTPUT_REPORT_LEN;
}
