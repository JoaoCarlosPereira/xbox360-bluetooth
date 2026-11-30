#ifndef XBOX360_BT_BLE_SMP_H
#define XBOX360_BT_BLE_SMP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define L2CAP_CID_SMP               0x0006u

#define SMP_CMD_PAIRING_REQ         0x01u
#define SMP_CMD_PAIRING_RSP         0x02u
#define SMP_CMD_PAIRING_CONFIRM     0x03u
#define SMP_CMD_PAIRING_RANDOM      0x04u
#define SMP_CMD_PAIRING_FAILED      0x05u
#define SMP_CMD_ENC_INFO            0x06u
#define SMP_CMD_MASTER_ID           0x07u

typedef enum {
    BLE_SMP_IDLE = 0,
    BLE_SMP_WAIT_PAIRING_RSP,
    BLE_SMP_WAIT_CONFIRM,
    BLE_SMP_WAIT_RANDOM,
    BLE_SMP_WAIT_ENCRYPT,
    BLE_SMP_WAIT_KEYS,
    BLE_SMP_BONDED,
    BLE_SMP_FAILED
} ble_smp_state_t;

typedef int (*ble_smp_send_pdu_fn)(void *ctx, uint16_t acl_handle,
                                   const uint8_t *smp_pdu, uint16_t len);
typedef int (*ble_smp_start_enc_fn)(void *ctx, uint16_t acl_handle,
                                    const uint8_t rand8[8], uint16_t ediv,
                                    const uint8_t key16[16]);

typedef struct {
    uint16_t             acl_handle;
    ble_smp_state_t      state;
    uint8_t              iat;
    uint8_t              ia[6];
    uint8_t              rat;
    uint8_t              ra[6];
    uint8_t              preq[7];
    uint8_t              pres[7];
    uint8_t              mrand[16]; /* little-endian wire order */
    uint8_t              sconfirm[16];
    uint8_t              srand[16];
    uint8_t              stk[16];
    uint8_t              ltk[16];
    uint8_t              rand8[8];
    uint16_t             ediv;
    bool                 has_ltk;
    bool                 has_master_id;
    uint8_t              fail_reason;
    ble_smp_send_pdu_fn  send_pdu;
    ble_smp_start_enc_fn start_enc;
    void                *cb_ctx;
} ble_smp_session_t;

/* Primitivas criptograficas BLE SMP (entradas/saidas em little-endian de fio). */
void ble_smp_aes128_ecb(const uint8_t key_be[16], const uint8_t in_be[16], uint8_t out_be[16]);
void ble_smp_c1(const uint8_t k_le[16], const uint8_t r_le[16],
                const uint8_t preq_le[7], const uint8_t pres_le[7],
                uint8_t iat, const uint8_t ia_le[6],
                uint8_t rat, const uint8_t ra_le[6],
                uint8_t out_le[16]);
void ble_smp_s1(const uint8_t k_le[16], const uint8_t r1_le[16],
                const uint8_t r2_le[16], uint8_t out_le[16]);

void ble_smp_init(ble_smp_session_t *s, uint16_t acl_handle,
                  uint8_t iat, const uint8_t ia[6],
                  uint8_t rat, const uint8_t ra[6],
                  const uint8_t mrand[16],
                  ble_smp_send_pdu_fn send_pdu,
                  ble_smp_start_enc_fn start_enc,
                  void *cb_ctx);

/* Inicia pareamento BLE Legacy Just Works (envia Pairing Request). */
int ble_smp_start_pairing(ble_smp_session_t *s);

/* Alimenta um PDU SMP recebido no L2CAP CID 0x0006. */
void ble_smp_on_pdu(ble_smp_session_t *s, const uint8_t *pdu, size_t len);

/* Notifica que HCI Encryption Change teve sucesso no link LE. */
void ble_smp_on_encrypted(ble_smp_session_t *s);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_BLE_SMP_H */
