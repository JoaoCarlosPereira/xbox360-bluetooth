#include "../manager/bt_phase1.h"
#include "../manager/bt_i18n.h"
#include "../manager/console_mailbox.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_adp_02_no_ugreen(void)
{
    const bt_phase1_context_t ctx = {
        .event   = BT_PHASE1_EV_ADAPTER,
        .adapter = BT_PHASE1_ADAPTER_NONE,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_ADAPTER_NOT_FOUND);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "Adaptador Bluetooth não encontrado.") == 0);
    printf("[PASS] ADP-02 sem Bluetooth\n");
}

static void test_adp_03_wrong_adapter(void)
{
    const bt_phase1_context_t ctx = {
        .event   = BT_PHASE1_EV_ADAPTER,
        .adapter = BT_PHASE1_ADAPTER_WRONG,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_ADAPTER_WRONG);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id),
                 "Adaptador Bluetooth incompatível.") == 0);
    printf("[PASS] ADP-03 adaptador incompativel\n");
}

static void test_adp_04_fw_missing(void)
{
    const bt_phase1_context_t ctx = {
        .event   = BT_PHASE1_EV_ADAPTER,
        .adapter = BT_PHASE1_ADAPTER_FW_MISSING,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_ADAPTER_FW_MISSING);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id),
                 "Firmware do adaptador ausente no USB.") == 0);
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_ADAPTER_FW_MISSING));
    printf("[PASS] ADP-04 firmware ausente no USB\n");
}

static void test_sta_01_adapter_state_phrases(void)
{
    const bt_phase1_context_t ready_ctx = {
        .event   = BT_PHASE1_EV_ADAPTER,
        .adapter = BT_PHASE1_ADAPTER_READY,
    };
    bt_phase1_decision_t ready = bt_phase1_decide(&ready_ctx);
    assert(ready.phrase_id == BT_PHRASE_ADAPTER_READY);
    assert(strcmp(bt_phase1_phrase_text(ready.phrase_id), "Adaptador Bluetooth pronto") == 0);

    assert(strcmp(bt_phase1_phrase_text(BT_PHRASE_ADAPTER_NOT_FOUND),
                 "Adaptador Bluetooth não encontrado.") == 0);
    assert(strcmp(bt_phase1_phrase_text(BT_PHRASE_ADAPTER_DISCONNECTED),
                 "Adaptador Bluetooth desconectado.") == 0);

    assert(bt_phase1_is_adapter_state_phrase(BT_PHRASE_ADAPTER_READY));
    assert(bt_phase1_is_adapter_state_phrase(BT_PHRASE_ADAPTER_NOT_FOUND));
    assert(bt_phase1_is_adapter_state_phrase(BT_PHRASE_ADAPTER_DISCONNECTED));
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_ADAPTER_WRONG));
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_DS4_ALREADY_PAIRED));
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_DS4_PAIR_FAILED));
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_DS4_DISCONNECTED));
    assert(!bt_phase1_is_adapter_state_phrase(BT_PHRASE_NONE));
    printf("[PASS] STA-01 frases de estado do adaptador\n");
}

static void test_par_01_official_player2(void)
{
    const bt_phase1_context_t ctx = {
        .event                  = BT_PHASE1_EV_PAIR_ATTEMPT,
        .official_on_player1    = true,
        .ds4_paired             = false,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.accept_pair);
    assert(d.player == 2u);
    assert(d.phrase_id == BT_PHRASE_DS4_PAIRED_PLAYER2);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "DualShock 4 pareado no Jogador 2") == 0);
    printf("[PASS] PAR-01 oficial no Jogador 1\n");
}

static void test_par_02_no_official_player1(void)
{
    const bt_phase1_context_t ctx = {
        .event                  = BT_PHASE1_EV_PAIR_ATTEMPT,
        .official_on_player1    = false,
        .ds4_paired             = false,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.accept_pair);
    assert(d.player == 1u);
    assert(d.phrase_id == BT_PHRASE_DS4_PAIRED_PLAYER1);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "DualShock 4 pareado no Jogador 1") == 0);
    printf("[PASS] PAR-02 sem oficial\n");
}

static void test_par_03_second_ds4_phrase(void)
{
    const uint8_t stored[6] = { 0xAA, 0x22, 0x33, 0x44, 0x55, 0xFF };
    const uint8_t other[6]  = { 0xBB, 0x22, 0x33, 0x44, 0x55, 0xEE };
    const bt_phase1_context_t ctx = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = stored,
        .candidate_bd_addr  = other,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_DS4_ALREADY_PAIRED);
    assert(d.player == 0u);
    assert(!d.accept_pair);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "Já existe um DualShock 4 pareado.") == 0);
    printf("[PASS] PAR-03 segundo DualShock 4\n");
}

static void test_par_04_second_ds4_no_slot(void)
{
    const uint8_t stored[6] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06 };
    const uint8_t other[6]  = { 0x10, 0x20, 0x30, 0x40, 0x50, 0x60 };
    const bt_phase1_context_t ctx = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = stored,
        .candidate_bd_addr  = other,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.player == 0u);
    assert(!d.accept_pair);
    printf("[PASS] PAR-04 recusa segundo DS4\n");
}

static void test_par_06_pair_timeout(void)
{
    const bt_phase1_context_t before = {
        .event            = BT_PHASE1_EV_PAIR_TICK,
        .pair_elapsed_sec = 59u,
    };
    bt_phase1_decision_t d59 = bt_phase1_decide(&before);
    assert(d59.phrase_id == BT_PHRASE_NONE);
    assert(!d59.accept_pair);
    assert(d59.player == 0u);

    const bt_phase1_context_t at60 = {
        .event            = BT_PHASE1_EV_PAIR_TICK,
        .pair_elapsed_sec = 60u,
    };
    bt_phase1_decision_t d60 = bt_phase1_decide(&at60);
    assert(d60.phrase_id == BT_PHRASE_DS4_PAIR_FAILED);
    assert(!d60.accept_pair);
    assert(d60.player == 0u);
    assert(strcmp(bt_phase1_phrase_text(d60.phrase_id), "Falha ao parear o DualShock 4.") == 0);

    const bt_phase1_context_t after = {
        .event            = BT_PHASE1_EV_PAIR_TICK,
        .pair_elapsed_sec = 61u,
    };
    bt_phase1_decision_t d61 = bt_phase1_decide(&after);
    assert(d61.phrase_id == BT_PHRASE_DS4_PAIR_FAILED);
    assert(!d61.accept_pair);
    assert(d61.player == 0u);
    assert(strcmp(bt_phase1_phrase_text(d61.phrase_id), "Falha ao parear o DualShock 4.") == 0);
    printf("[PASS] PAR-06 timeout 60 segundos\n");
}

static void test_lim_01_rejects_second_address(void)
{
    const uint8_t stored[6] = { 0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x01 };
    const uint8_t other[6]  = { 0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x02 };
    const bt_phase1_context_t ctx = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = stored,
        .candidate_bd_addr  = other,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(!d.accept_pair);
    assert(d.player == 0u);
    assert(d.phrase_id == BT_PHRASE_DS4_ALREADY_PAIRED);

    const bt_phase1_context_t null_candidate = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = stored,
        .candidate_bd_addr  = NULL,
    };
    bt_phase1_decision_t d_null = bt_phase1_decide(&null_candidate);
    assert(!d_null.accept_pair);
    assert(d_null.player == 0u);
    assert(d_null.phrase_id == BT_PHRASE_DS4_ALREADY_PAIRED);

    const bt_phase1_context_t same_addr = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = stored,
        .candidate_bd_addr  = stored,
    };
    bt_phase1_decision_t d_same = bt_phase1_decide(&same_addr);
    assert(d_same.phrase_id != BT_PHRASE_DS4_ALREADY_PAIRED);
    assert(d_same.phrase_id == BT_PHRASE_NONE);
    assert(d_same.player == 0u);
    assert(!d_same.accept_pair);

    const uint8_t candidate_only[6] = { 0xCA, 0xFE, 0xBA, 0xBE, 0x00, 0x02 };
    const bt_phase1_context_t null_stored = {
        .event              = BT_PHASE1_EV_PAIR_ATTEMPT,
        .ds4_paired         = true,
        .stored_bd_addr     = NULL,
        .candidate_bd_addr  = candidate_only,
    };
    bt_phase1_decision_t d_null_stored = bt_phase1_decide(&null_stored);
    assert(d_null_stored.phrase_id == BT_PHRASE_DS4_ALREADY_PAIRED);
    assert(strcmp(bt_phase1_phrase_text(d_null_stored.phrase_id),
                 "Já existe um DualShock 4 pareado.") == 0);
    assert(d_null_stored.player == 0u);
    assert(!d_null_stored.accept_pair);
    printf("[PASS] LIM-01 um único endereço DS4\n");
}

static void test_est_01_unpaired_game_input(void)
{
    const bt_phase1_context_t pair_ctx = {
        .event               = BT_PHASE1_EV_PAIR_ATTEMPT,
        .official_on_player1 = true,
        .ds4_paired          = false,
    };
    bt_phase1_decision_t would_pair = bt_phase1_decide(&pair_ctx);
    assert(would_pair.accept_pair);

    const bt_phase1_context_t game_ctx = {
        .event               = BT_PHASE1_EV_GAME_INPUT,
        .official_on_player1 = true,
        .ds4_paired          = false,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&game_ctx);
    assert(!d.accept_pair);
    assert(d.player == 0u);
    assert(d.phrase_id == BT_PHRASE_NONE);

    const bt_phase1_context_t paired_game = {
        .event      = BT_PHASE1_EV_GAME_INPUT,
        .ds4_paired = true,
    };
    bt_phase1_decision_t d_paired = bt_phase1_decide(&paired_game);
    assert(d_paired.phrase_id == BT_PHRASE_NONE);
    assert(d_paired.phrase_id != BT_PHRASE_DS4_PAIR_FAILED);
    assert(d_paired.phrase_id != BT_PHRASE_DS4_ALREADY_PAIRED);
    assert(d_paired.player == 0u);
    printf("[PASS] EST-01 entrada sem pareamento\n");
}

static void test_err_01_adapter_removed(void)
{
    const bt_phase1_context_t ctx = {
        .event   = BT_PHASE1_EV_ADAPTER,
        .adapter = BT_PHASE1_ADAPTER_REMOVED,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_ADAPTER_DISCONNECTED);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "Adaptador Bluetooth desconectado.") == 0);
    printf("[PASS] ERR-01 Bluetooth desconectado\n");
}

static void test_err_03_ds4_disconnect(void)
{
    const bt_phase1_context_t ctx = {
        .event = BT_PHASE1_EV_DS4_DISCONNECT,
    };
    bt_phase1_decision_t d = bt_phase1_decide(&ctx);
    assert(d.phrase_id == BT_PHRASE_DS4_DISCONNECTED);
    assert(d.player == 0u);
    assert(!d.accept_pair);
    assert(strcmp(bt_phase1_phrase_text(d.phrase_id), "DualShock 4 desconectado.") == 0);
    printf("[PASS] ERR-03 DS4 desconectado\n");
}

static void test_phrase_bounds_and_null_decide(void)
{
    assert(bt_phase1_phrase_text(BT_PHRASE_NONE) == NULL);
    assert(strcmp(bt_phase1_phrase_text(BT_PHRASE_DS4_PAIRED_PLAYER3),
                  "DualShock 4 pareado no Jogador 3") == 0);
    assert(strcmp(bt_phase1_phrase_text(BT_PHRASE_DS4_PAIRED_PLAYER4),
                  "DualShock 4 pareado no Jogador 4") == 0);
    assert(strcmp(bt_phase1_phrase_text(BT_PHRASE_ADAPTER_FW_MISSING),
                  "Firmware do adaptador ausente no USB.") == 0);
    assert(bt_phase1_phrase_text((uint32_t)BT_PHRASE_ADAPTER_FW_MISSING + 1u) == NULL);
    assert(bt_phase1_phrase_text(0xFFFFFFFFu) == NULL);

    bt_phase1_decision_t d = bt_phase1_decide(NULL);
    assert(d.phrase_id == BT_PHRASE_NONE);
    assert(d.player == 0u);
    assert(!d.accept_pair);
    printf("[PASS] limites de phrase_id e decide(NULL)\n");
}

/* Ida e volta em memoria do registro de resposta (mesmo layout gravado em Mass0). */
static bt_console_reply_t reply_round_trip(const bt_console_reply_t *in)
{
    uint8_t wire[sizeof(bt_console_reply_t)];
    bt_console_reply_t out;
    memcpy(wire, in, sizeof wire);
    memcpy(&out, wire, sizeof out);
    return out;
}

static void test_sta_01_mailbox_ready_phrase(void)
{
    const bt_console_reply_t in = {
        .magic = BT_IPC_MAGIC, .version = BT_IPC_VERSION, .token = 1u,
        .phrase_id = BT_PHRASE_ADAPTER_READY, .player = 0u, .pair_active = 0u,
    };
    const bt_console_reply_t out = reply_round_trip(&in);
    assert(out.phrase_id == BT_PHRASE_ADAPTER_READY);
    assert(out.player == 0u);
    assert(!out.pair_active);
    assert(bt_phase1_phrase_text(out.phrase_id) != NULL);
    printf("[PASS] STA-01 mailbox pronto, jogador 0, sem pareamento\n");
}

static void test_sta_01_mailbox_disconnected_player2(void)
{
    const bt_console_reply_t in = {
        .magic = BT_IPC_MAGIC, .version = BT_IPC_VERSION, .token = 2u,
        .phrase_id = BT_PHRASE_ADAPTER_DISCONNECTED, .player = 2u, .pair_active = 1u,
    };
    const bt_console_reply_t out = reply_round_trip(&in);
    assert(out.phrase_id == BT_PHRASE_ADAPTER_DISCONNECTED);
    assert(out.player == 2u);
    assert(out.pair_active);
    printf("[PASS] STA-01 mailbox desconectado, jogador 2, pareamento ativo\n");
}

static void test_sta_01_mailbox_keeps_usb_and_stage(void)
{
    const bt_console_reply_t in = {
        .magic = BT_IPC_MAGIC, .version = BT_IPC_VERSION, .token = 3u,
        .usb_status = -5, .adapter_stage = 3u,
        .phrase_id = BT_PHRASE_ADAPTER_NOT_FOUND, .player = 1u, .pair_active = 0u,
    };
    const bt_console_reply_t out = reply_round_trip(&in);
    assert(out.usb_status == -5);
    assert(out.adapter_stage == 3u);
    assert(out.magic == BT_IPC_MAGIC && out.version == BT_IPC_VERSION && out.token == 3u);
    /* phrase_id desconhecido nao vira texto novo: so a tabela da tarefa 01 resolve ids. */
    bt_console_reply_t unknown = in;
    unknown.phrase_id = 0xFFFFu;
    assert(bt_phase1_phrase_text(reply_round_trip(&unknown).phrase_id) == NULL);
    printf("[PASS] STA-01 mailbox preserva usb_status e adapter_stage\n");
}

static bool is_valid_latin1_utf8(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0x80u) {
            p++;
        } else if ((*p == 0xC2u || *p == 0xC3u) && (p[1] & 0xC0u) == 0x80u) {
            p += 2;
        } else {
            return false;
        }
    }
    return true;
}

static void test_i18n_all_languages(void)
{
    assert(bt_i18n_from_xbox_language(1u) == BT_LANG_EN);
    assert(bt_i18n_from_xbox_language(3u) == BT_LANG_DE);
    assert(bt_i18n_from_xbox_language(4u) == BT_LANG_FR);
    assert(bt_i18n_from_xbox_language(5u) == BT_LANG_ES);
    assert(bt_i18n_from_xbox_language(6u) == BT_LANG_IT);
    assert(bt_i18n_from_xbox_language(9u) == BT_LANG_PT);
    assert(bt_i18n_from_xbox_language(2u) == BT_LANG_EN); /* Japanese -> English fallback */

    bt_lang_t parsed = BT_LANG_EN;
    assert(bt_i18n_from_locale_str("pt-BR", &parsed) && parsed == BT_LANG_PT);
    assert(bt_i18n_from_locale_str("English", &parsed) && parsed == BT_LANG_EN);
    assert(bt_i18n_from_locale_str("es-ES.xzp", &parsed) && parsed == BT_LANG_ES);
    assert(bt_i18n_from_locale_str("Français", &parsed) && parsed == BT_LANG_FR);
    assert(bt_i18n_from_locale_str("Deutsch", &parsed) && parsed == BT_LANG_DE);
    assert(bt_i18n_from_locale_str("Italiano", &parsed) && parsed == BT_LANG_IT);

    for (unsigned lang = 0; lang < (unsigned)BT_LANG_COUNT; lang++) {
        bt_i18n_set((bt_lang_t)lang);
        assert(bt_i18n_get() == (bt_lang_t)lang);
        assert(bt_phase1_phrase_text(BT_PHRASE_NONE) == NULL);
        for (uint32_t pid = BT_PHRASE_ADAPTER_READY; pid <= BT_PHRASE_ADAPTER_FW_MISSING; pid++) {
            const char *p = bt_phase1_phrase_text(pid);
            assert(p != NULL && p[0] != '\0');
            assert(strlen(p) < 64u);
            assert(is_valid_latin1_utf8(p));
        }
        for (unsigned sid = 0; sid < (unsigned)BT_STR_COUNT; sid++) {
            const char *s = bt_i18n_str((bt_str_id_t)sid);
            assert(s != NULL && s[0] != '\0');
            assert(is_valid_latin1_utf8(s));
            if (sid >= (unsigned)BT_STR_STATUS_LIMIT_2_ACTIVE)
                assert(strlen(s) < 64u);
        }
        assert(bt_i18n_is_warning_status(bt_i18n_str(BT_STR_STATUS_LIMIT_2_ACTIVE)));
        assert(bt_i18n_is_warning_status(bt_i18n_str(BT_STR_STATUS_BT_INIT_FAILED)));
        assert(bt_i18n_is_warning_status(bt_phase1_phrase_text(BT_PHRASE_ADAPTER_DISCONNECTED)));
        assert(bt_i18n_is_warning_status(bt_phase1_phrase_text(BT_PHRASE_ADAPTER_FW_MISSING)));
    }
    bt_i18n_set(BT_LANG_PT);
    printf("[PASS] i18n 6 idiomas (PT/EN/ES/FR/DE/IT), Latin-1 e limite 64B\n");
}

int main(void)
{
    test_adp_02_no_ugreen();
    test_adp_03_wrong_adapter();
    test_adp_04_fw_missing();
    test_sta_01_adapter_state_phrases();
    test_par_01_official_player2();
    test_par_02_no_official_player1();
    test_par_03_second_ds4_phrase();
    test_par_04_second_ds4_no_slot();
    test_par_06_pair_timeout();
    test_lim_01_rejects_second_address();
    test_est_01_unpaired_game_input();
    test_err_01_adapter_removed();
    test_err_03_ds4_disconnect();
    test_phrase_bounds_and_null_decide();
    test_sta_01_mailbox_ready_phrase();
    test_sta_01_mailbox_disconnected_player2();
    test_sta_01_mailbox_keeps_usb_and_stage();
    test_i18n_all_languages();
    return 0;
}