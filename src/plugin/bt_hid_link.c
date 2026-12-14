#include "bt_hid_link.h"

#include "../hal/xbox360_usbd.h"
#include "../hci/hci_core.h"
#include "../l2cap/l2cap.h"
#include "../manager/bt_trace.h"

#include <string.h>

typedef struct {
    l2cap_hid_session_t link;
    ble_smp_session_t smp;
    ble_hogp_client_t hogp;
    bool up;
    bool is_ble;
    bool reports_on;
    bt_pad_kind_t kind;
    bool kind_confirmed;
    bool ds5_probed;
    uint8_t player;
    x360_gamepad_state_t *report;
    bool *ps;
    uint64_t reports_on_ms;
    uint64_t last_output_ms;
    uint8_t output_seq;
    bool output_logged;
} hid_slot_t;

static hid_slot_t g_slots[BT_HID_SLOTS];
static uint8_t g_accum[1024];
static size_t g_accum_len;

/*
 * Entropia do 360: nao ha CSPRNG no console. Mistura enderecos do link,
 * handle e um contador monotono num xorshift64* — suficiente para a chave
 * efemera de pareamento (troca Just Works, chave descartada apos o bond).
 * O autor pode trocar por uma fonte melhor depois.
 */
static uint64_t g_entropy;
static uint32_t g_entropy_seq;

static void entropy_mix(const void *data, size_t len) {
    const uint8_t *b = data;
    for (size_t i = 0; i < len; i++) {
        g_entropy ^= (uint64_t)b[i] << ((i & 7u) * 8u);
        g_entropy *= 0x9E3779B97F4A7C15ull;
    }
}

static uint64_t entropy_u64(void) {
    uint64_t x = g_entropy;
    if (x == 0u) x = 0x9E3779B97F4A7C15ull;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    g_entropy = x;
    return x * 0x2545F4914F6CDD1Dull;
}

static void entropy_bytes(uint8_t *out, size_t len) {
    for (size_t i = 0; i < len; i += 8u) {
        uint64_t v = entropy_u64();
        size_t n = len - i > 8u ? 8u : len - i;
        memcpy(out + i, &v, n);
    }
}

/* LE: data length padrao = 27 octetos (ACL header de 4 = 23 de carga).
 * Fragmenta o frame L2CAP com PB=10 (primeiro) e PB=01 (continuacao).
 * Funciona mesmo se o link negociar DLE depois: pedacos menores sao validos. */
#define LE_ACL_PAYLOAD_MAX 23u

static int send_acl_le(uint16_t acl_handle, const uint8_t *l2, uint16_t len) {
    uint8_t pkt[4 + LE_ACL_PAYLOAD_MAX];
    uint16_t sent = 0;
    uint8_t pb = 0x0u; /* completo */
    if (len > LE_ACL_PAYLOAD_MAX) pb = 0x2u; /* primeiro fragmento */
    while (sent < len) {
        const uint16_t chunk = (uint16_t)((len - sent) > LE_ACL_PAYLOAD_MAX
                                              ? LE_ACL_PAYLOAD_MAX : len - sent);
        hci_put_le16(pkt, (uint16_t)((acl_handle & 0x0FFFu) | ((uint16_t)pb << 12)));
        hci_put_le16(pkt + 2, chunk);
        memcpy(pkt + 4, l2 + sent, chunk);
        if (x360_usbd_acl_tx(pkt, (uint16_t)(4u + chunk)) != 0) return -1;
        sent += chunk;
        pb = 0x1u; /* continuacao */
    }
    return 0;
}

static int send_acl(void *ctx, uint16_t acl_handle, const uint8_t *payload, uint16_t len) {
    uint8_t pkt[4 + 512];
    (void)ctx;
    if ((size_t)len + 4u > sizeof pkt) return -1;
    hci_put_le16(pkt, (uint16_t)((acl_handle & 0x0FFFu) | (0x2u << 12)));
    hci_put_le16(pkt + 2, len);
    memcpy(pkt + 4, payload, len);
    return x360_usbd_acl_tx(pkt, (uint16_t)(4u + len));
}

static int send_l2cap_fixed(uint16_t acl_handle, uint16_t cid,
                            const uint8_t *payload, uint16_t len) {
    uint8_t l2[4 + 256];
    if ((size_t)len + 4u > sizeof l2) return -1;
    hci_put_le16(l2 + 0, len);
    hci_put_le16(l2 + 2, cid);
    memcpy(l2 + 4, payload, len);
    return send_acl_le(acl_handle, l2, (uint16_t)(4u + len));
}

static int send_ble_smp_pdu(void *ctx, uint16_t acl_handle,
                            const uint8_t *pdu, uint16_t len) {
    (void)ctx;
    return send_l2cap_fixed(acl_handle, L2CAP_CID_SMP, pdu, len);
}

static int send_ble_att_pdu(void *ctx, uint16_t acl_handle,
                            const uint8_t *pdu, uint16_t len) {
    (void)ctx;
    return send_l2cap_fixed(acl_handle, L2CAP_CID_ATT, pdu, len);
}

static void on_ble_gamepad(void *ctx, const x360_gamepad_state_t *gp) {
    hid_slot_t *slot = ctx;
    if (!slot || !gp || !slot->report) return;
    *slot->report = *gp;
    if (slot->ps) *slot->ps = (gp->buttons & X360_BTN_GUIDE) != 0;
}

static void on_hid(void *ctx, uint16_t psm, const uint8_t *data, size_t len) {
    hid_slot_t *slot = ctx;
    x360_gamepad_state_t gp;
    int rc;
    if (!slot || psm != L2CAP_PSM_HID_INTERRUPT || !slot->report) return;
    /* Auto-deteccao de protocolo HID BR/EDR (DualSense 0x31, DS4 0x11, Xbox 0x01 17/18B ou 0x02 3B). */
    if (!slot->kind_confirmed && len >= 2u && data[0] == 0xA1u) {
        if (data[1] == 0x31u) {
            bt_trace("hid: detected DualSense (0x31) handle=%04X", slot->link.acl_handle);
            slot->kind = BT_PAD_DUALSENSE;
            slot->kind_confirmed = true;
        } else if (data[1] == 0x11u) {
            slot->kind = BT_PAD_DS4;
            slot->kind_confirmed = true;
        } else if ((data[1] == 0x01u && (len == 17u || len == 18u)) ||
                   (data[1] == 0x02u && len == 3u)) {
            bt_trace("hid: detected Xbox BR/EDR (rep=%02X len=%u) handle=%04X",
                     data[1], (unsigned)len, slot->link.acl_handle);
            slot->kind = BT_PAD_XBOX_CLASSIC;
            slot->kind_confirmed = true;
        }
    }
    if (slot->kind == BT_PAD_XBOX_CLASSIC) {
        gp = *slot->report;
        rc = xbox_bt_parse_hidp_report(data, len, &gp);
    } else if (slot->kind == BT_PAD_DUALSENSE || (len >= 2u && data[1] == 0x31u)) {
        rc = ds5_bt_parse_hidp_report(data, len, &gp);
    } else {
        rc = ds4_bt_parse_hidp_report(data, len, &gp);
    }
    if (rc != 0) return;
    *slot->report = gp;
    if (slot->ps) *slot->ps = (gp.buttons & X360_BTN_GUIDE) != 0;
}

/* O CRC cobre o byte 0xA2. Esse byte tem de ser o da transação no canal
 * de interrupção. 0x52 no canal de controle faz o DS4 recusar o CRC e desligar. */
static int send_sealed_output(hid_slot_t *slot, uint8_t *frame) {
    frame[0] = 0xA2u;
    ds4_bt_seal_output(frame);
    return l2cap_hid_send(&slot->link, L2CAP_PSM_HID_INTERRUPT, frame, DS4_BT_OUTPUT_REPORT_LEN);
}

static void send_output(hid_slot_t *slot) {
    uint8_t led[DS4_BT_OUTPUT_REPORT_LEN];
    int rc;
    if (slot->is_ble || slot->kind == BT_PAD_XBOX_CLASSIC || !slot->kind_confirmed) return;
    if (slot->link.hid_intr.state != L2CAP_CH_OPEN) return;
    if (slot->kind == BT_PAD_DUALSENSE) {
        if (ds5_bt_build_output_report(led, sizeof led, slot->output_seq++,
                                       0u, 0u, ds5_bt_player_leds(slot->player),
                                       0u, 0x80u, 0u, true) == 0u) {
            return;
        }
        rc = l2cap_hid_send(&slot->link, L2CAP_PSM_HID_INTERRUPT, led, DS5_BT_OUTPUT_REPORT_LEN);
    } else {
        if (ds4_bt_build_rumble_report(led, sizeof led, 0, 0) == 0) return;
        led[2] = (uint8_t)(0xC0u | (slot->output_seq++ & 0x0Fu));
        led[10] = 0x80u; /* barra verde */
        rc = send_sealed_output(slot, led);
    }
    if (!slot->output_logged) {
        slot->output_logged = true;
        bt_trace("hid: output keepalive kind=%u rc=%d", (unsigned)slot->kind, rc);
    }
}

static void enable_reports(hid_slot_t *slot) {
    uint8_t get_feat[2] = { 0x43u, 0x02u };
    if (slot->is_ble || slot->reports_on || !slot->up) return;
    if (slot->link.hid_ctrl.state != L2CAP_CH_OPEN || slot->link.hid_intr.state != L2CAP_CH_OPEN)
        return;
    slot->reports_on = true;
    slot->reports_on_ms = 0;
    slot->last_output_ms = 0;
    if (slot->kind == BT_PAD_XBOX_CLASSIC) {
        slot->kind_confirmed = true;
        bt_trace("hid: channels open Xbox BR/EDR handle=%04X", slot->link.acl_handle);
        return;
    }
    if (slot->kind == BT_PAD_DUALSENSE) {
        get_feat[1] = 0x05u; /* DualSense calibration feature -> ativa relatorios 0x31 */
        slot->ds5_probed = true;
    }
    bt_trace("hid: channels open kind=%u handle=%04X", (unsigned)slot->kind, slot->link.acl_handle);
    l2cap_hid_send(&slot->link, L2CAP_PSM_HID_CONTROL, get_feat, sizeof get_feat);
}

static hid_slot_t *slot_at(int slot) {
    if (slot < 0 || slot >= BT_HID_SLOTS) return NULL;
    return &g_slots[slot];
}

void bt_hid_link_set_kind(int slot, bt_pad_kind_t kind, uint8_t player) {
    hid_slot_t *s = slot_at(slot);
    if (!s) return;
    if (!s->kind_confirmed) s->kind = kind;
    if (player >= 1u && player <= 4u) s->player = player;
}

bt_pad_kind_t bt_hid_link_kind(int slot) {
    hid_slot_t *s = slot_at(slot);
    return s ? s->kind : BT_PAD_DS4;
}

void bt_hid_link_tick(uint64_t now_ms) {
    for (int i = 0; i < BT_HID_SLOTS; i++) {
        hid_slot_t *slot = &g_slots[i];
        if (!slot->reports_on || !slot->up) continue;
        if (slot->link.hid_intr.state != L2CAP_CH_OPEN) continue;
        if (slot->reports_on_ms == 0) slot->reports_on_ms = now_ms;
        /* Feature 0x05 só no DualSense já identificado. Num clone (G25, Spark N5)
         * esse GET_REPORT derruba o ACL no meio do pareamento. */
        if (slot->last_output_ms != 0 && now_ms - slot->last_output_ms < 1000u) continue;
        slot->last_output_ms = now_ms;
        send_output(slot);
    }
}

void bt_hid_link_bind(int slot, x360_gamepad_state_t *out_report, bool *out_ps) {
    hid_slot_t *s = slot_at(slot);
    if (!s) return;
    s->report = out_report;
    s->ps = out_ps;
}

int bt_hid_link_start(int slot, uint16_t acl_handle) {
    hid_slot_t *s = slot_at(slot);
    if (!s) return -1;
    bt_hid_link_stop(slot);
    l2cap_hid_init(&s->link, acl_handle, send_acl, on_hid, s);
    /* Cada ACL tem os próprios CIDs. Os dois iguais fazem a resposta cair no outro. */
    s->link.hid_ctrl.local_cid = (uint16_t)(L2CAP_LOCAL_CID_HID_CTRL + (uint16_t)slot * 2u);
    s->link.hid_intr.local_cid = (uint16_t)(L2CAP_LOCAL_CID_HID_INTR + (uint16_t)slot * 2u);
    s->up = true;
    if (l2cap_hid_connect(&s->link) != 0) {
        bt_trace("hid: connect send failed handle=%04X", acl_handle);
        s->up = false;
        return -1;
    }
    bt_trace("hid: connect slot=%d handle=%04X", slot, acl_handle);
    return 0;
}

int bt_hid_link_start_ble(int slot, uint16_t acl_handle,
                          uint8_t local_addr_type, const uint8_t local_addr[6],
                          uint8_t peer_addr_type, const uint8_t peer_addr[6],
                          const uint8_t *stored_ltk, uint16_t stored_ediv,
                          const uint8_t *stored_rand8,
                          ble_smp_start_enc_fn start_enc, void *enc_ctx) {
    hid_slot_t *s = slot_at(slot);
    if (!s) return -1;
    bt_hid_link_stop(slot);
    s->link.acl_handle = acl_handle;
    s->up = true;
    s->is_ble = true;
    s->kind = BT_PAD_XBOX_BLE;
    s->kind_confirmed = true;
    /* Entropia para o pareamento SC: nonce (16) + chave efemera (32). */
    uint8_t nonce[16];
    uint8_t sc_priv[32];
    g_entropy_seq++;
    entropy_mix(&acl_handle, sizeof(acl_handle));
    entropy_mix(local_addr, 6u);
    entropy_mix(peer_addr, 6u);
    entropy_mix(&local_addr_type, 1u);
    entropy_mix(&peer_addr_type, 1u);
    entropy_mix(&g_entropy_seq, sizeof(g_entropy_seq));
    entropy_bytes(nonce, sizeof(nonce));
    entropy_bytes(sc_priv, sizeof(sc_priv));
    ble_smp_init(&s->smp, acl_handle, local_addr_type, local_addr,
                 peer_addr_type, peer_addr, nonce, sc_priv,
                 send_ble_smp_pdu, start_enc, enc_ctx);
    ble_hogp_init(&s->hogp, acl_handle, send_ble_att_pdu, on_ble_gamepad, s);
    bt_trace("hid: BLE start slot=%d handle=%04X", slot, acl_handle);
    if (stored_ltk && start_enc) {
        return start_enc(enc_ctx, acl_handle, stored_rand8, stored_ediv, stored_ltk);
    }
    return ble_smp_start_pairing(&s->smp);
}

void bt_hid_link_on_ble_encrypted(int slot) {
    hid_slot_t *s = slot_at(slot);
    if (!s || !s->up || !s->is_ble) return;
    ble_smp_on_encrypted(&s->smp);
    if (s->hogp.state == BLE_HOGP_IDLE) {
        ble_hogp_start(&s->hogp);
    }
}

bool bt_hid_link_ble_bonded_keys(int slot, uint8_t out_ltk[16],
                                 uint16_t *out_ediv, uint8_t out_rand8[8]) {
    hid_slot_t *s = slot_at(slot);
    if (!s || !s->is_ble || !s->smp.has_ltk || !s->smp.has_master_id) return false;
    if (out_ltk) memcpy(out_ltk, s->smp.ltk, 16u);
    if (out_ediv) *out_ediv = s->smp.ediv;
    if (out_rand8) memcpy(out_rand8, s->smp.rand8, 8u);
    return true;
}

void bt_hid_link_stop(int slot) {
    hid_slot_t *s = slot_at(slot);
    if (!s) return;
    s->up = false;
    s->is_ble = false;
    s->reports_on = false;
    s->kind = BT_PAD_DS4;
    s->kind_confirmed = false;
    s->ds5_probed = false;
    s->player = 0u;
    s->reports_on_ms = 0;
    s->last_output_ms = 0;
    s->output_seq = 0;
    s->output_logged = false;
}

static hid_slot_t *slot_for_handle(uint16_t handle) {
    const uint16_t id = (uint16_t)(handle & 0x0FFFu);
    for (int i = 0; i < BT_HID_SLOTS; i++) {
        if (!g_slots[i].up) continue;
        if ((g_slots[i].link.acl_handle & 0x0FFFu) == id) return &g_slots[i];
    }
    return NULL;
}

void bt_hid_link_on_acl(const uint8_t *data, size_t len) {
    if (!data || !len) return;
    /* Um pedaço incompleto de um ACL não pode ser colado no pacote do outro. */
    if (len >= 4u && g_accum_len >= 4u) {
        const uint16_t incoming = (uint16_t)(hci_get_le16(data) & 0x0FFFu);
        const uint16_t pending = (uint16_t)(hci_get_le16(g_accum) & 0x0FFFu);
        if (incoming != pending) g_accum_len = 0;
    }
    if (g_accum_len + len > sizeof g_accum) g_accum_len = 0;
    if (g_accum_len + len > sizeof g_accum) return;
    memcpy(g_accum + g_accum_len, data, len);
    g_accum_len += len;
    while (g_accum_len >= 4u) {
        const uint16_t handle = hci_get_le16(g_accum);
        const uint16_t dlen = hci_get_le16(g_accum + 2);
        size_t rest;
        hid_slot_t *slot;
        if ((handle == 0 && dlen == 0) || dlen > 1000u) {
            g_accum_len = 0;
            break;
        }
        if (g_accum_len < 4u + dlen) break;
        slot = slot_for_handle(handle);
        if (slot) {
            if (slot->is_ble) {
                if (dlen >= 4u) {
                    const uint16_t l2len = hci_get_le16(g_accum + 4);
                    const uint16_t cid   = hci_get_le16(g_accum + 6);
                    if (4u + l2len <= dlen) {
                        if (cid == L2CAP_CID_ATT) {
                            ble_hogp_on_att_pdu(&slot->hogp, g_accum + 8, l2len);
                        } else if (cid == L2CAP_CID_SMP) {
                            ble_smp_on_pdu(&slot->smp, g_accum + 8, l2len);
                        }
                    }
                }
            } else {
                l2cap_hid_on_acl_payload(&slot->link, g_accum + 4, dlen);
                enable_reports(slot);
            }
        }
        rest = g_accum_len - (4u + dlen);
        if (rest) memmove(g_accum, g_accum + 4 + dlen, rest);
        g_accum_len = rest;
    }
}

int bt_hid_link_output(int slot, const uint8_t *data, size_t len) {
    hid_slot_t *s = slot_at(slot);
    uint8_t frame[DS4_BT_OUTPUT_REPORT_LEN];
    if (!s || !s->up || !data || !len) return -1;
    if (s->is_ble && s->kind == BT_PAD_XBOX_BLE) {
        if (len == DS4_BT_OUTPUT_REPORT_LEN && data[1] == 0x11u) {
            return ble_hogp_send_rumble(&s->hogp, data[7], data[8]);
        }
        return -1;
    }
    if (s->link.hid_intr.state != L2CAP_CH_OPEN) return -1;
    if (s->kind == BT_PAD_XBOX_CLASSIC) {
        if (len == DS4_BT_OUTPUT_REPORT_LEN && data[1] == 0x11u) {
            const size_t n = xbox_bt_build_hidp_rumble(frame, sizeof frame, data[7], data[8]);
            if (n == 0u) return -1;
            return l2cap_hid_send(&s->link, L2CAP_PSM_HID_INTERRUPT, frame, (uint16_t)n);
        }
        return -1;
    }
    if (s->kind == BT_PAD_DUALSENSE) {
        if (len == DS4_BT_OUTPUT_REPORT_LEN && data[1] == 0x11u) {
            /* Converte quadro de vibracao padrao vindo de x360_pad_inject_rumble. */
            if (ds5_bt_build_output_report(frame, sizeof frame, s->output_seq++,
                                           data[7], data[8], 0u,
                                           0u, 0u, 0u, false) == 0u) {
                return -1;
            }
            return l2cap_hid_send(&s->link, L2CAP_PSM_HID_INTERRUPT, frame, DS5_BT_OUTPUT_REPORT_LEN);
        }
        if (len != DS5_BT_OUTPUT_REPORT_LEN || data[1] != 0x31u) return -1;
        memcpy(frame, data, len);
        frame[0] = 0xA2u;
        ds5_bt_seal_output(frame);
        return l2cap_hid_send(&s->link, L2CAP_PSM_HID_INTERRUPT, frame, DS5_BT_OUTPUT_REPORT_LEN);
    }
    if (len != DS4_BT_OUTPUT_REPORT_LEN) return -1;
    memcpy(frame, data, len);
    return send_sealed_output(s, frame);
}
