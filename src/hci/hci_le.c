#include "hci_le.h"
#include <string.h>

uint8_t hci_le_params_set_event_mask(uint8_t out[8]) {
    if (!out) return 0u;
    memset(out, 0, 8u);
    /* Bit 0: LE Connection Complete, Bit 1: LE Advertising Report,
     * Bit 2: LE Connection Update Complete, Bit 4: LE LTK Request */
    out[0] = 0x1Fu;
    return 8u;
}

uint8_t hci_le_params_set_scan(uint8_t out[7], bool active,
                               uint16_t interval_slots, uint16_t window_slots) {
    if (!out) return 0u;
    out[0] = active ? 0x01u : 0x00u; /* Scan type: Active / Passive */
    hci_put_le16(out + 1, interval_slots ? interval_slots : 0x0060u); /* 60 ms */
    hci_put_le16(out + 3, window_slots ? window_slots : 0x0030u);     /* 30 ms */
    out[5] = HCI_LE_ADDR_PUBLIC; /* Own address type */
    out[6] = 0x00u;              /* Accept all advertising packets */
    return 7u;
}

uint8_t hci_le_params_scan_enable(uint8_t out[2], bool enable, bool filter_duplicates) {
    if (!out) return 0u;
    out[0] = enable ? 0x01u : 0x00u;
    out[1] = filter_duplicates ? 0x01u : 0x00u;
    return 2u;
}

uint8_t hci_le_params_create_conn(uint8_t out[25], uint8_t peer_addr_type,
                                  const uint8_t peer_addr[6]) {
    if (!out || !peer_addr) return 0u;
    memset(out, 0, 25u);
    hci_put_le16(out + 0, 0x0060u); /* LE_Scan_Interval (60 ms) */
    hci_put_le16(out + 2, 0x0030u); /* LE_Scan_Window   (30 ms) */
    out[4] = 0x00u;                 /* Initiator Filter Policy: direct peer */
    out[5] = peer_addr_type;
    memcpy(out + 6, peer_addr, 6u);
    out[12] = HCI_LE_ADDR_PUBLIC;   /* Own Address Type */
    hci_put_le16(out + 13, 0x0006u); /* Conn_Interval_Min (7.5 ms) */
    hci_put_le16(out + 15, 0x000Cu); /* Conn_Interval_Max (15 ms) */
    hci_put_le16(out + 17, 0x0000u); /* Conn_Latency */
    hci_put_le16(out + 19, 0x012Cu); /* Supervision_Timeout (3000 ms) */
    hci_put_le16(out + 21, 0x0000u); /* Min_CE_Length */
    hci_put_le16(out + 23, 0x0000u); /* Max_CE_Length */
    return 25u;
}

uint8_t hci_le_params_start_encryption(uint8_t out[28], uint16_t handle,
                                       const uint8_t rand8[8], uint16_t ediv,
                                       const uint8_t ltk[16]) {
    if (!out || !ltk) return 0u;
    hci_put_le16(out + 0, (uint16_t)(handle & 0x0FFFu));
    if (rand8) memcpy(out + 2, rand8, 8u);
    else memset(out + 2, 0, 8u);
    hci_put_le16(out + 10, ediv);
    memcpy(out + 12, ltk, 16u);
    return 28u;
}

int hci_le_decode_conn_complete(const uint8_t *evt, size_t len,
                                hci_le_conn_complete_t *out) {
    if (!evt || !out || len < 21u) return -1;
    if (evt[0] != HCI_EVT_LE_META || evt[2] != HCI_LE_SUBEVT_CONN_COMPLETE) return -2;

    memset(out, 0, sizeof(*out));
    out->status = evt[3];
    out->handle = (uint16_t)(hci_get_le16(evt + 4) & 0x0FFFu);
    out->role = evt[6];
    out->peer_addr_type = evt[7];
    memcpy(out->peer_addr, evt + 8, 6u);
    out->conn_interval = hci_get_le16(evt + 14);
    out->conn_latency = hci_get_le16(evt + 16);
    out->supervision_timeout = hci_get_le16(evt + 18);
    return 0;
}

static void parse_ad_fields(const uint8_t *ad, size_t ad_len, hci_le_adv_item_t *item) {
    size_t pos = 0;
    while (pos < ad_len) {
        uint8_t field_len = ad[pos++];
        if (field_len == 0u || pos + field_len > ad_len) break;
        uint8_t ad_type = ad[pos];
        const uint8_t *val = ad + pos + 1u;
        size_t val_len = (size_t)field_len - 1u;

        if ((ad_type == 0x08u || ad_type == 0x09u) && val_len > 0u) {
            size_t copy_len = val_len < (sizeof(item->name) - 1u) ? val_len : (sizeof(item->name) - 1u);
            memcpy(item->name, val, copy_len);
            item->name[copy_len] = '\0';
        } else if (ad_type == 0x19u && val_len >= 2u) {
            item->appearance = hci_get_le16(val);
        } else if ((ad_type == 0x02u || ad_type == 0x03u || ad_type == 0x14u) && val_len >= 2u) {
            for (size_t i = 0; i + 2u <= val_len; i += 2u) {
                if (hci_get_le16(val + i) == BLE_UUID_HID_SERVICE) {
                    item->has_hid_service = true;
                }
            }
        } else if (ad_type == 0x16u && val_len >= 2u) {
            if (hci_get_le16(val) == BLE_UUID_HID_SERVICE) {
                item->has_hid_service = true;
            }
        }
        pos += field_len;
    }
}

int hci_le_decode_adv_reports(const uint8_t *evt, size_t len,
                              hci_le_adv_item_t *out_items, size_t max_items) {
    if (!evt || !out_items || len < 4u) return -1;
    if (evt[0] != HCI_EVT_LE_META || evt[2] != HCI_LE_SUBEVT_ADV_REPORT) return -2;

    uint8_t num_reports = evt[3];
    size_t pos = 4u;
    int decoded = 0;

    for (uint8_t i = 0; i < num_reports; i++) {
        if (pos + 9u > len) break;
        uint8_t ev_type = evt[pos++];
        uint8_t addr_type = evt[pos++];
        const uint8_t *addr = evt + pos;
        pos += 6u;
        uint8_t data_len = evt[pos++];
        if (pos + data_len + 1u > len) break;
        const uint8_t *ad = evt + pos;
        pos += data_len;
        int8_t rssi = (int8_t)evt[pos++];

        if ((size_t)decoded < max_items) {
            hci_le_adv_item_t *it = &out_items[decoded];
            memset(it, 0, sizeof(*it));
            it->event_type = ev_type;
            it->addr_type = addr_type;
            memcpy(it->bd_addr, addr, 6u);
            it->rssi = rssi;
            parse_ad_fields(ad, data_len, it);
            decoded++;
        }
    }
    return decoded;
}

static char le_lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

static bool le_contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle) return false;
    for (size_t i = 0; hay[i]; i++) {
        size_t j = 0;
        while (needle[j] && hay[i + j] && le_lower(hay[i + j]) == needle[j]) j++;
        if (!needle[j]) return true;
    }
    return false;
}

bool hci_le_adv_is_gamepad(const hci_le_adv_item_t *item) {
    if (!item) return false;
    return item->appearance == BLE_APPEARANCE_GAMEPAD ||
           item->appearance == BLE_APPEARANCE_JOYSTICK ||
           item->appearance == BLE_APPEARANCE_HID_GENERIC ||
           item->has_hid_service ||
           le_contains_ci(item->name, "xbox") ||
           le_contains_ci(item->name, "thunderobot") ||
           le_contains_ci(item->name, "gamepad") ||
           le_contains_ci(item->name, "controller") ||
           le_contains_ci(item->name, "joystick") ||
           le_contains_ci(item->name, "spark") ||
           le_contains_ci(item->name, "8bitdo") ||
           le_contains_ci(item->name, "gamesir") ||
           le_contains_ci(item->name, "flydigi") ||
           le_contains_ci(item->name, "gulikit");
}
