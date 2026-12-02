#ifndef XBOX360_BT_BLE_HOGP_H
#define XBOX360_BT_BLE_HOGP_H

#include "../hid/xbox_bt.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define L2CAP_CID_ATT               0x0004u

/* ATT Opcodes */
#define ATT_OP_ERROR_RSP            0x01u
#define ATT_OP_EXCHANGE_MTU_REQ     0x02u
#define ATT_OP_EXCHANGE_MTU_RSP     0x03u
#define ATT_OP_FIND_INFO_REQ        0x04u
#define ATT_OP_FIND_INFO_RSP        0x05u
#define ATT_OP_READ_BY_TYPE_REQ     0x08u
#define ATT_OP_READ_BY_TYPE_RSP     0x09u
#define ATT_OP_READ_REQ             0x0Au
#define ATT_OP_READ_RSP             0x0Bu
#define ATT_OP_READ_BY_GROUP_REQ    0x10u
#define ATT_OP_READ_BY_GROUP_RSP    0x11u
#define ATT_OP_WRITE_REQ            0x12u
#define ATT_OP_WRITE_RSP            0x13u
#define ATT_OP_HANDLE_VALUE_NTF     0x1Bu
#define ATT_OP_WRITE_CMD            0x52u

/* GATT UUIDs */
#define GATT_UUID_PRIMARY_SERVICE   0x2800u
#define GATT_UUID_CHARACTERISTIC    0x2803u
#define GATT_UUID_CCCD              0x2902u
#define GATT_UUID_REPORT_REF        0x2908u
#define GATT_UUID_HID_SERVICE       0x1812u
#define GATT_UUID_HID_REPORT        0x2A4Du

#define BLE_HOGP_MAX_REPORTS        8u

typedef enum {
    BLE_HOGP_IDLE = 0,
    BLE_HOGP_FIND_HID_SVC,
    BLE_HOGP_FIND_CHARS,
    BLE_HOGP_FIND_DESCS,
    BLE_HOGP_READ_REPORT_REF,
    BLE_HOGP_ENABLE_CCCD,
    BLE_HOGP_READY,
    BLE_HOGP_ERROR
} ble_hogp_state_t;

typedef struct {
    uint16_t val_handle;
    uint16_t end_handle;
    uint16_t cccd_handle;
    uint16_t ref_handle;
    uint8_t  props;
    uint8_t  report_id;
    uint8_t  report_type; /* 1 = Input, 2 = Output, 3 = Feature */
} ble_hogp_report_t;

typedef int (*ble_hogp_send_att_fn)(void *ctx, uint16_t acl_handle,
                                    const uint8_t *att_pdu, uint16_t len);
typedef void (*ble_hogp_on_gamepad_fn)(void *ctx, const x360_gamepad_state_t *gp);

typedef struct {
    uint16_t               acl_handle;
    ble_hogp_state_t       state;
    uint16_t               hid_start_handle;
    uint16_t               hid_end_handle;
    ble_hogp_report_t      reports[BLE_HOGP_MAX_REPORTS];
    uint8_t                report_count;
    uint8_t                cursor;
    uint16_t               output_val_handle;
    ble_hogp_send_att_fn   send_att;
    ble_hogp_on_gamepad_fn on_gamepad;
    void                  *cb_ctx;
} ble_hogp_client_t;

void ble_hogp_init(ble_hogp_client_t *c, uint16_t acl_handle,
                   ble_hogp_send_att_fn send_att,
                   ble_hogp_on_gamepad_fn on_gamepad,
                   void *cb_ctx);

/* Inicia descoberta GATT do servico HID (0x1812) e assinatura de notificacoes. */
int ble_hogp_start(ble_hogp_client_t *c);

/* Alimenta um PDU ATT recebido no L2CAP CID 0x0004. */
void ble_hogp_on_att_pdu(ble_hogp_client_t *c, const uint8_t *pdu, size_t len);

/* Envia vibracao Xbox via ATT_WRITE_CMD na caracteristica de Output Report. */
int ble_hogp_send_rumble(ble_hogp_client_t *c, uint8_t small_motor, uint8_t large_motor);

#ifdef __cplusplus
}
#endif

#endif /* XBOX360_BT_BLE_HOGP_H */
