/*
 * LE Secure Connections — primitivas (Bluetooth Core Vol 3 Part H 2.2.6/2.2.7).
 *
 * Curva P-256 (secp256r1) com aritmetica de campo em 4 limbos de 64 bits,
 * reducao modular por divisao binaria (corretude trivial, velocidade
 * irrelevante: pareamento roda uma vez). Sem FPU, sem alocacao dinamica.
 */
#include "ble_smp_sc.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* Campo finito mod p (p256). Limbs little-endian.                     */
/* ------------------------------------------------------------------ */

#define P256_LIMBS 4u

/* p = 2^256 - 2^224 + 2^192 + 2^96 - 1 (BE hex: ffffffff00000001...ffffffff) */
static const uint64_t k_p[4] = {
    0xFFFFFFFFFFFFFFFFull, 0x00000000FFFFFFFFull,
    0x0000000000000000ull, 0xFFFFFFFF00000001ull
};

/* b da curva: 5AC635D8 AA3A93E7 B3EBBD55 769886BC 651D06B0 CC53B0F6
 *             3BCE3C3E 27D2604B  (limb0 = BE64 dos 8 bytes finais). */
static const uint64_t k_b[4] = {
    0x3BCE3C3E27D2604Bull, 0x651D06B0CC53B0F6ull,
    0xB3EBBD55769886BCull, 0x5AC635D8AA3A93E7ull
};

static void fe_zero(uint64_t r[4]) { memset(r, 0, sizeof(uint64_t) * 4u); }

static void fe_copy(uint64_t r[4], const uint64_t a[4]) { memcpy(r, a, sizeof(uint64_t) * 4u); }

static int fe_is_zero(const uint64_t a[4]) {
    return a[0] == 0u && a[1] == 0u && a[2] == 0u && a[3] == 0u;
}

static int fe_cmp(const uint64_t a[4], const uint64_t b[4]) {
    for (int i = 3; i >= 0; i--) {
        if (a[i] < b[i]) return -1;
        if (a[i] > b[i]) return 1;
    }
    return 0;
}

/* Assume a >= b. borrow_out = 1 se a < b (como inteiros de 256 bits). */
static void fe_sub(uint64_t r[4], const uint64_t a[4], const uint64_t b[4]) {
    uint64_t borrow = 0;
    for (int i = 0; i < 4; i++) {
        const uint64_t bi = b[i] + borrow;
        const uint64_t b_over = (bi < b[i]) ? 1u : 0u;
        const uint64_t a_lt = (a[i] < bi) ? 1u : 0u;
        r[i] = a[i] - bi;
        borrow = (a_lt + b_over > 0u) ? 1u : 0u;
    }
}

/* multi 64x64 -> hi:lo, sem __int128 (portavel ao PowerPC). */
static void mul64(uint64_t a, uint64_t b, uint64_t *hi, uint64_t *lo) {
    const uint64_t a0 = a & 0xFFFFFFFFull, a1 = a >> 32;
    const uint64_t b0 = b & 0xFFFFFFFFull, b1 = b >> 32;
    const uint64_t p00 = a0 * b0;
    const uint64_t p01 = a0 * b1;
    const uint64_t p10 = a1 * b0;
    const uint64_t p11 = a1 * b1;
    const uint64_t m = p01 + p10;
    const uint64_t c = (m < p01) ? 1u : 0u;    /* estouro de p01+p10 */
    const uint64_t ms = m << 32;
    const uint64_t c2 = (p00 > 0xFFFFFFFFFFFFFFFFull - ms) ? 1u : 0u;
    *lo = p00 + ms;
    /* o carry c dobra em c*2^96 = (c << 32) * 2^64 */
    *hi = p11 + (m >> 32) + c2 + (c << 32);
}

/* r = a * b (8 limbos, sem reducao). */
static void fe_mul_raw(uint64_t r[8], const uint64_t a[4], const uint64_t b[4]) {
    memset(r, 0, sizeof(uint64_t) * 8u);
    for (int i = 0; i < 4; i++) {
        uint64_t carry = 0;
        for (int j = 0; j < 4; j++) {
            uint64_t hi, lo;
            mul64(a[j], b[i], &hi, &lo);
            const uint64_t t = lo + carry;
            const uint64_t c1 = (t < lo) ? 1u : 0u;
            const uint64_t s = r[i + j] + t;
            const uint64_t c2 = (s < r[i + j]) ? 1u : 0u;
            r[i + j] = s;
            carry = hi + c1 + c2; /* hi <= 2^64-2^33+1; +2 nao estoura */
        }
        uint64_t k = i + 4;
        while (carry != 0u && k < 8u) {
            const uint64_t s = r[k] + carry;
            carry = (s < r[k]) ? 1u : 0u;
            r[k] = s;
            k++;
        }
    }
}

/*
 * r = a mod p. a tem 8 limbos (< 2^512). Divisao binaria por
 * subtracao condicional: remove 2^k * p de a, k de 256 a 0.
 */
static void fe_reduce(uint64_t r[4], const uint64_t a[8]) {
    uint64_t x[9];
    memcpy(x, a, sizeof(uint64_t) * 8u);
    x[8] = 0;
    for (int k = 256; k >= 0; k--) {
        uint64_t t[9];
        const int limb = k >> 6;
        const int shift = k & 63;
        memset(t, 0, sizeof(t));
        if (shift == 0) {
            for (int i = 0; i < 4; i++) t[i + limb] = k_p[i];
        } else {
            for (int i = 0; i < 4; i++) {
                t[i + limb] |= k_p[i] << shift;
                t[i + limb + 1] |= k_p[i] >> (64 - shift);
            }
        }
        int ge = 1;
        for (int i = 8; i >= 0; i--) {
            if (x[i] < t[i]) { ge = 0; break; }
            if (x[i] > t[i]) break;
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int i = 0; i < 9; i++) {
                const uint64_t ti = t[i] + borrow;
                const uint64_t b_over = (ti < t[i]) ? 1u : 0u;
                const uint64_t a_lt = (x[i] < ti) ? 1u : 0u;
                x[i] = x[i] - ti;
                borrow = (a_lt + b_over > 0u) ? 1u : 0u;
            }
        }
    }
    for (int i = 0; i < 4; i++) r[i] = x[i];
}

static void fe_add(uint64_t r[4], const uint64_t a[4], const uint64_t b[4]) {
    uint64_t c[8];
    uint64_t carry = 0;
    for (int i = 0; i < 4; i++) {
        const uint64_t t0 = a[i] + b[i];
        const uint64_t c1 = (t0 < a[i]) ? 1u : 0u;
        const uint64_t t = t0 + carry;
        const uint64_t c2 = (t < t0) ? 1u : 0u;
        c[i] = t;
        carry = c1 + c2;
    }
    c[4] = carry;
    c[5] = 0u; c[6] = 0u; c[7] = 0u;
    fe_reduce(r, c);
}

static void fe_sub_mod(uint64_t r[4], const uint64_t a[4], const uint64_t b[4]) {
    if (fe_cmp(a, b) >= 0) {
        fe_sub(r, a, b);
    } else {
        uint64_t tmp[4];
        fe_sub(tmp, k_p, b);
        fe_add(r, a, tmp);
    }
}

static void fe_mul(uint64_t r[4], const uint64_t a[4], const uint64_t b[4]) {
    uint64_t raw[8];
    fe_mul_raw(raw, a, b);
    fe_reduce(r, raw);
}

static void fe_sqr(uint64_t r[4], const uint64_t a[4]) { fe_mul(r, a, a); }

static void fe_small_mul3(uint64_t r[4], const uint64_t a[4]) {
    uint64_t a2[4];
    fe_add(a2, a, a);
    fe_add(r, a2, a);
}

/* r = a^(p-2) mod p (inversa por Fermat). */
static void fe_inv(uint64_t r[4], const uint64_t a[4]) {
    /* p - 2 = ffffffff00000001000000000000000000000000fffffffffffffffffffffffd */
    static const uint8_t k_exp[32] = {
        0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x01, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0xFF
    }; /* little-endian */
    uint64_t base[4];
    uint64_t out[4] = { 1u, 0u, 0u, 0u };
    fe_copy(base, a);
    for (int byte = 0; byte < 32; byte++) {
        for (int bit = 0; bit < 8; bit++) {
            if ((k_exp[byte] >> bit) & 1u) fe_mul(out, out, base);
            fe_sqr(base, base);
        }
    }
    fe_copy(r, out);
}

/* ------------------------------------------------------------------ */
/* Pontos (coordenadas Jacobianas). a = -3.                            */
/* ------------------------------------------------------------------ */

typedef struct {
    uint64_t x[4], y[4], z[4];
} pt_t;

/* Gerador G = (6B17D1F2 E12C4247 F8BCE6E5 63A440F2 77037D81 2DEB33A0
 *               F4A13945 D898C296,
 *               4FE342E2 FE1A7F9B 8EE7EB4A 7C0F9E16 2BCE3357 6B315ECE
 *               CBB64068 37BF51F5). */
static const uint64_t k_gx[4] = {
    0xF4A13945D898C296ull, 0x77037D812DEB33A0ull,
    0xF8BCE6E563A440F2ull, 0x6B17D1F2E12C4247ull
};
static const uint64_t k_gy[4] = {
    0xCBB6406837BF51F5ull, 0x2BCE33576B315ECEull,
    0x8EE7EB4A7C0F9E16ull, 0x4FE342E2FE1A7F9Bull
};

static void pt_set_inf(pt_t *p) { fe_zero(p->x); fe_zero(p->y); fe_zero(p->z); }

static int pt_is_inf(const pt_t *p) { return fe_is_zero(p->z); }

/* (X1,Y1,Z1) = 2*(X1,Y1,Z1). dbl-2007-bl com a = -3. */
static void pt_double(pt_t *r, const pt_t *p) {
    uint64_t xx[4], yy[4], yyyy[4], zz[4], s[4], m[4], t[4], u[4], v[4], w[4];
    fe_sqr(xx, p->x);
    fe_sqr(yy, p->y);
    fe_sqr(yyyy, yy);
    fe_sqr(zz, p->z);
    /* S = 2*((X1+YY)^2 - XX - YYYY) */
    fe_add(u, p->x, yy);
    fe_sqr(u, u);
    fe_sub_mod(u, u, xx);
    fe_sub_mod(u, u, yyyy);
    fe_add(s, u, u);
    /* M = 3*(XX - ZZ^2)  (a = -3) */
    fe_sqr(w, zz);
    fe_sub_mod(m, xx, w);
    fe_small_mul3(m, m);
    /* T = M^2 - 2*S */
    fe_sqr(t, m);
    fe_sub_mod(t, t, s);
    fe_sub_mod(t, t, s);
    fe_copy(r->x, t);
    /* Z3 = (Y1+Z1)^2 - YY - ZZ. Calcular ANTES de tocar r->y/r->z:
     * quando r == p (alias), p->y ainda e o Y1 original aqui. */
    fe_add(u, p->y, p->z);
    fe_sqr(u, u);
    fe_sub_mod(u, u, yy);
    fe_sub_mod(u, u, zz);
    fe_copy(r->z, u);
    /* Y3 = M*(S-T) - 8*YYYY (so usa locais s/t/m/yyyy). */
    fe_sub_mod(u, s, t);
    fe_mul(v, m, u);
    fe_add(w, yyyy, yyyy);
    fe_add(w, w, w);
    fe_add(w, w, w);
    fe_sub_mod(r->y, v, w);
}

/* (X1,Y1,Z1) += (X2,Y2) afin. madd-2007-bl. */
static void pt_add_aff(pt_t *r, const pt_t *p, const uint64_t x2[4], const uint64_t y2[4]) {
    uint64_t z1z1[4], u2[4], s2[4], h[4], hh[4], i[4], j[4], rr[4], v[4], t[4];
    fe_sqr(z1z1, p->z);
    fe_mul(u2, x2, z1z1);
    fe_mul(t, p->z, z1z1);
    fe_mul(s2, y2, t);
    fe_sub_mod(h, u2, p->x);
    fe_sqr(hh, h);
    fe_add(i, hh, hh);
    fe_add(i, i, i); /* I = 4*HH */
    fe_mul(j, h, i);
    fe_sub_mod(rr, s2, p->y);
    fe_add(rr, rr, rr); /* r = 2*(S2-Y1) */
    fe_mul(v, p->x, i);
    fe_sqr(t, rr);
    fe_sub_mod(t, t, j);
    fe_sub_mod(t, t, v);
    fe_sub_mod(t, t, v);
    fe_copy(r->x, t);
    /* Y3 = r*(V-X3) - 2*Y1*J */
    fe_sub_mod(t, v, r->x);
    fe_mul(t, rr, t);
    fe_mul(u2, p->y, j);
    fe_add(u2, u2, u2);
    fe_sub_mod(r->y, t, u2);
    /* Z3 = (Z1+H)^2 - Z1Z1 - HH */
    fe_add(t, p->z, h);
    fe_sqr(t, t);
    fe_sub_mod(t, t, z1z1);
    fe_sub_mod(t, t, hh);
    fe_copy(r->z, t);
}

static void pt_to_affine(uint64_t x[4], uint64_t y[4], const pt_t *p) {
    uint64_t zi[4], zi2[4], zi3[4];
    fe_inv(zi, p->z);
    fe_sqr(zi2, zi);
    fe_mul(zi3, zi2, zi);
    fe_mul(x, p->x, zi2);
    fe_mul(y, p->y, zi3);
}

/* ------------------------------------------------------------------ */
/* Conversao de bytes (wire = little-endian).                          */
/* ------------------------------------------------------------------ */

static void bytes_to_fe(uint64_t f[4], const uint8_t b[32]) {
    for (int i = 0; i < 4; i++) {
        uint64_t v = 0;
        for (int j = 0; j < 8; j++) v |= (uint64_t)b[i * 8 + j] << (8 * j);
        f[i] = v;
    }
}

static void fe_to_bytes(uint8_t b[32], const uint64_t f[4]) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 8; j++) b[i * 8 + j] = (uint8_t)(f[i] >> (8 * j));
    }
}

/* r = k * G (k em 32 bytes little-endian). Double-and-add MSB-first. */
static void pt_mul_gen(pt_t *r, const uint8_t k[32]) {
    pt_t acc;
    pt_set_inf(&acc);
    for (int byte = 31; byte >= 0; byte--) {
        for (int bit = 7; bit >= 0; bit--) {
            if (!pt_is_inf(&acc)) pt_double(&acc, &acc);
            if ((k[byte] >> bit) & 1u) {
                if (pt_is_inf(&acc)) {
                    fe_copy(acc.x, k_gx);
                    fe_copy(acc.y, k_gy);
                    acc.z[0] = 1u; acc.z[1] = 0u; acc.z[2] = 0u; acc.z[3] = 0u;
                } else {
                    pt_add_aff(&acc, &acc, k_gx, k_gy);
                }
            }
        }
    }
    *r = acc;
}

/* r = k * P (P afin, validado). */
static bool pt_mul_aff(pt_t *r, const uint8_t k[32],
                       const uint64_t px[4], const uint64_t py[4]) {
    pt_t acc;
    pt_set_inf(&acc);
    for (int byte = 31; byte >= 0; byte--) {
        for (int bit = 7; bit >= 0; bit--) {
            if (!pt_is_inf(&acc)) pt_double(&acc, &acc);
            if ((k[byte] >> bit) & 1u) {
                if (pt_is_inf(&acc)) {
                    fe_copy(acc.x, px);
                    fe_copy(acc.y, py);
                    acc.z[0] = 1u; acc.z[1] = 0u; acc.z[2] = 0u; acc.z[3] = 0u;
                } else {
                    pt_add_aff(&acc, &acc, px, py);
                }
            }
        }
    }
    *r = acc;
    return !pt_is_inf(&acc);
}

/* ------------------------------------------------------------------ */
/* API publica                                                         */
/* ------------------------------------------------------------------ */

void ble_smp_sc_pub_from_priv(const uint8_t priv[32], uint8_t pub[64]) {
    pt_t p;
    uint64_t x[4], y[4];
    pt_mul_gen(&p, priv);
    if (pt_is_inf(&p)) {
        memset(pub, 0, 64u);
        return;
    }
    pt_to_affine(x, y, &p);
    fe_to_bytes(pub, x);
    fe_to_bytes(pub + 32, y);
}

bool ble_smp_sc_pub_valid(const uint8_t pub[64]) {
    uint64_t x[4], y[4], lhs[4], rhs[4], t[4];
    bytes_to_fe(x, pub);
    bytes_to_fe(y, pub + 32);
    if (fe_cmp(x, k_p) >= 0 || fe_cmp(y, k_p) >= 0) return false;
    fe_sqr(lhs, y);
    fe_sqr(t, x);
    fe_mul(rhs, t, x);
    /* -3x */
    fe_small_mul3(t, x);
    fe_sub_mod(rhs, rhs, t);
    fe_add(rhs, rhs, k_b);
    return fe_cmp(lhs, rhs) == 0;
}

bool ble_smp_sc_ecdh(const uint8_t priv[32], const uint8_t peer_pub[64],
                     uint8_t dhkey[32]) {
    uint64_t px[4], py[4];
    pt_t acc;
    uint64_t kx[4], ky[4];
    if (!ble_smp_sc_pub_valid(peer_pub)) return false;
    bytes_to_fe(px, peer_pub);
    bytes_to_fe(py, peer_pub + 32);
    if (!pt_mul_aff(&acc, priv, px, py)) return false;
    pt_to_affine(kx, ky, &acc);
    fe_to_bytes(dhkey, kx);
    return true;
}

/* ------------------------------------------------------------------ */
/* AES-CMAC (RFC 4493) sobre ble_smp_aes128_ecb (chaves BE).           */
/* ------------------------------------------------------------------ */

void ble_smp_aes128_ecb(const uint8_t key_be[16], const uint8_t in_be[16], uint8_t out_be[16]);

static void cmac_shift_left(uint8_t v[16]) {
    uint8_t carry = 0;
    for (int i = 15; i >= 0; i--) {
        const uint8_t nc = v[i] >> 7;
        v[i] = (uint8_t)((v[i] << 1) | carry);
        carry = nc;
    }
}

static void cmac_subkeys(const uint8_t key[16], uint8_t k1[16], uint8_t k2[16]) {
    uint8_t l[16], zero[16];
    memset(zero, 0, 16u);
    ble_smp_aes128_ecb(key, zero, l);
    memcpy(k1, l, 16u);
    cmac_shift_left(k1);
    if (l[0] & 0x80u) k1[15] ^= 0x87u;
    memcpy(k2, k1, 16u);
    cmac_shift_left(k2);
    if (k1[0] & 0x80u) k2[15] ^= 0x87u;
}

void ble_smp_aes_cmac(const uint8_t key[16], const uint8_t *msg, size_t len,
                      uint8_t mac[16]) {
    uint8_t k1[16], k2[16], x[16], y[16], last[16];
    size_t n, full, rem;
    cmac_subkeys(key, k1, k2);
    memset(x, 0, 16u);
    if (len == 0u) {
        memset(last, 0, 16u);
        last[0] = 0x80u;
        for (int i = 0; i < 16; i++) x[i] ^= last[i] ^ k2[i];
        ble_smp_aes128_ecb(key, x, mac);
        return;
    }
    n = (len + 15u) / 16u;
    full = n - 1u; /* blocos completos antes do ultimo */
    for (size_t b = 0; b < full; b++) {
        for (int i = 0; i < 16; i++) x[i] ^= msg[b * 16u + i];
        ble_smp_aes128_ecb(key, x, y);
        memcpy(x, y, 16u);
    }
    memset(last, 0, 16u);
    rem = len - full * 16u;
    memcpy(last, msg + full * 16u, rem);
    if (rem == 16u) {
        for (int i = 0; i < 16; i++) x[i] ^= last[i] ^ k1[i];
    } else {
        last[rem] = 0x80u;
        for (int i = 0; i < 16; i++) x[i] ^= last[i] ^ k2[i];
    }
    ble_smp_aes128_ecb(key, x, mac);
}

/* ------------------------------------------------------------------ */
/* f4 / f5 / f6 / g2                                                   */
/* ------------------------------------------------------------------ */

void ble_smp_sc_f4(const uint8_t pk_u[64], const uint8_t pk_v[64],
                   const uint8_t nonce_x[16], uint8_t z, uint8_t out[16]) {
    uint8_t key[16];
    uint8_t buf[64 + 64 + 16 + 1];
    memset(key, 0, 16u);
    memcpy(buf, pk_u, 64u);
    memcpy(buf + 64, pk_v, 64u);
    memcpy(buf + 128, nonce_x, 16u);
    buf[144] = z;
    ble_smp_aes_cmac(key, buf, sizeof(buf), out);
}

void ble_smp_sc_f5(const uint8_t dhkey[32], const uint8_t n1[16],
                   const uint8_t n2[16], const uint8_t a1[7],
                   const uint8_t a2[7], uint8_t mackey[16], uint8_t ltk[16]) {
    static const uint8_t k_salt[16] = {
        0x6C, 0x88, 0x83, 0x91, 0xAA, 0xF5, 0xA5, 0x38,
        0x60, 0x37, 0x0B, 0xDB, 0x5A, 0x60, 0x83, 0xBE
    };
    static const uint8_t k_keyid[4] = { 'b', 't', 'l', 'e' };
    static const uint8_t k_len[2] = { 0x01, 0x00 }; /* 256, big-endian */
    uint8_t t[16];
    uint8_t buf[1 + 4 + 16 + 16 + 7 + 7 + 2];
    ble_smp_aes_cmac(k_salt, dhkey, 32u, t);
    buf[0] = 0x00u;
    memcpy(buf + 1, k_keyid, 4u);
    memcpy(buf + 5, n1, 16u);
    memcpy(buf + 21, n2, 16u);
    memcpy(buf + 37, a1, 7u);
    memcpy(buf + 44, a2, 7u);
    memcpy(buf + 51, k_len, 2u);
    ble_smp_aes_cmac(t, buf, sizeof(buf), mackey);
    buf[0] = 0x01u;
    ble_smp_aes_cmac(t, buf, sizeof(buf), ltk);
}

void ble_smp_sc_f6(const uint8_t mackey[16], const uint8_t n1[16],
                   const uint8_t n2[16], const uint8_t r[16],
                   const uint8_t iocap[3], const uint8_t a1[7],
                   const uint8_t a2[7], uint8_t out[16]) {
    uint8_t buf[16 + 16 + 16 + 3 + 7 + 7];
    memcpy(buf, n1, 16u);
    memcpy(buf + 16, n2, 16u);
    memcpy(buf + 32, r, 16u);
    memcpy(buf + 48, iocap, 3u);
    memcpy(buf + 51, a1, 7u);
    memcpy(buf + 58, a2, 7u);
    ble_smp_aes_cmac(mackey, buf, sizeof(buf), out);
}

uint32_t ble_smp_sc_g2(const uint8_t pk_u[64], const uint8_t pk_v[64],
                       const uint8_t nonce_x[16], const uint8_t nonce_y[16]) {
    uint8_t key[16];
    uint8_t buf[64 + 64 + 16 + 16];
    uint8_t mac[16];
    memset(key, 0, 16u);
    memcpy(buf, pk_u, 64u);
    memcpy(buf + 64, pk_v, 64u);
    memcpy(buf + 128, nonce_x, 16u);
    memcpy(buf + 144, nonce_y, 16u);
    ble_smp_aes_cmac(key, buf, sizeof(buf), mac);
    return (uint32_t)mac[12] | ((uint32_t)mac[13] << 8) |
           ((uint32_t)mac[14] << 16) | ((uint32_t)mac[15] << 24);
}
