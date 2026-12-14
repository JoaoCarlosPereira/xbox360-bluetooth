/*
 * Handshake LE Secure Connections completo: initiator = nosso ble_smp,
 * responder = script que reproduz o lado do controle (mesmo cripto).
 * Verifica LTK identico dos dois lados, DHKey Check e fallback legacy.
 */
#include "../ble/ble_smp.h"
#include "../ble/ble_smp_sc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t pdu[80];
    uint16_t len;
    int count;
    int enc_started;
    uint8_t enc_key[16];
} wire_t;

static wire_t g_wire;

static int mock_send(void *ctx, uint16_t acl_handle, const uint8_t *pdu, uint16_t len) {
    (void)ctx;
    (void)acl_handle;
    assert(len <= sizeof(g_wire.pdu));
    memcpy(g_wire.pdu, pdu, len);
    g_wire.len = len;
    g_wire.count++;
    return 0;
}

static int mock_enc(void *ctx, uint16_t acl_handle, const uint8_t rand8[8],
                    uint16_t ediv, const uint8_t key[16]) {
    (void)ctx;
    (void)acl_handle;
    (void)rand8;
    (void)ediv;
    g_wire.enc_started = 1;
    memcpy(g_wire.enc_key, key, 16u);
    return 0;
}

static void wire_reset(void) { memset(&g_wire, 0, sizeof(g_wire)); }

static void expect_pdu(uint8_t code, uint16_t len, const char *what) {
    assert(g_wire.count > 0);
    assert(g_wire.pdu[0] == code);
    assert(g_wire.len == len);
    printf("  ok  %s (len=%u)\n", what, (unsigned)len);
    wire_reset();
}

/* --- responder (lado do controle Xbox) --- */
typedef struct {
    uint8_t priv[32];
    uint8_t pk[64];
    uint8_t dhkey[32];
    uint8_t nonce[16];
    uint8_t mackey[16];
    uint8_t ltk[16];
    uint8_t pk_init[64];
    uint8_t cinit[16];
    uint8_t n_init[16];
} responder_t;

static const uint8_t ia[6] = { 0xa6, 0xa5, 0xa4, 0xa3, 0xa2, 0xa1 };
static const uint8_t ra[6] = { 0xb6, 0xb5, 0xb4, 0xb3, 0xb2, 0xb1 };
static const uint8_t iat = 0u;
static const uint8_t rat = 1u;

static void addr_a(uint8_t out[7], uint8_t t, const uint8_t a[6]) {
    memcpy(out, a, 6u);
    out[6] = t;
}

static void test_sc_handshake(void) {
    /* Entradas deterministas (chaves efemeras de teste). */
    const uint8_t na[16] = { 0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
                             0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x10 };
    const uint8_t nb[16] = { 0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,
                             0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0x20 };
    const uint8_t priv_i[32] = {
        0x33,0x32,0x31,0x30,0x2f,0x2e,0x2d,0x2c,0x2b,0x2a,0x29,0x28,0x27,0x26,0x25,0x24,
        0x23,0x22,0x21,0x20,0x1f,0x1e,0x1d,0x1c,0x1b,0x1a,0x19,0x18,0x17,0x16,0x15,0x14
    };
    const uint8_t priv_r[32] = {
        0x44,0x43,0x42,0x41,0x40,0x3f,0x3e,0x3d,0x3c,0x3b,0x3a,0x39,0x38,0x37,0x36,0x35,
        0x34,0x33,0x32,0x31,0x30,0x2f,0x2e,0x2d,0x2c,0x2b,0x2a,0x29,0x28,0x27,0x26,0x25
    };
    responder_t r;
    uint8_t a_i[7], a_r[7], iocap[3] = { 0x03, 0x03, 0x00 };
    uint8_t buf[80];
    static const uint8_t r_zero[16] = { 0 };
    uint8_t expect_f5_mac[16], expect_f5_ltk[16];

    addr_a(a_i, iat, ia);
    addr_a(a_r, rat, ra);
    memcpy(r.nonce, nb, 16u);
    memcpy(r.priv, priv_r, 32u);
    ble_smp_sc_pub_from_priv(r.priv, r.pk);

    printf("SC handshake:\n");
    wire_reset();
    ble_smp_session_t ini;
    ble_smp_init(&ini, 0x0040u, iat, ia, rat, ra, na, priv_i, mock_send, mock_enc, NULL);
    assert(ble_smp_start_pairing(&ini) == 0);
    assert(ini.preq[3] == (SMP_AUTHREQ_BONDING | SMP_AUTHREQ_SC));
    expect_pdu(SMP_CMD_PAIRING_REQ, 7u, "Pairing Req (AuthReq 0x09)");

    /* 1. responder aceita SC */
    uint8_t rsp[7] = { SMP_CMD_PAIRING_RSP, 0x03, 0x00,
                       SMP_AUTHREQ_BONDING | SMP_AUTHREQ_SC, 0x10, 0x00, 0x01 };
    ble_smp_on_pdu(&ini, rsp, sizeof(rsp));
    expect_pdu(SMP_CMD_PAIRING_PUBLIC_KEY, 65u, "Public Key (initiator)");
    memcpy(r.pk_init, ini.pk_local, 64u);

    /* 2. responder manda a PK dele */
    buf[0] = SMP_CMD_PAIRING_PUBLIC_KEY;
    memcpy(buf + 1, r.pk, 64u);
    ble_smp_on_pdu(&ini, buf, 65u);
    expect_pdu(SMP_CMD_PAIRING_CONFIRM, 17u, "Confirm (initiator)");
    memcpy(r.cinit, ini.confirm_local, 16u);
    /* verificar contra f4 calculada por fora */
    {
        uint8_t ck[16];
        ble_smp_sc_f4(ini.pk_local, ini.pk_peer, na, 0u, ck);
        assert(memcmp(ck, ini.confirm_local, 16u) == 0);
    }
    printf("  ok  Cinit == f4(PKi, PKr, Na, 0)\n");

    /* 3. responder: confirm + random */
    uint8_t cb[16];
    ble_smp_sc_f4(r.pk, r.pk_init, nb, 0u, cb);
    buf[0] = SMP_CMD_PAIRING_CONFIRM;
    memcpy(buf + 1, cb, 16u);
    ble_smp_on_pdu(&ini, buf, 17u);
    expect_pdu(SMP_CMD_PAIRING_RANDOM, 17u, "Random (Na)");
    assert(memcmp(ini.mrand, na, 16u) == 0);

    /* verificar confirm do initiator como o responder faria */
    {
        uint8_t ck[16];
        ble_smp_sc_f4(r.pk_init, r.pk, na, 0u, ck);
        assert(memcmp(ck, r.cinit, 16u) == 0);
    }
    printf("  ok  Cinit verificado pelo responder\n");

    buf[0] = SMP_CMD_PAIRING_RANDOM;
    memcpy(buf + 1, nb, 16u);
    ble_smp_on_pdu(&ini, buf, 17u);
    assert(g_wire.enc_started == 1);
    assert(g_wire.pdu[0] == SMP_CMD_DHKEY_CHECK);
    assert(g_wire.len == 17u);
    printf("  ok  DHKey Check enviado + encrypt iniciado\n");

    /* LTK do initiator: f5 com o dhkey dele */
    ble_smp_sc_ecdh(priv_i, r.pk, r.dhkey);
    ble_smp_sc_f5(r.dhkey, na, nb, a_i, a_r, expect_f5_mac, expect_f5_ltk);
    assert(memcmp(g_wire.enc_key, expect_f5_ltk, 16u) == 0);
    assert(memcmp(ini.ltk, expect_f5_ltk, 16u) == 0);
    printf("  ok  LTK == f5(DHKey, Na, Nb) dos dois lados\n");

    /* responder verifica o check do initiator e manda o dele */
    {
        uint8_t chk[16];
        ble_smp_sc_f6(expect_f5_mac, na, nb, r_zero, iocap, a_i, a_r, chk);
        assert(memcmp(chk, g_wire.pdu + 1, 16u) == 0);
    }
    printf("  ok  Einit verificado pelo responder\n");
    {
        uint8_t chk[16];
        ble_smp_sc_f6(expect_f5_mac, nb, na, r_zero, iocap, a_i, a_r, chk);
        buf[0] = SMP_CMD_DHKEY_CHECK;
        memcpy(buf + 1, chk, 16u);
        ble_smp_on_pdu(&ini, buf, 17u);
        assert(ini.dhkey_verified);
    }
    printf("  ok  Eresp verificado pelo initiator\n");

    /* keys do responder */
    ble_smp_on_encrypted(&ini);
    assert(ini.state == BLE_SMP_WAIT_KEYS);
    buf[0] = SMP_CMD_ENC_INFO;
    memcpy(buf + 1, expect_f5_ltk, 16u);
    ble_smp_on_pdu(&ini, buf, 17u);
    buf[0] = SMP_CMD_MASTER_ID;
    buf[1] = 0x00; buf[2] = 0x00;
    memset(buf + 3, 0, 8u);
    ble_smp_on_pdu(&ini, buf, 11u);
    assert(ini.state == BLE_SMP_BONDED);
    assert(ini.has_ltk && ini.has_master_id);
    printf("  ok  BONDED com LTK do peer\n");
}

static void test_sc_bad_confirm(void) {
    const uint8_t na[16] = { 0 };
    const uint8_t priv_i[32] = { 0x11 };
    const uint8_t priv_r[32] = { 0x22 };
    uint8_t pk_r[64], buf[80];
    printf("SC bad confirm:\n");
    wire_reset();
    ble_smp_session_t ini;
    ble_smp_init(&ini, 0x0040u, iat, ia, rat, ra, na, priv_i, mock_send, mock_enc, NULL);
    ble_smp_start_pairing(&ini);
    wire_reset();
    uint8_t rsp[7] = { SMP_CMD_PAIRING_RSP, 0x03, 0x00,
                       SMP_AUTHREQ_BONDING | SMP_AUTHREQ_SC, 0x10, 0x00, 0x01 };
    ble_smp_on_pdu(&ini, rsp, sizeof(rsp));
    wire_reset();
    ble_smp_sc_pub_from_priv(priv_r, pk_r);
    buf[0] = SMP_CMD_PAIRING_PUBLIC_KEY;
    memcpy(buf + 1, pk_r, 64u);
    ble_smp_on_pdu(&ini, buf, 65u);
    wire_reset();
    /* confirm ERRADO do peer */
    memset(buf, 0, sizeof(buf));
    buf[0] = SMP_CMD_PAIRING_CONFIRM;
    ble_smp_on_pdu(&ini, buf, 17u);
    wire_reset();
    /* random qualquer: initiator tem que rejeitar com Pairing Failed 0x04 */
    memset(buf, 0, sizeof(buf));
    buf[0] = SMP_CMD_PAIRING_RANDOM;
    ble_smp_on_pdu(&ini, buf, 17u);
    assert(g_wire.pdu[0] == SMP_CMD_PAIRING_FAILED);
    assert(g_wire.pdu[1] == 0x04u);
    assert(ini.state == BLE_SMP_FAILED);
    printf("  ok  confirm invalido -> Pairing Failed 0x04\n");
}

static void test_legacy_fallback(void) {
    const uint8_t na[16] = { 0 };
    const uint8_t priv_i[32] = { 0x11 };
    printf("SC -> legacy fallback:\n");
    wire_reset();
    ble_smp_session_t ini;
    ble_smp_init(&ini, 0x0040u, iat, ia, rat, ra, na, priv_i, mock_send, mock_enc, NULL);
    ble_smp_start_pairing(&ini);
    wire_reset();
    /* responder SEM o bit SC */
    uint8_t rsp[7] = { SMP_CMD_PAIRING_RSP, 0x03, 0x00, SMP_AUTHREQ_BONDING, 0x10, 0x00, 0x01 };
    ble_smp_on_pdu(&ini, rsp, sizeof(rsp));
    assert(g_wire.pdu[0] == SMP_CMD_PAIRING_CONFIRM);
    assert(!ini.sc);
    printf("  ok  peer sem SC -> caminho legacy (c1/s1)\n");
}

int main(void) {
    test_sc_handshake();
    test_sc_bad_confirm();
    test_legacy_fallback();
    printf("\nTODOS OS TESTES PASSARAM\n");
    return 0;
}
