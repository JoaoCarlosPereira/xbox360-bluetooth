#include "../ble/ble_hogp.h"
#include "../ble/ble_smp.h"
#include "../hci/hci_core.h"
#include "../hci/hci_le.h"
#include "../hid/xbox_bt.h"
#include "../manager/bt_manager.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_xbox_hid_parser_and_rumble(void) {
    assert(xbox_bt_name_matches("Xbox Wireless Controller"));
    assert(xbox_bt_name_matches("Xbox Elite Wireless Controller"));
    assert(xbox_bt_name_matches("xbox"));
    assert(!xbox_bt_name_matches("DualSense Wireless Controller"));
    assert(!xbox_bt_name_matches(NULL));

    /* Relatorio BLE 16 bytes (Model 1914 / firmware 5.11+) */
    uint8_t ble_rep[16];
    memset(ble_rep, 0, sizeof(ble_rep));
    hci_put_le16(ble_rep + 0, 0x0000u);  /* LX full left -> -32768 */
    hci_put_le16(ble_rep + 2, 0x0000u);  /* LY full up -> +32767 (Y-invert) */
    hci_put_le16(ble_rep + 4, 0xFFFFu);  /* RX full right -> +32767 */
    hci_put_le16(ble_rep + 6, 0xFFFFu);  /* RY full down -> -32767 (Y-invert) */
    hci_put_le16(ble_rep + 8, 512u);     /* LT 50% (10-bit 512 >> 2 = 128) */
    hci_put_le16(ble_rep + 10, 1023u);   /* RT 100% (10-bit 1023 >> 2 = 255) */
    ble_rep[12] = 1u;                    /* Hat = Up (1) */
    ble_rep[13] = 0x01u | 0x08u | 0x40u; /* A + X + LB */
    ble_rep[14] = 0x04u | 0x08u | 0x10u | 0x20u; /* View + Menu + Guide + L3 */

    x360_gamepad_state_t gp;
    assert(xbox_bt_parse_ble_report(ble_rep, sizeof(ble_rep), NULL, &gp, NULL) == 0);
    assert(gp.thumb_lx == -32768);
    assert(gp.thumb_ly == 32767);
    assert(gp.thumb_rx == 32767);
    assert(gp.thumb_ry == -32767);
    assert(gp.left_trigger == 128u);
    assert(gp.right_trigger == 255u);
    assert((gp.buttons & X360_BTN_DPAD_UP) != 0);
    assert((gp.buttons & X360_BTN_A) != 0);
    assert((gp.buttons & X360_BTN_X) != 0);
    assert((gp.buttons & X360_BTN_LEFT_SHOULDER) != 0);
    assert((gp.buttons & X360_BTN_BACK) != 0);
    assert((gp.buttons & X360_BTN_START) != 0);
    assert((gp.buttons & X360_BTN_GUIDE) != 0);
    assert((gp.buttons & X360_BTN_LEFT_THUMB) != 0);

    /* BR/EDR HIDP: Report 0x01 + Report 0x02 (Guide isolado no One S legado) */
    uint8_t hidp01[18];
    hidp01[0] = 0xA1u;
    hidp01[1] = 0x01u;
    memcpy(hidp01 + 2, ble_rep, sizeof(ble_rep));
    hidp01[2 + 14] &= (uint8_t)~0x10u; /* limpa Guide no 0x01 */

    memset(&gp, 0, sizeof(gp));
    assert(xbox_bt_parse_hidp_report(hidp01, sizeof(hidp01), &gp) == 0);
    assert((gp.buttons & X360_BTN_GUIDE) == 0);

    uint8_t hidp02[3] = { 0xA1u, 0x02u, 0x01u };
    assert(xbox_bt_parse_hidp_report(hidp02, sizeof(hidp02), &gp) == 0);
    assert((gp.buttons & X360_BTN_GUIDE) != 0);
    /* Proximo 0x01 preserva Guide ate 0x02 soltar */
    assert(xbox_bt_parse_hidp_report(hidp01, sizeof(hidp01), &gp) == 0);
    assert((gp.buttons & X360_BTN_GUIDE) != 0);
    hidp02[2] = 0x00u;
    assert(xbox_bt_parse_hidp_report(hidp02, sizeof(hidp02), &gp) == 0);
    assert((gp.buttons & X360_BTN_GUIDE) == 0);

    /* Rumble payload (BLE) e HIDP 0x03 (BR/EDR) */
    uint8_t rum[XBOX_BT_OUTPUT_REPORT_LEN];
    assert(xbox_bt_build_hidp_rumble(rum, sizeof(rum), 128u, 255u) == XBOX_BT_OUTPUT_REPORT_LEN);
    assert(rum[0] == 0xA2u && rum[1] == 0x03u);
    assert(rum[2] == 0x03u); /* enable right+left */
    assert(rum[5] == 100u);  /* large = 255 -> 100 */
    assert(rum[6] == 50u);   /* small = 128 -> 50 */
    assert(rum[7] == 0xFFu); /* duration */

    printf("[PASS] Xbox BT HID parser (BLE + BR/EDR 0x01/0x02) + rumble 0x03\n");
}

static void test_hci_le_adv_and_conn(void) {
    /* LE Advertising Report simulando Xbox Wireless Controller (Appearance 0x03C4 + UUID 0x1812) */
    uint8_t ad[] = {
        3, 0x19, 0xC4, 0x03,             /* Appearance = Gamepad (0x03C4) */
        3, 0x03, 0x12, 0x18,             /* Complete 16-bit UUID = HID (0x1812) */
        25, 0x09, 'X','b','o','x',' ','W','i','r','e','l','e','s','s',' ',
                  'C','o','n','t','r','o','l','l','e','r'
    };
    uint8_t evt[4 + 9 + sizeof(ad) + 1];
    evt[0] = HCI_EVT_LE_META;
    evt[1] = (uint8_t)(sizeof(evt) - 2u);
    evt[2] = HCI_LE_SUBEVT_ADV_REPORT;
    evt[3] = 1u; /* num_reports */
    evt[4] = 0x00u; /* ADV_IND */
    evt[5] = HCI_LE_ADDR_PUBLIC;
    evt[6] = 0x11; evt[7] = 0x22; evt[8] = 0x33; evt[9] = 0x44; evt[10] = 0x55; evt[11] = 0x66;
    evt[12] = (uint8_t)sizeof(ad);
    memcpy(evt + 13, ad, sizeof(ad));
    evt[13 + sizeof(ad)] = (uint8_t)(int8_t)-48;

    hci_le_adv_item_t items[4];
    int n = hci_le_decode_adv_reports(evt, sizeof(evt), items, 4);
    assert(n == 1);
    assert(items[0].appearance == BLE_APPEARANCE_GAMEPAD);
    assert(items[0].has_hid_service);
    assert(strcmp(items[0].name, "Xbox Wireless Controller") == 0);
    assert(items[0].rssi == -48);

    /* LE Connection Complete */
    uint8_t cevt[21];
    memset(cevt, 0, sizeof(cevt));
    cevt[0] = HCI_EVT_LE_META;
    cevt[1] = 19u;
    cevt[2] = HCI_LE_SUBEVT_CONN_COMPLETE;
    cevt[3] = 0x00u;
    hci_put_le16(cevt + 4, 0x0040u);
    cevt[7] = HCI_LE_ADDR_PUBLIC;
    memcpy(cevt + 8, evt + 6, 6u);
    hci_le_conn_complete_t cc;
    assert(hci_le_decode_conn_complete(cevt, sizeof(cevt), &cc) == 0);
    assert(cc.status == 0u && cc.handle == 0x0040u && cc.peer_addr[0] == 0x11u);

    printf("[PASS] HCI LE Advertising Report + Connection Complete decoders\n");
}

typedef struct {
    uint8_t last_pdu[64];
    uint16_t last_len;
    int tx_count;
    bool enc_started;
    uint8_t enc_key[16];
} smp_env_t;

static int mock_smp_send(void *ctx, uint16_t handle, const uint8_t *pdu, uint16_t len) {
    smp_env_t *e = (smp_env_t *)ctx;
    (void)handle;
    memcpy(e->last_pdu, pdu, len);
    e->last_len = len;
    e->tx_count++;
    return 0;
}

static int mock_smp_enc(void *ctx, uint16_t handle, const uint8_t rand8[8],
                        uint16_t ediv, const uint8_t key16[16]) {
    smp_env_t *e = (smp_env_t *)ctx;
    (void)handle; (void)rand8; (void)ediv;
    e->enc_started = true;
    memcpy(e->enc_key, key16, 16u);
    return 0;
}

static void test_ble_smp_crypto_and_flow(void) {
    /* Vetor oficial FIPS-197 AES-128 */
    const uint8_t aes_k[16]  = { 0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f };
    const uint8_t aes_pt[16] = { 0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff };
    const uint8_t aes_ex[16] = { 0x69,0xc4,0xe0,0xd8,0x6a,0x7b,0x04,0x30,0xd8,0xcd,0xb7,0x80,0x70,0xb4,0xc5,0x5a };
    uint8_t aes_out[16];
    ble_smp_aes128_ecb(aes_k, aes_pt, aes_out);
    assert(memcmp(aes_out, aes_ex, 16u) == 0);

    /* Vetor oficial Bluetooth Core Spec Vol 3 Part H 2.2.3 (c1, little-endian wire) */
    const uint8_t k0[16] = { 0 };
    const uint8_t r_le[16] = { 0xe0,0x2e,0x70,0xc6,0x4e,0x27,0x88,0x63,0x0e,0x6f,0xad,0x56,0x21,0xd5,0x83,0x57 };
    const uint8_t preq_le[7] = { 0x01,0x01,0x00,0x00,0x10,0x07,0x07 };
    const uint8_t pres_le[7] = { 0x02,0x03,0x00,0x00,0x08,0x00,0x05 };
    const uint8_t ia_le[6] = { 0xa6,0xa5,0xa4,0xa3,0xa2,0xa1 };
    const uint8_t ra_le[6] = { 0xb6,0xb5,0xb4,0xb3,0xb2,0xb1 };
    const uint8_t c1_ex_le[16] = { 0x86,0x3b,0xf1,0xbe,0xc5,0x4d,0xa7,0xd2,0xea,0x88,0x89,0x87,0xef,0x3f,0x1e,0x1e };
    uint8_t c1_out[16];
    ble_smp_c1(k0, r_le, preq_le, pres_le, 1u, ia_le, 0u, ra_le, c1_out);
    assert(memcmp(c1_out, c1_ex_le, 16u) == 0);

    /* Vetor oficial Bluetooth Core Spec Vol 3 Part H 2.2.4 (s1, little-endian wire) */
    const uint8_t r1_le[16] = { 0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x00 };
    const uint8_t r2_le[16] = { 0x00,0xff,0xee,0xdd,0xcc,0xbb,0xaa,0x99,0x08,0x07,0x06,0x05,0x04,0x03,0x02,0x01 };
    const uint8_t s1_ex_le[16] = { 0x62,0xa0,0x6d,0x79,0xae,0x16,0x42,0x5b,0x9b,0xf4,0xb0,0xe8,0xf0,0xe1,0x1f,0x9a };
    uint8_t s1_out[16];
    ble_smp_s1(k0, r1_le, r2_le, s1_out);
    assert(memcmp(s1_out, s1_ex_le, 16u) == 0);

    /* Fluxo completo Just Works -> STK -> LTK + Master ID */
    smp_env_t env;
    memset(&env, 0, sizeof(env));
    ble_smp_session_t smp;
    ble_smp_init(&smp, 0x0040u, 0u, ia_le, 0u, ra_le, r2_le, NULL, mock_smp_send, mock_smp_enc, &env);
    assert(ble_smp_start_pairing(&smp) == 0);
    assert(env.last_pdu[0] == SMP_CMD_PAIRING_REQ);

    uint8_t rsp[7] = { SMP_CMD_PAIRING_RSP, 0x03, 0x00, 0x01, 0x10, 0x00, 0x01 };
    ble_smp_on_pdu(&smp, rsp, sizeof(rsp));
    assert(env.last_pdu[0] == SMP_CMD_PAIRING_CONFIRM);

    /* Peer calcula sconfirm com r1_le */
    uint8_t peer_confirm[17];
    peer_confirm[0] = SMP_CMD_PAIRING_CONFIRM;
    ble_smp_c1(k0, r1_le, smp.preq, rsp, 0u, ia_le, 0u, ra_le, peer_confirm + 1);
    ble_smp_on_pdu(&smp, peer_confirm, sizeof(peer_confirm));
    assert(env.last_pdu[0] == SMP_CMD_PAIRING_RANDOM);

    uint8_t peer_rand[17];
    peer_rand[0] = SMP_CMD_PAIRING_RANDOM;
    memcpy(peer_rand + 1, r1_le, 16u);
    ble_smp_on_pdu(&smp, peer_rand, sizeof(peer_rand));
    assert(env.enc_started);
    assert(memcmp(env.enc_key, s1_ex_le, 16u) == 0);

    ble_smp_on_encrypted(&smp);
    assert(smp.state == BLE_SMP_WAIT_KEYS);

    uint8_t enc_info[17] = { SMP_CMD_ENC_INFO, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16 };
    uint8_t master_id[11] = { SMP_CMD_MASTER_ID, 0x34, 0x12, 0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,0x01,0x02 };
    ble_smp_on_pdu(&smp, enc_info, sizeof(enc_info));
    ble_smp_on_pdu(&smp, master_id, sizeof(master_id));
    assert(smp.state == BLE_SMP_BONDED);
    assert(smp.ediv == 0x1234u && smp.ltk[0] == 1u && smp.rand8[0] == 0xAAu);

    printf("[PASS] BLE SMP AES-128 / c1 / s1 spec vectors + Just Works bonding flow\n");
}

typedef struct {
    uint8_t last_att[64];
    uint16_t last_len;
    int tx_count;
    x360_gamepad_state_t last_gp;
    int gp_count;
} hogp_env_t;

static int mock_att_send(void *ctx, uint16_t handle, const uint8_t *pdu, uint16_t len) {
    hogp_env_t *e = (hogp_env_t *)ctx;
    (void)handle;
    memcpy(e->last_att, pdu, len);
    e->last_len = len;
    e->tx_count++;
    return 0;
}

static void mock_on_gp(void *ctx, const x360_gamepad_state_t *gp) {
    hogp_env_t *e = (hogp_env_t *)ctx;
    e->last_gp = *gp;
    e->gp_count++;
}

static void test_ble_hogp_discovery_and_ntf(void) {
    hogp_env_t env;
    memset(&env, 0, sizeof(env));
    ble_hogp_client_t c;
    ble_hogp_init(&c, 0x0040u, mock_att_send, mock_on_gp, &env);
    assert(ble_hogp_start(&c) == 0);
    assert(env.last_att[0] == ATT_OP_READ_BY_GROUP_REQ);

    /* Primary Service HID (0x1812) em handles 0x0010..0x0025 */
    uint8_t grp_rsp[8] = { ATT_OP_READ_BY_GROUP_RSP, 6u, 0x10, 0x00, 0x25, 0x00, 0x12, 0x18 };
    ble_hogp_on_att_pdu(&c, grp_rsp, sizeof(grp_rsp));
    assert(c.state == BLE_HOGP_FIND_CHARS);
    assert(env.last_att[0] == ATT_OP_READ_BY_TYPE_REQ);

    /* Duas caracteristicas 0x2A4D: Input (val=0x0012) e Output (val=0x0018) */
    uint8_t chr_rsp[2 + 14] = {
        ATT_OP_READ_BY_TYPE_RSP, 7u,
        0x11, 0x00, 0x12, 0x12, 0x00, 0x4D, 0x2A, /* Input: Read|Notify, val=0x0012 */
        0x17, 0x00, 0x0E, 0x18, 0x00, 0x4D, 0x2A  /* Output: Read|Write|WriteNR, val=0x0018 */
    };
    ble_hogp_on_att_pdu(&c, chr_rsp, sizeof(chr_rsp));
    /* Fim das caracteristicas via ATT_ERROR_RSP (Attribute Not Found) */
    uint8_t err_not_found[5] = { ATT_OP_ERROR_RSP, ATT_OP_READ_BY_TYPE_REQ, 0x18, 0x00, 0x0Au };
    ble_hogp_on_att_pdu(&c, err_not_found, sizeof(err_not_found));
    assert(c.state == BLE_HOGP_FIND_DESCS);
    assert(c.report_count == 2u);

    /* Descritores do Report 0 (Input): CCCD=0x0013, ReportRef=0x0014 */
    uint8_t desc0[2 + 8] = { ATT_OP_FIND_INFO_RSP, 0x01u, 0x13, 0x00, 0x02, 0x29, 0x14, 0x00, 0x08, 0x29 };
    ble_hogp_on_att_pdu(&c, desc0, sizeof(desc0));
    /* Descritores do Report 1 (Output): ReportRef=0x0019 */
    uint8_t desc1[2 + 4] = { ATT_OP_FIND_INFO_RSP, 0x01u, 0x19, 0x00, 0x08, 0x29 };
    ble_hogp_on_att_pdu(&c, desc1, sizeof(desc1));
    assert(c.state == BLE_HOGP_READ_REPORT_REF);

    /* Report Reference 0: ID=1, Type=1 (Input) */
    uint8_t ref0[3] = { ATT_OP_READ_RSP, 0x01u, 0x01u };
    ble_hogp_on_att_pdu(&c, ref0, sizeof(ref0));
    /* Report Reference 1: ID=3, Type=2 (Output) */
    uint8_t ref1[3] = { ATT_OP_READ_RSP, 0x03u, 0x02u };
    ble_hogp_on_att_pdu(&c, ref1, sizeof(ref1));
    assert(c.state == BLE_HOGP_ENABLE_CCCD);
    assert(c.output_val_handle == 0x0018u);
    assert(env.last_att[0] == ATT_OP_WRITE_REQ && hci_get_le16(env.last_att + 1) == 0x0013u);

    /* Write Response -> READY */
    uint8_t wrsp[1] = { ATT_OP_WRITE_RSP };
    ble_hogp_on_att_pdu(&c, wrsp, sizeof(wrsp));
    assert(c.state == BLE_HOGP_READY);

    /* Notificacao ATT_HANDLE_VALUE_NTF com botao A + RT 100% */
    uint8_t ntf[3 + 16];
    memset(ntf, 0, sizeof(ntf));
    ntf[0] = ATT_OP_HANDLE_VALUE_NTF;
    hci_put_le16(ntf + 1, 0x0012u);
    hci_put_le16(ntf + 3 + 0, 32768u);
    hci_put_le16(ntf + 3 + 2, 32768u);
    hci_put_le16(ntf + 3 + 4, 32768u);
    hci_put_le16(ntf + 3 + 6, 32768u);
    hci_put_le16(ntf + 3 + 10, 1023u); /* RT */
    ntf[3 + 13] = 0x01u; /* A */
    ble_hogp_on_att_pdu(&c, ntf, sizeof(ntf));
    assert(env.gp_count == 1);
    assert((env.last_gp.buttons & X360_BTN_A) != 0);
    assert(env.last_gp.right_trigger == 255u);

    /* Envio de vibracao via ATT_WRITE_CMD no output_val_handle 0x0018 */
    assert(ble_hogp_send_rumble(&c, 64u, 255u) == 0);
    assert(env.last_att[0] == ATT_OP_WRITE_CMD);
    assert(hci_get_le16(env.last_att + 1) == 0x0018u);
    assert(env.last_len == 3u + XBOX_BT_RUMBLE_PAYLOAD_LEN);
    assert(env.last_att[3 + 3] == 100u); /* large motor */

    printf("[PASS] BLE HOGP GATT discovery (0x1812/0x2A4D/0x2902/0x2908) + NTF + rumble\n");
}

static void test_ble_ini_persistence(void) {
    bt_ipc_state_t ipc, ipc2;
    bt_ipc_init(&ipc);
    bt_ipc_init(&ipc2);

    const uint8_t bd[6] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
    const uint8_t ltk[16] = { 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16 };
    const uint8_t rnd[8] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x01, 0x02 };

    assert(bt_manager_store_single_ds4(&ipc, bd, ltk, 0u, 2u, "Xbox Wireless Controller") >= 0);
    assert(bt_manager_set_ble_bond(&ipc, bd, HCI_LE_ADDR_PUBLIC, ltk, 0x1234u, rnd) >= 0);

    char ini[1024];
    size_t len = bt_manager_export_ini(&ipc, ini, sizeof(ini));
    assert(len > 0u);
    assert(bt_manager_import_ini(&ipc2, ini, len) == 1);

    const bt_paired_device_t *d = bt_manager_find_paired(&ipc2, bd);
    assert(d != NULL);
    assert(d->is_ble);
    assert(d->player == 2u);
    assert(d->ble_addr_type == HCI_LE_ADDR_PUBLIC);
    assert(d->ble_ediv == 0x1234u);
    assert(memcmp(d->link_key, ltk, 16u) == 0);
    assert(memcmp(d->ble_rand, rnd, 8u) == 0);
    assert(strcmp(d->name, "Xbox Wireless Controller") == 0);

    printf("[PASS] BLE bond INI export/import (LTK, EDIV, RAND, addr_type, player)\n");
}

static void test_ble_third_party_adv_filter(void) {
    hci_le_adv_item_t it;

    memset(&it, 0, sizeof(it));
    memcpy(it.name, "Thunderobot G50S", sizeof("Thunderobot G50S"));
    assert(hci_le_adv_is_gamepad(&it));

    memset(&it, 0, sizeof(it));
    memcpy(it.name, "THUNDEROBOT G25", sizeof("THUNDEROBOT G25"));
    assert(hci_le_adv_is_gamepad(&it));

    memset(&it, 0, sizeof(it));
    it.appearance = BLE_APPEARANCE_JOYSTICK;
    assert(hci_le_adv_is_gamepad(&it));

    memset(&it, 0, sizeof(it));
    it.appearance = BLE_APPEARANCE_HID_GENERIC;
    assert(hci_le_adv_is_gamepad(&it));

    memset(&it, 0, sizeof(it));
    memcpy(it.name, "Samsung Smart TV", sizeof("Samsung Smart TV"));
    assert(!hci_le_adv_is_gamepad(&it));

    /* MTU Exchange + fallback BLE generico 9 bytes */
    hogp_env_t henv;
    memset(&henv, 0, sizeof(henv));
    ble_hogp_client_t hc;
    ble_hogp_init(&hc, 0x0040u, mock_att_send, mock_on_gp, &henv);
    uint8_t mtu_req[3] = { ATT_OP_EXCHANGE_MTU_REQ, 0x40, 0x00 };
    ble_hogp_on_att_pdu(&hc, mtu_req, sizeof(mtu_req));
    assert(henv.last_att[0] == ATT_OP_EXCHANGE_MTU_RSP);
    uint8_t gen_ntf[3 + 9] = {
        ATT_OP_HANDLE_VALUE_NTF, 0x12, 0x00,
        0x80, 0x80, 0x80, 0x80, 0x28, 0x00, 0x00, 0x00, 0x00 /* Cross pressed */
    };
    ble_hogp_on_att_pdu(&hc, gen_ntf, sizeof(gen_ntf));
    assert(henv.gp_count == 1 && (henv.last_gp.buttons & X360_BTN_A) != 0);

    printf("[PASS] filtro BLE + MTU Exchange + fallback HID generico 9B\n");
}

int main(void) {
    test_xbox_hid_parser_and_rumble();
    test_hci_le_adv_and_conn();
    test_ble_smp_crypto_and_flow();
    test_ble_hogp_discovery_and_ntf();
    test_ble_ini_persistence();
    test_ble_third_party_adv_filter();
    return 0;
}
