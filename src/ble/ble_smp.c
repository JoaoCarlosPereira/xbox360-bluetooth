#include "ble_smp.h"
#include "../hci/hci_core.h"
#include <string.h>

/* ---- Compact FIPS-197 AES-128 ECB (zero-alloc, no FPU/VMX) ---- */
static const uint8_t k_sbox[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t k_rcon[10] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

static uint8_t xtime(uint8_t x) {
    return (uint8_t)((x << 1) ^ ((x & 0x80u) ? 0x1bu : 0x00u));
}

void ble_smp_aes128_ecb(const uint8_t key_be[16], const uint8_t in_be[16], uint8_t out_be[16]) {
    uint8_t rk[176];
    uint8_t s[16];
    memcpy(rk, key_be, 16u);
    for (int i = 4; i < 44; i++) {
        uint8_t t[4];
        memcpy(t, rk + (i - 1) * 4, 4u);
        if ((i % 4) == 0) {
            uint8_t tmp = t[0];
            t[0] = (uint8_t)(k_sbox[t[1]] ^ k_rcon[(i / 4) - 1]);
            t[1] = k_sbox[t[2]];
            t[2] = k_sbox[t[3]];
            t[3] = k_sbox[tmp];
        }
        for (int j = 0; j < 4; j++) {
            rk[i * 4 + j] = (uint8_t)(rk[(i - 4) * 4 + j] ^ t[j]);
        }
    }

    memcpy(s, in_be, 16u);
    for (int i = 0; i < 16; i++) s[i] ^= rk[i];

    for (int round = 1; round <= 10; round++) {
        for (int i = 0; i < 16; i++) s[i] = k_sbox[s[i]];

        /* ShiftRows */
        uint8_t tmp = s[1]; s[1] = s[5]; s[5] = s[9]; s[9] = s[13]; s[13] = tmp;
        tmp = s[2]; s[2] = s[10]; s[10] = tmp;
        tmp = s[6]; s[6] = s[14]; s[14] = tmp;
        tmp = s[15]; s[15] = s[11]; s[11] = s[7]; s[7] = s[3]; s[3] = tmp;

        /* MixColumns (all rounds except final round 10) */
        if (round < 10) {
            for (int c = 0; c < 4; c++) {
                uint8_t *col = s + c * 4;
                uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                uint8_t x = (uint8_t)(a0 ^ a1 ^ a2 ^ a3);
                col[0] ^= (uint8_t)(x ^ xtime((uint8_t)(a0 ^ a1)));
                col[1] ^= (uint8_t)(x ^ xtime((uint8_t)(a1 ^ a2)));
                col[2] ^= (uint8_t)(x ^ xtime((uint8_t)(a2 ^ a3)));
                col[3] ^= (uint8_t)(x ^ xtime((uint8_t)(a3 ^ a0)));
            }
        }

        const uint8_t *rkp = rk + round * 16;
        for (int i = 0; i < 16; i++) s[i] ^= rkp[i];
    }

    memcpy(out_be, s, 16u);
}

static void rev16(const uint8_t in[16], uint8_t out[16]) {
    for (int i = 0; i < 16; i++) out[i] = in[15 - i];
}

static void smp_e_le(const uint8_t key_le[16], const uint8_t plain_le[16], uint8_t out_le[16]) {
    uint8_t k_be[16], p_be[16], c_be[16];
    rev16(key_le, k_be);
    rev16(plain_le, p_be);
    ble_smp_aes128_ecb(k_be, p_be, c_be);
    rev16(c_be, out_le);
}

void ble_smp_c1(const uint8_t k_le[16], const uint8_t r_le[16],
                const uint8_t preq_le[7], const uint8_t pres_le[7],
                uint8_t iat, const uint8_t ia_le[6],
                uint8_t rat, const uint8_t ra_le[6],
                uint8_t out_le[16]) {
    uint8_t p1[16], p2[16], x[16], t[16];
    p1[0] = (uint8_t)(iat & 1u);
    p1[1] = (uint8_t)(rat & 1u);
    memcpy(p1 + 2, preq_le, 7u);
    memcpy(p1 + 9, pres_le, 7u);

    for (int i = 0; i < 16; i++) x[i] = (uint8_t)(r_le[i] ^ p1[i]);
    smp_e_le(k_le, x, t);

    memcpy(p2 + 0, ra_le, 6u);
    memcpy(p2 + 6, ia_le, 6u);
    memset(p2 + 12, 0, 4u);

    for (int i = 0; i < 16; i++) x[i] = (uint8_t)(t[i] ^ p2[i]);
    smp_e_le(k_le, x, out_le);
}

void ble_smp_s1(const uint8_t k_le[16], const uint8_t r1_le[16],
                const uint8_t r2_le[16], uint8_t out_le[16]) {
    uint8_t rprime[16];
    memcpy(rprime + 0, r2_le, 8u);
    memcpy(rprime + 8, r1_le, 8u);
    smp_e_le(k_le, rprime, out_le);
}

void ble_smp_init(ble_smp_session_t *s, uint16_t acl_handle,
                  uint8_t iat, const uint8_t ia[6],
                  uint8_t rat, const uint8_t ra[6],
                  const uint8_t mrand[16],
                  ble_smp_send_pdu_fn send_pdu,
                  ble_smp_start_enc_fn start_enc,
                  void *cb_ctx) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->acl_handle = acl_handle;
    s->iat = iat;
    if (ia) memcpy(s->ia, ia, 6u);
    s->rat = rat;
    if (ra) memcpy(s->ra, ra, 6u);
    if (mrand) {
        memcpy(s->mrand, mrand, 16u);
    } else {
        for (int i = 0; i < 16; i++) s->mrand[i] = (uint8_t)(0x31u + i * 7u);
    }
    s->send_pdu = send_pdu;
    s->start_enc = start_enc;
    s->cb_ctx = cb_ctx;
}

int ble_smp_start_pairing(ble_smp_session_t *s) {
    if (!s || !s->send_pdu) return -1;
    s->preq[0] = SMP_CMD_PAIRING_REQ;
    s->preq[1] = 0x03u; /* NoInputNoOutput (Just Works) */
    s->preq[2] = 0x00u; /* OOB not present */
    s->preq[3] = 0x01u; /* Bonding, Legacy */
    s->preq[4] = 0x10u; /* Max Encryption Key Size = 16 */
    s->preq[5] = 0x00u; /* Initiator Key Distribution = none */
    s->preq[6] = 0x01u; /* Responder Key Distribution = EncKey (LTK + EDIV/RAND) */
    s->state = BLE_SMP_WAIT_PAIRING_RSP;
    return s->send_pdu(s->cb_ctx, s->acl_handle, s->preq, sizeof(s->preq));
}

void ble_smp_on_pdu(ble_smp_session_t *s, const uint8_t *pdu, size_t len) {
    static const uint8_t k_tk_zero[16] = { 0 };
    if (!s || !pdu || len < 1u) return;

    const uint8_t code = pdu[0];
    if (code == SMP_CMD_PAIRING_FAILED) {
        s->fail_reason = (len >= 2u) ? pdu[1] : 0xFFu;
        s->state = BLE_SMP_FAILED;
        return;
    }

    if (code == SMP_CMD_PAIRING_RSP && s->state == BLE_SMP_WAIT_PAIRING_RSP && len >= 7u) {
        uint8_t msg[17];
        memcpy(s->pres, pdu, 7u);
        msg[0] = SMP_CMD_PAIRING_CONFIRM;
        ble_smp_c1(k_tk_zero, s->mrand, s->preq, s->pres, s->iat, s->ia, s->rat, s->ra, msg + 1);
        s->state = BLE_SMP_WAIT_CONFIRM;
        if (s->send_pdu) s->send_pdu(s->cb_ctx, s->acl_handle, msg, sizeof(msg));
        return;
    }

    if (code == SMP_CMD_PAIRING_CONFIRM && s->state == BLE_SMP_WAIT_CONFIRM && len >= 17u) {
        uint8_t msg[17];
        memcpy(s->sconfirm, pdu + 1, 16u);
        msg[0] = SMP_CMD_PAIRING_RANDOM;
        memcpy(msg + 1, s->mrand, 16u);
        s->state = BLE_SMP_WAIT_RANDOM;
        if (s->send_pdu) s->send_pdu(s->cb_ctx, s->acl_handle, msg, sizeof(msg));
        return;
    }

    if (code == SMP_CMD_PAIRING_RANDOM && s->state == BLE_SMP_WAIT_RANDOM && len >= 17u) {
        uint8_t check[16];
        memcpy(s->srand, pdu + 1, 16u);
        ble_smp_c1(k_tk_zero, s->srand, s->preq, s->pres, s->iat, s->ia, s->rat, s->ra, check);
        if (memcmp(check, s->sconfirm, 16u) != 0) {
            uint8_t fail[2] = { SMP_CMD_PAIRING_FAILED, 0x04u }; /* Confirm Value Failed */
            s->fail_reason = 0x04u;
            s->state = BLE_SMP_FAILED;
            if (s->send_pdu) s->send_pdu(s->cb_ctx, s->acl_handle, fail, sizeof(fail));
            return;
        }
        ble_smp_s1(k_tk_zero, s->srand, s->mrand, s->stk);
        s->state = BLE_SMP_WAIT_ENCRYPT;
        if (s->start_enc) {
            static const uint8_t zero8[8] = { 0 };
            s->start_enc(s->cb_ctx, s->acl_handle, zero8, 0u, s->stk);
        }
        return;
    }

    if (code == SMP_CMD_ENC_INFO && len >= 17u) {
        memcpy(s->ltk, pdu + 1, 16u);
        s->has_ltk = true;
        if (s->has_ltk && s->has_master_id) s->state = BLE_SMP_BONDED;
        return;
    }

    if (code == SMP_CMD_MASTER_ID && len >= 11u) {
        s->ediv = hci_get_le16(pdu + 1);
        memcpy(s->rand8, pdu + 3, 8u);
        s->has_master_id = true;
        if (s->has_ltk && s->has_master_id) s->state = BLE_SMP_BONDED;
        return;
    }
}

void ble_smp_on_encrypted(ble_smp_session_t *s) {
    if (!s) return;
    if (s->state == BLE_SMP_WAIT_ENCRYPT) {
        s->state = (s->has_ltk && s->has_master_id) ? BLE_SMP_BONDED : BLE_SMP_WAIT_KEYS;
    }
}
