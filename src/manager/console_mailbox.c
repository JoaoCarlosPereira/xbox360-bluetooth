#include "console_mailbox.h"
#include <xsdk/kernel.h>

_Static_assert(sizeof(bt_console_request_t) == 32, "Request file layout");
_Static_assert(sizeof(bt_console_reply_t) == 32, "Reply file layout");

#define REQUEST_FILE "\\Device\\Mass0\\bt360_request.bin"
#define REPLY_FILE "\\Device\\Mass0\\bt360_reply.bin"
/* Sem pendrive (RGH que sobe do HD) o Mass0 nao responde; o HD interno e o
 * mesmo volume do bt360_trace.log. Mass0 continua sendo a primeira escolha. */
#define REQUEST_FILE_HDD "\\Device\\Harddisk0\\Partition1\\bt360_request.bin"
#define REPLY_FILE_HDD "\\Device\\Harddisk0\\Partition1\\bt360_reply.bin"

static bool transfer_one(const char *path, uint16_t path_size, void *output,
                         const void *input, uint32_t size) {
    const ANSI_STRING name = { path_size - 1, path_size, path };
    const OBJECT_ATTRIBUTES attributes = { .name = &name };
    HANDLE file;
    IO_STATUS_BLOCK io = { 0 };
    NTSTATUS status = NtCreateFile(&file, SYNCHRONIZE | (input ? GENERIC_WRITE : GENERIC_READ),
                                   &attributes, &io, NULL, FILE_ATTRIBUTE_NORMAL, 0,
                                   input ? FILE_OPEN_IF : FILE_OPEN,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);
    if (!NT_SUCCESS(status)) return false;
    if (input) {
        /* Fixed-size records can be replaced without first truncating the file. */
        const uint64_t offset = 0;
        status = NtWriteFile(file, 0, NULL, NULL, &io, input, size, &offset);
    } else {
        status = NtReadFile(file, 0, NULL, NULL, &io, output, size, NULL);
    }
    bool complete = NT_SUCCESS(status) && io.information == size;
    return NT_SUCCESS(NtClose(file)) && complete;
}

/* Mass0 primeiro (comportamento atual com pendrive); HD interno quando o
 * Mass0 nao entrega a transferencia (ausente ou sem o arquivo). */
static bool transfer(const char *mass0, uint16_t mass0_size, const char *hdd, uint16_t hdd_size,
                     void *output, const void *input, uint32_t size) {
    return transfer_one(mass0, mass0_size, output, input, size) ||
           transfer_one(hdd, hdd_size, output, input, size);
}

bool bt_console_read_request(bt_console_request_t *request) {
    return transfer(REQUEST_FILE, sizeof REQUEST_FILE, REQUEST_FILE_HDD, sizeof REQUEST_FILE_HDD,
                    request, NULL, sizeof *request) &&
           request->magic == BT_IPC_MAGIC && request->version == BT_IPC_VERSION &&
           request->token != 0 && request->command <= BT_IPC_CMD_SET_PLAYER;
}

bool bt_console_write_request(const bt_console_request_t *request) {
    return transfer(REQUEST_FILE, sizeof REQUEST_FILE, REQUEST_FILE_HDD, sizeof REQUEST_FILE_HDD,
                    NULL, request, sizeof *request);
}

bool bt_console_read_reply(bt_console_reply_t *reply) {
    return transfer(REPLY_FILE, sizeof REPLY_FILE, REPLY_FILE_HDD, sizeof REPLY_FILE_HDD, reply,
                    NULL, sizeof *reply) &&
           reply->magic == BT_IPC_MAGIC && reply->version == BT_IPC_VERSION;
}

bool bt_console_write_reply(const bt_console_reply_t *reply) {
    return transfer(REPLY_FILE, sizeof REPLY_FILE, REPLY_FILE_HDD, sizeof REPLY_FILE_HDD, NULL,
                    reply, sizeof *reply);
}

#define SCAN_FILE "\\Device\\Mass0\\bt360_scan.bin"
#define SCAN_FILE_HDD "\\Device\\Harddisk0\\Partition1\\bt360_scan.bin"

bool bt_scan_write_file(const uint8_t *bytes) {
    return bytes && transfer(SCAN_FILE, sizeof SCAN_FILE, SCAN_FILE_HDD, sizeof SCAN_FILE_HDD,
                             NULL, bytes, BT_SCAN_FILE_BYTES);
}

bool bt_scan_read_file(uint8_t *bytes) {
    return bytes && transfer(SCAN_FILE, sizeof SCAN_FILE, SCAN_FILE_HDD, sizeof SCAN_FILE_HDD,
                             bytes, NULL, BT_SCAN_FILE_BYTES);
}
