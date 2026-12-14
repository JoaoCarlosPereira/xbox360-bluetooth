/*
 * Testes da base LE SC no host (Mac/Linux): vetores RFC 4493 (AES-CMAC)
 * e RFC 5903 8.1 (P-256 ECDH). Nao depende de HCI.
 *
 * build: cc -O2 -o test_smp_sc ble_smp.c ble_smp_sc.c test_smp_sc.c
 */
#include "../ble/ble_smp_sc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* hex big-endian -> bytes */
static size_t hex_to_bytes(const char *hex, uint8_t *out, size_t cap) {
    size_t n = strlen(hex) / 2u;
    assert(n <= cap);
    for (size_t i = 0; i < n; i++) {
        out[i] = (uint8_t)((hexval(hex[2 * i]) << 4) | hexval(hex[2 * i + 1]));
    }
    return n;
}

/* hex BE de 32 bytes -> array little-endian (wire) */
static void hex32_to_le(const char *hex, uint8_t le[32]) {
    uint8_t be[32];
    hex_to_bytes(hex, be, 32u);
    for (int i = 0; i < 32; i++) le[i] = be[31 - i];
}

static void test_cmac(void) {
    const char *k = "2b7e151628aed2a6abf7158809cf4f3c";
    const char *m1 = "";
    const char *m2 = "6bc1bee22e409f96e93d7e117393172a";
    const char *m3 = "6bc1bee22e409f96e93d7e117393172a"
                     "ae2d8a571e03ac9c9eb76fac45af8e51"
                     "30c81c46a35ce411";
    const char *m4 = "6bc1bee22e409f96e93d7e117393172a"
                     "ae2d8a571e03ac9c9eb76fac45af8e51"
                     "30c81c46a35ce411e5fbc1191a0a52ef"
                     "f69f2445df4f9b17ad2b417be66c3710";
    const char *t1 = "bb1d6929e95937287fa37d129b756746";
    const char *t2 = "070a16b46b4d4144f79bdd9dd04a287c";
    const char *t3 = "dfa66747de9ae63030ca32611497c827";
    const char *t4 = "51f0bebf7e3b9d92fc49741779363cfe";

    uint8_t key[16], msg[64], expect[16], got[16];

    hex_to_bytes(k, key, 16u);

    hex_to_bytes(m1, msg, 0u);
    hex_to_bytes(t1, expect, 16u);
    ble_smp_aes_cmac(key, msg, 0u, got);
    assert(memcmp(got, expect, 16u) == 0);

    hex_to_bytes(m2, msg, 16u);
    hex_to_bytes(t2, expect, 16u);
    ble_smp_aes_cmac(key, msg, 16u, got);
    assert(memcmp(got, expect, 16u) == 0);

    hex_to_bytes(m3, msg, 40u);
    hex_to_bytes(t3, expect, 16u);
    ble_smp_aes_cmac(key, msg, 40u, got);
    assert(memcmp(got, expect, 16u) == 0);

    hex_to_bytes(m4, msg, 64u);
    hex_to_bytes(t4, expect, 16u);
    ble_smp_aes_cmac(key, msg, 64u, got);
    assert(memcmp(got, expect, 16u) == 0);

    printf("cmac: RFC 4493 (4 vetores) OK\n");
}

static void test_p256(void) {
    /* RFC 5903 8.1 — P-256 */
    const char *i_priv =
        "C88F01F510D9AC3F70A292DAA2316DE544E9AAB8AFE84049C62A9C57862D1433";
    const char *i_pub_x =
        "DAD0B65394221CF9B051E1FECA5787D098DFE637FC90B9EF945D0C3772581180";
    const char *i_pub_y =
        "5271A0461CDB8252D61F1C456FA3E59AB1F45B33ACCF5F58389E0577B8990BB3";
    const char *r_priv =
        "C6EF9C5D78AE012A011164ACB397CE2088685D8F06BF9BE0B283AB46476BEE53";
    const char *r_pub_x =
        "D12DFB5289C8D4F81208B70270398C342296970A0BCCB74C736FC7554494BF63";
    const char *r_pub_y =
        "56FBF3CA366CC23E8157854C13C58D6AAC23F046ADA30F8353E74F33039872AB";
    const char *sh_x =
        "D6840F6B42F6EDAFD13116E0E12565202FEF8E9ECE7DCE03812464D04B9442DE";

    uint8_t priv[32], gi[64], gr[64], pub[64], dh[32], expect[32];

    hex32_to_le(i_priv, priv);
    hex32_to_le(i_pub_x, gi);
    hex32_to_le(i_pub_y, gi + 32);
    hex32_to_le(r_pub_x, gr);
    hex32_to_le(r_pub_y, gr + 32);

    /* chave publica do initiator = i*G */
    ble_smp_sc_pub_from_priv(priv, pub);
    assert(memcmp(pub, gi, 64u) == 0);
    printf("p256: pub_from_priv(i) = RFC 5903 g^i OK\n");

    assert(ble_smp_sc_pub_valid(gi));
    assert(ble_smp_sc_pub_valid(gr));
    printf("p256: pontos validos OK\n");

    /* ECDH(i, g^r) = Kx */
    hex32_to_le(sh_x, expect);
    assert(ble_smp_sc_ecdh(priv, gr, dh));
    assert(memcmp(dh, expect, 32u) == 0);
    printf("p256: ecdh(i, g^r) = RFC 5903 girx OK\n");

    /* ECDH(r, g^i) = Kx (simetria) */
    hex32_to_le(r_priv, priv);
    assert(ble_smp_sc_ecdh(priv, gi, dh));
    assert(memcmp(dh, expect, 32u) == 0);
    printf("p256: ecdh(r, g^i) = girx (simetria) OK\n");

    /* ponto fora da curva rejeitado */
    uint8_t bad[64];
    memcpy(bad, gi, 64u);
    bad[0] ^= 0x01u;
    assert(!ble_smp_sc_pub_valid(bad));
    printf("p256: ponto invalido rejeitado OK\n");
}

int main(void) {
    test_cmac();
    test_p256();
    printf("\nTODOS OS TESTES PASSARAM\n");
    return 0;
}
