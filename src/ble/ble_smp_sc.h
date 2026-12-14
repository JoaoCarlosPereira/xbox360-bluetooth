#ifndef XBOX360_BT_BLE_SMP_SC_H
#define XBOX360_BT_BLE_SMP_SC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * LE Secure Connections — primitivas criptograficas (Bluetooth Core
 * Vol 3 Part H 2.2.6 / 2.2.7). Sem FPU, sem alocacao dinamica, sem
 * dependencia externa: roda no plugin PowerPC e nos testes do host.
 *
 * Convencao de bytes: entradas/saidas em little-endian de fio (a mesma
 * dos PDUs SMP), exceto onde anotado. Curva P-256 (secp256r1).
 */

/* ---- Curva P-256 ---- */

/* Valida um ponto publico (64 bytes: X || Y, little-endian). */
bool ble_smp_sc_pub_valid(const uint8_t pub[64]);

/* Chave publica a partir da privada (ambas 32 bytes little-endian). */
void ble_smp_sc_pub_from_priv(const uint8_t priv[32], uint8_t pub[64]);

/* ECDH: dhkey = priv * peer_pub (X). Retorna false se o ponto for invalido. */
bool ble_smp_sc_ecdh(const uint8_t priv[32], const uint8_t peer_pub[64],
                     uint8_t dhkey[32]);

/* ---- AES-CMAC (RFC 4493) ---- */

void ble_smp_aes_cmac(const uint8_t key[16], const uint8_t *msg, size_t len,
                      uint8_t mac[16]);

/* ---- Funcoes LE SC ---- */

/* f4(U, V, X, Z) = CMAC(0, U || V || Z). U/V = chaves publicas (64 B),
 * X = nonce (16 B), Z = 1 byte. */
void ble_smp_sc_f4(const uint8_t pk_u[64], const uint8_t pk_v[64],
                   const uint8_t nonce_x[16], uint8_t z, uint8_t out[16]);

/* f5(DHKey, N1, N2, A1, A2) -> MacKey (16 B) e LTK (16 B).
 * A1/A2 = endereco (6 B) || tipo de endereco (1 B). */
void ble_smp_sc_f5(const uint8_t dhkey[32], const uint8_t n1[16],
                   const uint8_t n2[16], const uint8_t a1[7],
                   const uint8_t a2[7], uint8_t mackey[16], uint8_t ltk[16]);

/* f6(MacKey, N1, N2, R, IOcap, A1, A2) -> 16 B (DHKey Check). */
void ble_smp_sc_f6(const uint8_t mackey[16], const uint8_t n1[16],
                   const uint8_t n2[16], const uint8_t r[16],
                   const uint8_t iocap[3], const uint8_t a1[7],
                   const uint8_t a2[7], uint8_t out[16]);

/* g2(PKx, PKx, Na, Nb) -> 32 bits menos significativos do CMAC. */
uint32_t ble_smp_sc_g2(const uint8_t pk_u[64], const uint8_t pk_v[64],
                       const uint8_t nonce_x[16], const uint8_t nonce_y[16]);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_BLE_SMP_SC_H */
