#include "ble_hogp.h"
#include "../hci/hci_core.h"
#include <string.h>

static int send_read_by_group(ble_hogp_client_t *c, uint16_t start, uint16_t end, uint16_t uuid) {
    uint8_t pdu[7];
    pdu[0] = ATT_OP_READ_BY_GROUP_REQ;
    hci_put_le16(pdu + 1, start);
    hci_put_le16(pdu + 3, end);
    hci_put_le16(pdu + 5, uuid);
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, sizeof(pdu));
}

static int send_read_by_type(ble_hogp_client_t *c, uint16_t start, uint16_t end, uint16_t uuid) {
    uint8_t pdu[7];
    pdu[0] = ATT_OP_READ_BY_TYPE_REQ;
    hci_put_le16(pdu + 1, start);
    hci_put_le16(pdu + 3, end);
    hci_put_le16(pdu + 5, uuid);
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, sizeof(pdu));
}

static int send_find_info(ble_hogp_client_t *c, uint16_t start, uint16_t end) {
    uint8_t pdu[5];
    pdu[0] = ATT_OP_FIND_INFO_REQ;
    hci_put_le16(pdu + 1, start);
    hci_put_le16(pdu + 3, end);
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, sizeof(pdu));
}

static int send_read_req(ble_hogp_client_t *c, uint16_t handle) {
    uint8_t pdu[3];
    pdu[0] = ATT_OP_READ_REQ;
    hci_put_le16(pdu + 1, handle);
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, sizeof(pdu));
}

static int send_write_req_u16(ble_hogp_client_t *c, uint16_t handle, uint16_t val) {
    uint8_t pdu[5];
    pdu[0] = ATT_OP_WRITE_REQ;
    hci_put_le16(pdu + 1, handle);
    hci_put_le16(pdu + 3, val);
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, sizeof(pdu));
}

static void advance_enable_cccd(ble_hogp_client_t *c) {
    while (c->cursor < c->report_count) {
        const ble_hogp_report_t *r = &c->reports[c->cursor];
        /* Habilita notificacoes para Input Reports (ou quando ref nao informou tipo, mas tem Notify). */
        if (r->cccd_handle != 0u &&
            (r->report_type == 1u || (r->report_type == 0u && (r->props & 0x10u)))) {
            c->state = BLE_HOGP_ENABLE_CCCD;
            send_write_req_u16(c, r->cccd_handle, 0x0001u);
            return;
        }
        c->cursor++;
    }
    c->state = BLE_HOGP_READY;
}

static void advance_read_refs(ble_hogp_client_t *c) {
    while (c->cursor < c->report_count) {
        if (c->reports[c->cursor].ref_handle != 0u) {
            c->state = BLE_HOGP_READ_REPORT_REF;
            send_read_req(c, c->reports[c->cursor].ref_handle);
            return;
        }
        c->cursor++;
    }
    c->cursor = 0;
    advance_enable_cccd(c);
}

static void advance_find_descs(ble_hogp_client_t *c) {
    while (c->cursor < c->report_count) {
        ble_hogp_report_t *r = &c->reports[c->cursor];
        uint16_t start = (uint16_t)(r->val_handle + 1u);
        uint16_t end = r->end_handle;
        if (start <= end) {
            c->state = BLE_HOGP_FIND_DESCS;
            send_find_info(c, start, end);
            return;
        }
        c->cursor++;
    }
    c->cursor = 0;
    advance_read_refs(c);
}

static void finalize_char_ranges(ble_hogp_client_t *c) {
    for (uint8_t i = 0; i < c->report_count; i++) {
        if (i + 1u < c->report_count && c->reports[i + 1u].val_handle > 1u) {
            c->reports[i].end_handle = (uint16_t)(c->reports[i + 1u].val_handle - 2u);
        } else {
            c->reports[i].end_handle = c->hid_end_handle;
        }
    }
    c->cursor = 0;
    advance_find_descs(c);
}

void ble_hogp_init(ble_hogp_client_t *c, uint16_t acl_handle,
                   ble_hogp_send_att_fn send_att,
                   ble_hogp_on_gamepad_fn on_gamepad,
                   void *cb_ctx) {
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->acl_handle = acl_handle;
    c->send_att = send_att;
    c->on_gamepad = on_gamepad;
    c->cb_ctx = cb_ctx;
}

int ble_hogp_start(ble_hogp_client_t *c) {
    if (!c || !c->send_att) return -1;
    c->state = BLE_HOGP_FIND_HID_SVC;
    return send_read_by_group(c, 0x0001u, 0xFFFFu, GATT_UUID_PRIMARY_SERVICE);
}

static int parse_generic_ble_report(const uint8_t *p, size_t len, x360_gamepad_state_t *out) {
    /* Fallback para gamepads BLE genericos (8..14 bytes: LX, LY, RX, RY, Hat+Btns, L2, R2). */
    if (!p || !out || len < 8u) return -1;
    uint8_t fake_hidp[11];
    fake_hidp[0] = 0xA1u;
    fake_hidp[1] = 0x01u;
    memset(fake_hidp + 2, 0, 9u);
    size_t copy = len < 9u ? len : 9u;
    memcpy(fake_hidp + 2, p, copy);
    return ds4_bt_parse_hidp_mapped(fake_hidp, sizeof(fake_hidp), NULL, out, NULL);
}

void ble_hogp_on_att_pdu(ble_hogp_client_t *c, const uint8_t *pdu, size_t len) {
    if (!c || !pdu || len < 1u) return;
    const uint8_t op = pdu[0];

    if (op == ATT_OP_EXCHANGE_MTU_REQ && len >= 3u) {
        uint8_t rsp[3];
        rsp[0] = ATT_OP_EXCHANGE_MTU_RSP;
        hci_put_le16(rsp + 1, 64u);
        if (c->send_att) c->send_att(c->cb_ctx, c->acl_handle, rsp, sizeof(rsp));
        return;
    }

    if (op == ATT_OP_HANDLE_VALUE_NTF && len >= 3u) {
        x360_gamepad_state_t gp;
        const uint8_t *payload = pdu + 3u;
        const size_t plen = len - 3u;
        int rc = xbox_bt_parse_ble_report(payload, plen, NULL, &gp, NULL);
        if (rc != 0 && plen >= 8u && plen < 15u) {
            rc = parse_generic_ble_report(payload, plen, &gp);
        }
        if (rc == 0 && c->on_gamepad) {
            c->on_gamepad(c->cb_ctx, &gp);
        }
        return;
    }

    if (op == ATT_OP_ERROR_RSP) {
        if (c->state == BLE_HOGP_FIND_HID_SVC) {
            if (c->hid_start_handle != 0u) {
                c->state = BLE_HOGP_FIND_CHARS;
                send_read_by_type(c, c->hid_start_handle, c->hid_end_handle, GATT_UUID_CHARACTERISTIC);
            } else {
                c->state = BLE_HOGP_ERROR;
            }
        } else if (c->state == BLE_HOGP_FIND_CHARS) {
            finalize_char_ranges(c);
        } else if (c->state == BLE_HOGP_FIND_DESCS) {
            c->cursor++;
            advance_find_descs(c);
        } else if (c->state == BLE_HOGP_READ_REPORT_REF) {
            c->cursor++;
            advance_read_refs(c);
        } else if (c->state == BLE_HOGP_ENABLE_CCCD) {
            c->cursor++;
            advance_enable_cccd(c);
        }
        return;
    }

    if (op == ATT_OP_READ_BY_GROUP_RSP && c->state == BLE_HOGP_FIND_HID_SVC && len >= 2u) {
        const uint8_t item_len = pdu[1];
        uint16_t last_end = 0u;
        if (item_len >= 6u) {
            for (size_t pos = 2u; pos + item_len <= len; pos += item_len) {
                uint16_t start = hci_get_le16(pdu + pos);
                uint16_t end   = hci_get_le16(pdu + pos + 2u);
                last_end = end;
                if (item_len == 6u && hci_get_le16(pdu + pos + 4u) == GATT_UUID_HID_SERVICE) {
                    c->hid_start_handle = start;
                    c->hid_end_handle   = end;
                }
            }
        }
        if (c->hid_start_handle != 0u) {
            c->state = BLE_HOGP_FIND_CHARS;
            send_read_by_type(c, c->hid_start_handle, c->hid_end_handle, GATT_UUID_CHARACTERISTIC);
        } else if (last_end != 0u && last_end < 0xFFFFu) {
            send_read_by_group(c, (uint16_t)(last_end + 1u), 0xFFFFu, GATT_UUID_PRIMARY_SERVICE);
        } else {
            c->state = BLE_HOGP_ERROR;
        }
        return;
    }

    if (op == ATT_OP_READ_BY_TYPE_RSP && c->state == BLE_HOGP_FIND_CHARS && len >= 2u) {
        const uint8_t item_len = pdu[1];
        uint16_t last_handle = 0u;
        if (item_len >= 7u) {
            for (size_t pos = 2u; pos + item_len <= len; pos += item_len) {
                uint16_t decl_h = hci_get_le16(pdu + pos);
                uint8_t  props  = pdu[pos + 2u];
                uint16_t val_h  = hci_get_le16(pdu + pos + 3u);
                last_handle = decl_h;
                if (item_len == 7u && hci_get_le16(pdu + pos + 5u) == GATT_UUID_HID_REPORT) {
                    if (c->report_count < BLE_HOGP_MAX_REPORTS) {
                        ble_hogp_report_t *r = &c->reports[c->report_count++];
                        memset(r, 0, sizeof(*r));
                        r->val_handle = val_h;
                        r->props      = props;
                    }
                }
            }
        }
        if (last_handle != 0u && last_handle < c->hid_end_handle) {
            send_read_by_type(c, (uint16_t)(last_handle + 1u), c->hid_end_handle, GATT_UUID_CHARACTERISTIC);
        } else {
            finalize_char_ranges(c);
        }
        return;
    }

    if (op == ATT_OP_FIND_INFO_RSP && c->state == BLE_HOGP_FIND_DESCS && len >= 2u) {
        const uint8_t fmt = pdu[1];
        if (fmt == 0x01u && c->cursor < c->report_count) {
            ble_hogp_report_t *r = &c->reports[c->cursor];
            for (size_t pos = 2u; pos + 4u <= len; pos += 4u) {
                uint16_t h    = hci_get_le16(pdu + pos);
                uint16_t uuid = hci_get_le16(pdu + pos + 2u);
                if (uuid == GATT_UUID_CCCD) r->cccd_handle = h;
                else if (uuid == GATT_UUID_REPORT_REF) r->ref_handle = h;
            }
        }
        c->cursor++;
        advance_find_descs(c);
        return;
    }

    if (op == ATT_OP_READ_RSP && c->state == BLE_HOGP_READ_REPORT_REF && len >= 3u) {
        if (c->cursor < c->report_count) {
            ble_hogp_report_t *r = &c->reports[c->cursor];
            r->report_id   = pdu[1];
            r->report_type = pdu[2]; /* 1 = Input, 2 = Output, 3 = Feature */
            if (r->report_type == 2u && c->output_val_handle == 0u) {
                c->output_val_handle = r->val_handle;
            }
        }
        c->cursor++;
        advance_read_refs(c);
        return;
    }

    if (op == ATT_OP_WRITE_RSP && c->state == BLE_HOGP_ENABLE_CCCD) {
        c->cursor++;
        advance_enable_cccd(c);
        return;
    }
}

int ble_hogp_send_rumble(ble_hogp_client_t *c, uint8_t small_motor, uint8_t large_motor) {
    uint8_t pdu[3u + XBOX_BT_RUMBLE_PAYLOAD_LEN];
    if (!c || !c->send_att || c->state != BLE_HOGP_READY || c->output_val_handle == 0u) {
        return -1;
    }
    pdu[0] = ATT_OP_WRITE_CMD;
    hci_put_le16(pdu + 1, c->output_val_handle);
    if (xbox_bt_build_rumble_payload(pdu + 3, XBOX_BT_RUMBLE_PAYLOAD_LEN,
                                     small_motor, large_motor) == 0u) {
        return -1;
    }
    return c->send_att(c->cb_ctx, c->acl_handle, pdu, (uint16_t)sizeof(pdu));
}
