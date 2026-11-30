#include "xbox_bt.h"
#include <string.h>

static uint16_t get_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static char to_lower_ascii(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

bool xbox_bt_name_matches(const char *name) {
    static const char needle[] = "xbox";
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

static int16_t u16_to_s16_axis(uint16_t v, bool invert_y) {
    int32_t centered = (int32_t)v - 32768;
    if (invert_y) {
        centered = -centered;
    }
    if (centered > 32767) centered = 32767;
    if (centered < -32768) centered = -32768;
    return (int16_t)centered;
}

static uint8_t u10_to_u8_trigger(uint16_t v) {
    v &= 0x03FFu;
    return (uint8_t)(v >> 2);
}

/* Xbox Bluetooth HID hat switch: 0 = neutro, 1 = N, 2 = NE, ..., 8 = NW */
static uint32_t decode_xbox_hat_raw(uint8_t hat) {
    switch (hat & 0x0Fu) {
        case 1: return (1u << BT_RAW_BIT_DPAD_UP);
        case 2: return (1u << BT_RAW_BIT_DPAD_UP) | (1u << BT_RAW_BIT_DPAD_RIGHT);
        case 3: return (1u << BT_RAW_BIT_DPAD_RIGHT);
        case 4: return (1u << BT_RAW_BIT_DPAD_RIGHT) | (1u << BT_RAW_BIT_DPAD_DOWN);
        case 5: return (1u << BT_RAW_BIT_DPAD_DOWN);
        case 6: return (1u << BT_RAW_BIT_DPAD_DOWN) | (1u << BT_RAW_BIT_DPAD_LEFT);
        case 7: return (1u << BT_RAW_BIT_DPAD_LEFT);
        case 8: return (1u << BT_RAW_BIT_DPAD_LEFT) | (1u << BT_RAW_BIT_DPAD_UP);
        default: return 0u;
    }
}

static void apply_button_map(uint32_t raw, const bt_button_map_t *map,
                             uint8_t lt, uint8_t rt,
                             x360_gamepad_state_t *out_state,
                             uint32_t *out_raw_mask) {
    bt_button_map_t default_map;
    if (!map) {
        bt_button_map_init_ds4_default(&default_map);
        map = &default_map;
    }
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
    out_state->left_trigger  = map->swap_triggers ? rt : lt;
    out_state->right_trigger = map->swap_triggers ? lt : rt;
}

int xbox_bt_parse_ble_report(const uint8_t *payload, size_t len,
                             const bt_button_map_t *map,
                             x360_gamepad_state_t *out_state,
                             uint32_t *out_raw_mask) {
    if (!payload || !out_state || len < 15u) {
        return -1;
    }

    memset(out_state, 0, sizeof(*out_state));

    out_state->thumb_lx = u16_to_s16_axis(get_le16(payload + 0), false);
    out_state->thumb_ly = u16_to_s16_axis(get_le16(payload + 2), true);
    out_state->thumb_rx = u16_to_s16_axis(get_le16(payload + 4), false);
    out_state->thumb_ry = u16_to_s16_axis(get_le16(payload + 6), true);

    const uint8_t lt = u10_to_u8_trigger(get_le16(payload + 8));
    const uint8_t rt = u10_to_u8_trigger(get_le16(payload + 10));

    uint32_t raw = decode_xbox_hat_raw(payload[12]);

    /* Layout padrao Xbox BLE / firmware 5.11+ (Model 1914 / 1708 / 1797):
     * byte 13: A=0x01, B=0x02, X=0x08, Y=0x10, LB=0x40, RB=0x80
     * byte 14: View=0x04, Menu=0x08, Guide=0x10, L3=0x20, R3=0x40
     */
    const uint8_t b0 = payload[13];
    const uint8_t b1 = payload[14];

    if (b0 & 0x01u) raw |= (1u << BT_RAW_BIT_CROSS);    /* A */
    if (b0 & 0x02u) raw |= (1u << BT_RAW_BIT_CIRCLE);   /* B */
    if (b0 & 0x08u) raw |= (1u << BT_RAW_BIT_SQUARE);   /* X */
    if (b0 & 0x10u) raw |= (1u << BT_RAW_BIT_TRIANGLE); /* Y */
    if (b0 & 0x40u) raw |= (1u << BT_RAW_BIT_L1);       /* LB */
    if (b0 & 0x80u) raw |= (1u << BT_RAW_BIT_R1);       /* RB */

    if (b1 & 0x04u) raw |= (1u << BT_RAW_BIT_BACK);     /* View */
    if (b1 & 0x08u) raw |= (1u << BT_RAW_BIT_START);    /* Menu */
    if (b1 & 0x10u) raw |= (1u << BT_RAW_BIT_GUIDE);    /* Xbox Guide */
    if (b1 & 0x20u) raw |= (1u << BT_RAW_BIT_L3);       /* LS */
    if (b1 & 0x40u) raw |= (1u << BT_RAW_BIT_R3);       /* RS */

    apply_button_map(raw, map, lt, rt, out_state, out_raw_mask);
    return 0;
}

int xbox_bt_parse_hidp_report(const uint8_t *hidp, size_t len,
                              x360_gamepad_state_t *out_state) {
    if (!hidp || !out_state || len < 3u) {
        return -1;
    }
    if (hidp[0] != 0xA1u) {
        return -2;
    }

    /* Report 0x02: botao Guide isolado no firmware antigo do Xbox One S BR/EDR. */
    if (hidp[1] == 0x02u) {
        if (hidp[2] & 0x01u) {
            out_state->buttons |= X360_BTN_GUIDE;
        } else {
            out_state->buttons &= (uint16_t)~X360_BTN_GUIDE;
        }
        return 0;
    }

    /* Report 0x01: estado principal do gamepad (15 ou 16 bytes apos 0xA1 0x01). */
    if (hidp[1] != 0x01u || len < 17u) {
        return -3;
    }

    /* Preserva o bit Guide caso tenha vindo via Report 0x02 no firmware legado. */
    const uint16_t prev_guide = (uint16_t)(out_state->buttons & X360_BTN_GUIDE);
    const int rc = xbox_bt_parse_ble_report(hidp + 2u, len - 2u, NULL, out_state, NULL);
    if (rc == 0 && (hidp[2u + 14u] & 0x10u) == 0u) {
        out_state->buttons |= prev_guide;
    }
    return rc;
}

static uint8_t scale_u8_to_100(uint8_t v) {
    return (uint8_t)(((uint16_t)v * 100u + 127u) / 255u);
}

size_t xbox_bt_build_rumble_payload(uint8_t *out, size_t out_len,
                                    uint8_t small_motor, uint8_t large_motor) {
    if (!out || out_len < XBOX_BT_RUMBLE_PAYLOAD_LEN) {
        return 0u;
    }
    out[0] = 0x03u; /* enable mask: bit 0 = right/weak, bit 1 = left/strong */
    out[1] = 0x00u; /* LT impulse */
    out[2] = 0x00u; /* RT impulse */
    out[3] = scale_u8_to_100(large_motor); /* strong/left motor (0..100) */
    out[4] = scale_u8_to_100(small_motor); /* weak/right motor  (0..100) */
    out[5] = (small_motor || large_motor) ? 0xFFu : 0x00u; /* duration (10 ms units) */
    out[6] = 0x00u; /* delay */
    out[7] = 0x00u; /* loop count */
    return XBOX_BT_RUMBLE_PAYLOAD_LEN;
}

size_t xbox_bt_build_hidp_rumble(uint8_t *out, size_t out_len,
                                 uint8_t small_motor, uint8_t large_motor) {
    if (!out || out_len < XBOX_BT_OUTPUT_REPORT_LEN) {
        return 0u;
    }
    out[0] = 0xA2u; /* HIDP DATA | OUTPUT */
    out[1] = 0x03u; /* Xbox Rumble Report ID */
    if (xbox_bt_build_rumble_payload(out + 2u, out_len - 2u, small_motor, large_motor) == 0u) {
        return 0u;
    }
    return XBOX_BT_OUTPUT_REPORT_LEN;
}
