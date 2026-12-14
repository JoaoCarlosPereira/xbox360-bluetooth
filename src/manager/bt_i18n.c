#include "bt_i18n.h"
#include "bt_phase1.h"

#include <stddef.h>

static bt_lang_t g_lang = BT_LANG_PT;

static const char *const k_lang_codes[BT_LANG_COUNT] = {
    [BT_LANG_PT] = "pt",
    [BT_LANG_EN] = "en",
    [BT_LANG_ES] = "es",
    [BT_LANG_FR] = "fr",
    [BT_LANG_DE] = "de",
    [BT_LANG_IT] = "it",
};

static const char *const k_phrases[BT_LANG_COUNT][14] = {
    [BT_LANG_PT] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Adaptador Bluetooth pronto",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Adaptador Bluetooth não encontrado.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Adaptador Bluetooth incompatível.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Adaptador Bluetooth desconectado.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Controle pareado no Jogador 1",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Controle pareado no Jogador 2",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "Um controle já está pareado.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Falha ao parear o controle.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Controle desconectado.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Controle pareado no Jogador 3",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Controle pareado no Jogador 4",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Firmware do adaptador ausente no USB.",
        [BT_PHRASE_PAIRING]              = "Pareando...",
    },
    [BT_LANG_EN] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Bluetooth adapter ready",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Bluetooth adapter not found.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Incompatible Bluetooth adapter.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Bluetooth adapter disconnected.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Controller paired to Player 1",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Controller paired to Player 2",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "A controller is already paired.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Failed to pair controller.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Controller disconnected.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Controller paired to Player 3",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Controller paired to Player 4",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Adapter firmware missing on USB.",
        [BT_PHRASE_PAIRING]              = "Pairing...",
    },
    [BT_LANG_ES] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Adaptador Bluetooth listo",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Adaptador Bluetooth no encontrado.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Adaptador Bluetooth incompatible.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Adaptador Bluetooth desconectado.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Mando vinculado al Jugador 1",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Mando vinculado al Jugador 2",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "Ya hay un mando vinculado.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Error al vincular el mando.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Mando desconectado.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Mando vinculado al Jugador 3",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Mando vinculado al Jugador 4",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Falta firmware del adaptador en USB.",
        [BT_PHRASE_PAIRING]              = "Vinculando...",
    },
    [BT_LANG_FR] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Adaptateur Bluetooth prêt",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Adaptateur Bluetooth introuvable.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Adaptateur Bluetooth incompatible.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Adaptateur Bluetooth déconnecté.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Manette associée au Joueur 1",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Manette associée au Joueur 2",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "Une manette est déjà associée.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Échec de l'association manette.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Manette déconnectée.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Manette associée au Joueur 3",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Manette associée au Joueur 4",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Firmware adaptateur absent sur USB.",
        [BT_PHRASE_PAIRING]              = "Association...",
    },
    [BT_LANG_DE] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Bluetooth-Adapter bereit",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Bluetooth-Adapter nicht gefunden.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Inkompatibler Bluetooth-Adapter.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Bluetooth-Adapter getrennt.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Controller mit Spieler 1 gekoppelt",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Controller mit Spieler 2 gekoppelt",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "Ein Controller ist bereits gekoppelt.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Koppeln des Controllers fehlgeschlagen.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Controller getrennt.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Controller mit Spieler 3 gekoppelt",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Controller mit Spieler 4 gekoppelt",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Adapter-Firmware fehlt auf USB.",
        [BT_PHRASE_PAIRING]              = "Koppeln...",
    },
    [BT_LANG_IT] = {
        [BT_PHRASE_NONE]                 = NULL,
        [BT_PHRASE_ADAPTER_READY]        = "Adattatore Bluetooth pronto",
        [BT_PHRASE_ADAPTER_NOT_FOUND]    = "Adattatore Bluetooth non trovato.",
        [BT_PHRASE_ADAPTER_WRONG]        = "Adattatore Bluetooth incompatibile.",
        [BT_PHRASE_ADAPTER_DISCONNECTED] = "Adattatore Bluetooth disconnesso.",
        [BT_PHRASE_DS4_PAIRED_PLAYER1]   = "Controller associato a Giocatore 1",
        [BT_PHRASE_DS4_PAIRED_PLAYER2]   = "Controller associato a Giocatore 2",
        [BT_PHRASE_DS4_ALREADY_PAIRED]   = "Un controller è già associato.",
        [BT_PHRASE_DS4_PAIR_FAILED]      = "Associazione controller fallita.",
        [BT_PHRASE_DS4_DISCONNECTED]     = "Controller disconnesso.",
        [BT_PHRASE_DS4_PAIRED_PLAYER3]   = "Controller associato a Giocatore 3",
        [BT_PHRASE_DS4_PAIRED_PLAYER4]   = "Controller associato a Giocatore 4",
        [BT_PHRASE_ADAPTER_FW_MISSING]   = "Firmware adattatore assente su USB.",
        [BT_PHRASE_PAIRING]              = "Associazione...",
    },
};

#ifndef BT_I18N_PLUGIN_ONLY
static const char *const k_strings[BT_LANG_COUNT][BT_STR_COUNT] = {
    [BT_LANG_PT] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ACESSÓRIOS",
        [BT_STR_ADAPTER_READY_FMT]      = "Adaptador pronto  ·  %d/%u BT ativos",
        [BT_STR_ADAPTER_OFFLINE]        = "Adaptador offline",

        [BT_STR_HINT_BACK_TO_MENU]      = "B ou Esquerda volta ao menu",
        [BT_STR_HINT_ENTER_PANEL]       = "A ou Direita entra no painel",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Modo identificar: segure SHARE no DualShock 4",
        [BT_STR_HINT_FOUR_PAIRED]       = "Quatro controles pareados (limite da biblioteca)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Cancelar remapeamento",
        [BT_STR_ACT_OPEN]               = "Abrir",
        [BT_STR_ACT_PAIR]               = "Parear",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Trocar jogador",
        [BT_STR_ACT_CONNECT]            = "Conectar",
        [BT_STR_ACT_STOP_SCAN]          = "Parar busca",
        [BT_STR_ACT_SCAN]               = "Buscar",
        [BT_STR_ACT_DISCONNECT]         = "Desconectar",
        [BT_STR_ACT_FORGET]             = "Esquecer",
        [BT_STR_ACT_STOP]               = "Parar",
        [BT_STR_ACT_IDENTIFY]           = "Identificar",
        [BT_STR_ACT_BACK]               = "Voltar",
        [BT_STR_ACT_EXIT]               = "Sair",

        [BT_STR_NAV_CONTROLLERS]        = "Controles",
        [BT_STR_NAV_PAIRED]             = "Pareados",
        [BT_STR_NAV_SCAN]               = "Buscar",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Controle Oficial / Livre",
        [BT_STR_SLOT_FREE]              = "Slot livre",
        [BT_STR_DEV_CONTROLLER]         = "Controle",
        [BT_STR_DEV_KEYBOARD]           = "Teclado",
        [BT_STR_DEV_PHONE]              = "Telefone",
        [BT_STR_DEV_AUDIO]              = "Áudio",
        [BT_STR_DEV_COMPUTER]           = "Computador",
        [BT_STR_DEV_GENERIC_BT]         = "Dispositivo Bluetooth",
        [BT_STR_PLAYER_FMT]             = "Jogador %u",

        [BT_STR_BADGE_THIS_CTRL]        = "ESTE CONTROLE",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT CONECTADO",
        [BT_STR_BADGE_CONNECTING]       = "CONECTANDO",
        [BT_STR_BADGE_PAIRED]           = "PAREADO",
        [BT_STR_BADGE_NO_BT]            = "SEM BT",
        [BT_STR_BADGE_FREE]             = "LIVRE",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "JÁ PAREADO",

        [BT_STR_INSP_BT_CONNECTIONS]    = "CONEXÕES BLUETOOTH",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u ativos (máximo)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "JOGADOR %u SELECIONADO",
        [BT_STR_INSP_ST_CONNECTED]      = "Conectado via Bluetooth",
        [BT_STR_INSP_ST_CONNECTING]     = "Conectando via Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Pareado (desconectado)",
        [BT_STR_INSP_ST_NO_BT]          = "Sem controle Bluetooth",
        [BT_STR_INSP_LIBRARY_FMT]       = "Biblioteca: %d de 4 pareados",
        [BT_STR_INSP_LIMIT_L1]          = "Limite de 2 controles BT",
        [BT_STR_INSP_LIMIT_L2]          = "ativos. Desconecte um",
        [BT_STR_INSP_LIMIT_L3]          = "para conectar outro.",
        [BT_STR_INSP_TIP_L1]            = "Aperte A em um card para",
        [BT_STR_INSP_TIP_L2]            = "trocar o jogador, ou LB",
        [BT_STR_INSP_TIP_L3]            = "e segure SHARE no DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "BIBLIOTECA (%d DE 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Slot salvo: Jogador %u",
        [BT_STR_INSP_NO_PLAYER]         = "Sem jogador definido",
        [BT_STR_INSP_NONE_SAVED]        = "Nenhum controle salvo.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT já estão ativos.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Desconecte um em Controles",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "para ligar este controle.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "Você pode salvar até 4",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "controles e conectar",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "até 2 ao mesmo tempo.",
        [BT_STR_INSP_PAIR_MODE]         = "MODO PAREAMENTO",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. Segure CREATE + PS até",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Segure o botão Sync até",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. Segure SHARE + PS até",
        [BT_STR_INSP_PAIR_STEP1B]       = "   a luz piscar rápido.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Aperte Y para buscar.",
        [BT_STR_INSP_SCANNING]          = "Buscando dispositivos...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Busca parada",
        [BT_STR_INSP_SELECT_AND_A]      = "Selecione e aperte A.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "BIBLIOTECA",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "Seus controles",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Encontre",
        [BT_STR_EMPTY_TITLE_FIND2]      = "seu controle",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "Nenhum controle pareado ainda.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Procurando dispositivos próximos...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "Nenhum dispositivo encontrado.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Coloque o controle em modo de pareamento.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Abra Buscar e aperte Y para procurar.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "No DualShock 4, segure SHARE + PS.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Dispositivos pareados",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Dispositivos próximos",
        [BT_STR_LIST_NO_PLAYER]         = "Sem jogador",

        [BT_STR_REMAP_TITLE]            = "Remapeamento",
        [BT_STR_REMAP_PROMPT]           = "Pressione o botão do controle para a ação destacada.",
        [BT_STR_REMAP_WAITING]          = "Aguardando botão",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Limite de 2 controles BT ativos. Desconecte um primeiro.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin ativo. Aguardando o Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin ativo. Registro USB indisponível.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Procurando o DualShock 4. Segure SHARE + PS.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Busca em andamento.",
        [BT_STR_STATUS_NONE_FOUND]      = "Nenhum dispositivo encontrado.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Dois DualShock 4 conectados (2/2 BT ativos).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "DualShock 4 conectado (1/2 BT ativo).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "DualShock 4 conectando.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "DualShock 4 desconectado.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adaptador pronto.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Falha ao iniciar o Bluetooth. Consulte o log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth desconectado. Encerrando USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth detectado. Inicialização USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "Aguardando resposta do plugin pelo USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "Não foi possível gravar no pendrive do plugin.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Prévia no Xenia. Bluetooth indisponível.",
    },
    [BT_LANG_EN] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ACCESSORIES",
        [BT_STR_ADAPTER_READY_FMT]      = "Adapter ready  ·  %d/%u BT active",
        [BT_STR_ADAPTER_OFFLINE]        = "Adapter offline",

        [BT_STR_HINT_BACK_TO_MENU]      = "B or Left returns to menu",
        [BT_STR_HINT_ENTER_PANEL]       = "A or Right enters panel",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Identify mode: hold SHARE on controller",
        [BT_STR_HINT_FOUR_PAIRED]       = "Four controllers paired (library limit)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Cancel remapping",
        [BT_STR_ACT_OPEN]               = "Open",
        [BT_STR_ACT_PAIR]               = "Pair",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Switch player",
        [BT_STR_ACT_CONNECT]            = "Connect",
        [BT_STR_ACT_STOP_SCAN]          = "Stop scan",
        [BT_STR_ACT_SCAN]               = "Scan",
        [BT_STR_ACT_DISCONNECT]         = "Disconnect",
        [BT_STR_ACT_FORGET]             = "Forget",
        [BT_STR_ACT_STOP]               = "Stop",
        [BT_STR_ACT_IDENTIFY]           = "Identify",
        [BT_STR_ACT_BACK]               = "Back",
        [BT_STR_ACT_EXIT]               = "Exit",

        [BT_STR_NAV_CONTROLLERS]        = "Controllers",
        [BT_STR_NAV_PAIRED]             = "Paired",
        [BT_STR_NAV_SCAN]               = "Scan",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Official / Free",
        [BT_STR_SLOT_FREE]              = "Free slot",
        [BT_STR_DEV_CONTROLLER]         = "Controller",
        [BT_STR_DEV_KEYBOARD]           = "Keyboard",
        [BT_STR_DEV_PHONE]              = "Phone",
        [BT_STR_DEV_AUDIO]              = "Audio",
        [BT_STR_DEV_COMPUTER]           = "Computer",
        [BT_STR_DEV_GENERIC_BT]         = "Bluetooth Device",
        [BT_STR_PLAYER_FMT]             = "Player %u",

        [BT_STR_BADGE_THIS_CTRL]        = "THIS CONTROLLER",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT CONNECTED",
        [BT_STR_BADGE_CONNECTING]       = "CONNECTING",
        [BT_STR_BADGE_PAIRED]           = "PAIRED",
        [BT_STR_BADGE_NO_BT]            = "NO BT",
        [BT_STR_BADGE_FREE]             = "FREE",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "PAIRED",

        [BT_STR_INSP_BT_CONNECTIONS]    = "BLUETOOTH LINKS",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u active (max)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "PLAYER %u SELECTED",
        [BT_STR_INSP_ST_CONNECTED]      = "Connected via Bluetooth",
        [BT_STR_INSP_ST_CONNECTING]     = "Connecting via Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Paired (disconnected)",
        [BT_STR_INSP_ST_NO_BT]          = "No Bluetooth controller",
        [BT_STR_INSP_LIBRARY_FMT]       = "Library: %d of 4 paired",
        [BT_STR_INSP_LIMIT_L1]          = "Limit of 2 active BT",
        [BT_STR_INSP_LIMIT_L2]          = "controllers. Disconnect",
        [BT_STR_INSP_LIMIT_L3]          = "one to connect another.",
        [BT_STR_INSP_TIP_L1]            = "Press A on a card to",
        [BT_STR_INSP_TIP_L2]            = "switch player, or LB",
        [BT_STR_INSP_TIP_L3]            = "and hold SHARE on DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "LIBRARY (%d OF 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Saved slot: Player %u",
        [BT_STR_INSP_NO_PLAYER]         = "No player assigned",
        [BT_STR_INSP_NONE_SAVED]        = "No saved controllers.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT links are active.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Disconnect one in Slots",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "to connect this one.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "You can save up to 4",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "controllers and connect",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "up to 2 at the same time.",
        [BT_STR_INSP_PAIR_MODE]         = "PAIRING MODE",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. Hold CREATE + PS until",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Hold the Sync button until",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. Hold SHARE + PS until",
        [BT_STR_INSP_PAIR_STEP1B]       = "   the light blinks fast.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Press Y to scan.",
        [BT_STR_INSP_SCANNING]          = "Scanning for devices...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Scan stopped",
        [BT_STR_INSP_SELECT_AND_A]      = "Select and press A.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "LIBRARY",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "Your controllers",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Find your",
        [BT_STR_EMPTY_TITLE_FIND2]      = "controller",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "No paired controllers yet.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Searching for nearby devices...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "No devices found.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Put your controller into pairing mode.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Open Scan and press Y to search.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "On DualShock 4, hold SHARE + PS.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Paired devices",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Nearby devices",
        [BT_STR_LIST_NO_PLAYER]         = "No player",

        [BT_STR_REMAP_TITLE]            = "Button Remapping",
        [BT_STR_REMAP_PROMPT]           = "Press the controller button for the highlighted action.",
        [BT_STR_REMAP_WAITING]          = "Waiting for button",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Limit of 2 active BT controllers. Disconnect one first.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin active. Waiting for Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin active. USB registration unavailable.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Searching for controller. Hold pairing buttons.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Scan in progress.",
        [BT_STR_STATUS_NONE_FOUND]      = "No devices found.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Two controllers connected (2/2 BT active).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "Controller connected (1/2 BT active).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "Controller connecting.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "Controller disconnected.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adapter ready.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Failed to start Bluetooth. Check log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth disconnected. Closing USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth detected. Initializing USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "Waiting for plugin reply over USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "Could not write to plugin USB drive.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Xenia preview. Bluetooth unavailable.",
    },
    [BT_LANG_ES] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ACCESORIOS",
        [BT_STR_ADAPTER_READY_FMT]      = "Adaptador listo  ·  %d/%u BT activos",
        [BT_STR_ADAPTER_OFFLINE]        = "Adaptador desconectado",

        [BT_STR_HINT_BACK_TO_MENU]      = "B o Izquierda vuelve al menú",
        [BT_STR_HINT_ENTER_PANEL]       = "A o Derecha entra al panel",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Modo identificar: mantén SHARE en el mando",
        [BT_STR_HINT_FOUR_PAIRED]       = "Cuatro mandos vinculados (límite)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Cancelar remapeo",
        [BT_STR_ACT_OPEN]               = "Abrir",
        [BT_STR_ACT_PAIR]               = "Vincular",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Cambiar jugador",
        [BT_STR_ACT_CONNECT]            = "Conectar",
        [BT_STR_ACT_STOP_SCAN]          = "Parar búsqueda",
        [BT_STR_ACT_SCAN]               = "Buscar",
        [BT_STR_ACT_DISCONNECT]         = "Desconectar",
        [BT_STR_ACT_FORGET]             = "Olvidar",
        [BT_STR_ACT_STOP]               = "Parar",
        [BT_STR_ACT_IDENTIFY]           = "Identificar",
        [BT_STR_ACT_BACK]               = "Volver",
        [BT_STR_ACT_EXIT]               = "Salir",

        [BT_STR_NAV_CONTROLLERS]        = "Mandos",
        [BT_STR_NAV_PAIRED]             = "Vinculados",
        [BT_STR_NAV_SCAN]               = "Buscar",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Mando Oficial / Libre",
        [BT_STR_SLOT_FREE]              = "Ranura libre",
        [BT_STR_DEV_CONTROLLER]         = "Mando",
        [BT_STR_DEV_KEYBOARD]           = "Teclado",
        [BT_STR_DEV_PHONE]              = "Teléfono",
        [BT_STR_DEV_AUDIO]              = "Audio",
        [BT_STR_DEV_COMPUTER]           = "Ordenador",
        [BT_STR_DEV_GENERIC_BT]         = "Dispositivo Bluetooth",
        [BT_STR_PLAYER_FMT]             = "Jugador %u",

        [BT_STR_BADGE_THIS_CTRL]        = "ESTE MANDO",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT CONECTADO",
        [BT_STR_BADGE_CONNECTING]       = "CONECTANDO",
        [BT_STR_BADGE_PAIRED]           = "VINCULADO",
        [BT_STR_BADGE_NO_BT]            = "SIN BT",
        [BT_STR_BADGE_FREE]             = "LIBRE",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "VINCULADO",

        [BT_STR_INSP_BT_CONNECTIONS]    = "CONEXIONES BLUETOOTH",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u activos (máximo)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "JUGADOR %u SELECCIONADO",
        [BT_STR_INSP_ST_CONNECTED]      = "Conectado por Bluetooth",
        [BT_STR_INSP_ST_CONNECTING]     = "Conectando por Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Vinculado (desconectado)",
        [BT_STR_INSP_ST_NO_BT]          = "Sin mando Bluetooth",
        [BT_STR_INSP_LIBRARY_FMT]       = "Biblioteca: %d de 4",
        [BT_STR_INSP_LIMIT_L1]          = "Límite de 2 mandos BT",
        [BT_STR_INSP_LIMIT_L2]          = "activos. Desconecta uno",
        [BT_STR_INSP_LIMIT_L3]          = "para conectar otro.",
        [BT_STR_INSP_TIP_L1]            = "Pulsa A en una tarjeta",
        [BT_STR_INSP_TIP_L2]            = "para cambiar jugador, o",
        [BT_STR_INSP_TIP_L3]            = "LB y mantén SHARE en DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "BIBLIOTECA (%d DE 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Ranura: Jugador %u",
        [BT_STR_INSP_NO_PLAYER]         = "Sin jugador asignado",
        [BT_STR_INSP_NONE_SAVED]        = "Ningún mando guardado.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT ya están activos.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Desconecta uno en Mandos",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "para conectar este.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "Puedes guardar hasta 4",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "mandos y conectar hasta",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "2 al mismo tiempo.",
        [BT_STR_INSP_PAIR_MODE]         = "MODO VINCULACIÓN",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. Mantén CREATE + PS hasta",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Mantén el botón Sync hasta",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. Mantén SHARE + PS hasta",
        [BT_STR_INSP_PAIR_STEP1B]       = "   que parpadee rápido.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Pulsa Y para buscar.",
        [BT_STR_INSP_SCANNING]          = "Buscando dispositivos...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Búsqueda detenida",
        [BT_STR_INSP_SELECT_AND_A]      = "Selecciona y pulsa A.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "BIBLIOTECA",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "Tus mandos",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Encuentra",
        [BT_STR_EMPTY_TITLE_FIND2]      = "tu mando",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "Ningún mando vinculado aún.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Buscando dispositivos cercanos...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "Ningún dispositivo encontrado.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Pon el mando en modo vinculación.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Abre Buscar y pulsa Y para buscar.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "En DualShock 4, mantén SHARE + PS.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Dispositivos vinculados",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Dispositivos cercanos",
        [BT_STR_LIST_NO_PLAYER]         = "Sin jugador",

        [BT_STR_REMAP_TITLE]            = "Remapeo de botones",
        [BT_STR_REMAP_PROMPT]           = "Pulsa el botón del mando para la acción resaltada.",
        [BT_STR_REMAP_WAITING]          = "Esperando botón",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Límite de 2 mandos BT activos. Desconecta uno.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin activo. Esperando Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin activo. Registro USB no disponible.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Buscando mando. Mantén SHARE + PS.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Búsqueda en curso.",
        [BT_STR_STATUS_NONE_FOUND]      = "Ningún dispositivo encontrado.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Dos mandos conectados (2/2 BT activos).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "Mando conectado (1/2 BT activo).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "Mando conectando.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "Mando desconectado.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adaptador listo.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Error al iniciar Bluetooth. Revisa el log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth desconectado. Cerrando USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth detectado. Iniciando USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "Esperando respuesta del plugin por USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "No se pudo escribir en el USB del plugin.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Vista previa en Xenia. Sin Bluetooth.",
    },
    [BT_LANG_FR] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ACCESSOIRES",
        [BT_STR_ADAPTER_READY_FMT]      = "Adaptateur prêt  ·  %d/%u BT actifs",
        [BT_STR_ADAPTER_OFFLINE]        = "Adaptateur hors ligne",

        [BT_STR_HINT_BACK_TO_MENU]      = "B ou Gauche revient au menu",
        [BT_STR_HINT_ENTER_PANEL]       = "A ou Droite ouvre le panneau",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Mode identifier : maintenez SHARE",
        [BT_STR_HINT_FOUR_PAIRED]       = "Quatre manettes associées (limite)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Annuler le remappage",
        [BT_STR_ACT_OPEN]               = "Ouvrir",
        [BT_STR_ACT_PAIR]               = "Associer",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Changer joueur",
        [BT_STR_ACT_CONNECT]            = "Connecter",
        [BT_STR_ACT_STOP_SCAN]          = "Arrêter",
        [BT_STR_ACT_SCAN]               = "Rechercher",
        [BT_STR_ACT_DISCONNECT]         = "Déconnecter",
        [BT_STR_ACT_FORGET]             = "Oublier",
        [BT_STR_ACT_STOP]               = "Arrêter",
        [BT_STR_ACT_IDENTIFY]           = "Identifier",
        [BT_STR_ACT_BACK]               = "Retour",
        [BT_STR_ACT_EXIT]               = "Quitter",

        [BT_STR_NAV_CONTROLLERS]        = "Manettes",
        [BT_STR_NAV_PAIRED]             = "Associées",
        [BT_STR_NAV_SCAN]               = "Chercher",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Officielle / Libre",
        [BT_STR_SLOT_FREE]              = "Emplacement libre",
        [BT_STR_DEV_CONTROLLER]         = "Manette",
        [BT_STR_DEV_KEYBOARD]           = "Clavier",
        [BT_STR_DEV_PHONE]              = "Téléphone",
        [BT_STR_DEV_AUDIO]              = "Audio",
        [BT_STR_DEV_COMPUTER]           = "Ordinateur",
        [BT_STR_DEV_GENERIC_BT]         = "Appareil Bluetooth",
        [BT_STR_PLAYER_FMT]             = "Joueur %u",

        [BT_STR_BADGE_THIS_CTRL]        = "CETTE MANETTE",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT CONNECTÉ",
        [BT_STR_BADGE_CONNECTING]       = "CONNEXION",
        [BT_STR_BADGE_PAIRED]           = "ASSOCIÉE",
        [BT_STR_BADGE_NO_BT]            = "SANS BT",
        [BT_STR_BADGE_FREE]             = "LIBRE",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "ASSOCIÉE",

        [BT_STR_INSP_BT_CONNECTIONS]    = "LIENS BLUETOOTH",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u actifs (max)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "JOUEUR %u SÉLECTIONNÉ",
        [BT_STR_INSP_ST_CONNECTED]      = "Connecté en Bluetooth",
        [BT_STR_INSP_ST_CONNECTING]     = "Connexion en Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Associée (déconnectée)",
        [BT_STR_INSP_ST_NO_BT]          = "Aucune manette Bluetooth",
        [BT_STR_INSP_LIBRARY_FMT]       = "Bibliothèque : %d sur 4",
        [BT_STR_INSP_LIMIT_L1]          = "Limite de 2 manettes BT",
        [BT_STR_INSP_LIMIT_L2]          = "actives. Déconnectez-en",
        [BT_STR_INSP_LIMIT_L3]          = "une pour en connecter.",
        [BT_STR_INSP_TIP_L1]            = "Appuyez sur A sur une",
        [BT_STR_INSP_TIP_L2]            = "carte pour changer, ou",
        [BT_STR_INSP_TIP_L3]            = "LB + SHARE sur DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "BIBLIOTHÈQUE (%d SUR 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Place : Joueur %u",
        [BT_STR_INSP_NO_PLAYER]         = "Aucun joueur assigné",
        [BT_STR_INSP_NONE_SAVED]        = "Aucune manette sauvée.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT sont déjà actifs.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Déconnectez une manette",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "pour connecter celle-ci.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "Enregistrez jusqu'à 4",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "manettes et connectez-en",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "jusqu'à 2 en même temps.",
        [BT_STR_INSP_PAIR_MODE]         = "MODE ASSOCIATION",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. Maintenez CREATE + PS",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Maintenez le bouton Sync",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. Maintenez SHARE + PS",
        [BT_STR_INSP_PAIR_STEP1B]       = "   jusqu'au clignotement.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Appuyez sur Y.",
        [BT_STR_INSP_SCANNING]          = "Recherche en cours...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Recherche arrêtée",
        [BT_STR_INSP_SELECT_AND_A]      = "Sélectionnez et faites A.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "BIBLIOTHÈQUE",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "Vos manettes",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Trouvez",
        [BT_STR_EMPTY_TITLE_FIND2]      = "votre manette",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "Aucune manette associée.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Recherche d'appareils proches...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "Aucun appareil trouvé.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Mettez la manette en association.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Ouvrez Chercher puis appuyez sur Y.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "Sur DualShock 4, maintenez SHARE + PS.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Appareils associés",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Appareils proches",
        [BT_STR_LIST_NO_PLAYER]         = "Aucun joueur",

        [BT_STR_REMAP_TITLE]            = "Remappage des boutons",
        [BT_STR_REMAP_PROMPT]           = "Appuyez sur le bouton voulu pour l'action choisie.",
        [BT_STR_REMAP_WAITING]          = "En attente...",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Limite de 2 manettes BT actives. Déconnectez-en une.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin actif. En attente du Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin actif. USB indisponible.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Recherche manette. Maintenez SHARE + PS.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Recherche en cours.",
        [BT_STR_STATUS_NONE_FOUND]      = "Aucun appareil trouvé.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Deux manettes connectées (2/2 BT).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "Manette connectée (1/2 BT actif).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "Connexion de la manette.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "Manette déconnectée.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adaptateur prêt.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Échec démarrage Bluetooth. Voir le log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth déconnecté. Fermeture USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth détecté. Init USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "En attente de réponse du plugin USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "Impossible d'écrire sur la clé USB.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Aperçu Xenia. Bluetooth indisponible.",
    },
    [BT_LANG_DE] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ZUBEHÖR",
        [BT_STR_ADAPTER_READY_FMT]      = "Adapter bereit  ·  %d/%u BT aktiv",
        [BT_STR_ADAPTER_OFFLINE]        = "Adapter offline",

        [BT_STR_HINT_BACK_TO_MENU]      = "B oder Links zurück zum Menü",
        [BT_STR_HINT_ENTER_PANEL]       = "A oder Rechts öffnet Bereich",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Erkennen: SHARE am Controller halten",
        [BT_STR_HINT_FOUR_PAIRED]       = "Vier Controller gekoppelt (Limit)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Belegung abbrechen",
        [BT_STR_ACT_OPEN]               = "Öffnen",
        [BT_STR_ACT_PAIR]               = "Koppeln",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Spieler wechseln",
        [BT_STR_ACT_CONNECT]            = "Verbinden",
        [BT_STR_ACT_STOP_SCAN]          = "Suche stoppen",
        [BT_STR_ACT_SCAN]               = "Suchen",
        [BT_STR_ACT_DISCONNECT]         = "Trennen",
        [BT_STR_ACT_FORGET]             = "Entfernen",
        [BT_STR_ACT_STOP]               = "Stopp",
        [BT_STR_ACT_IDENTIFY]           = "Erkennen",
        [BT_STR_ACT_BACK]               = "Zurück",
        [BT_STR_ACT_EXIT]               = "Beenden",

        [BT_STR_NAV_CONTROLLERS]        = "Controller",
        [BT_STR_NAV_PAIRED]             = "Gekoppelt",
        [BT_STR_NAV_SCAN]               = "Suchen",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Offiziell / Frei",
        [BT_STR_SLOT_FREE]              = "Freier Platz",
        [BT_STR_DEV_CONTROLLER]         = "Controller",
        [BT_STR_DEV_KEYBOARD]           = "Tastatur",
        [BT_STR_DEV_PHONE]              = "Telefon",
        [BT_STR_DEV_AUDIO]              = "Audio",
        [BT_STR_DEV_COMPUTER]           = "Computer",
        [BT_STR_DEV_GENERIC_BT]         = "Bluetooth-Gerät",
        [BT_STR_PLAYER_FMT]             = "Spieler %u",

        [BT_STR_BADGE_THIS_CTRL]        = "DIESER CONTROLLER",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT VERBUNDEN",
        [BT_STR_BADGE_CONNECTING]       = "VERBINDEN",
        [BT_STR_BADGE_PAIRED]           = "GEKOPPELT",
        [BT_STR_BADGE_NO_BT]            = "KEIN BT",
        [BT_STR_BADGE_FREE]             = "FREI",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "GEKOPPELT",

        [BT_STR_INSP_BT_CONNECTIONS]    = "BLUETOOTH-LINKS",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u aktiv (Maximum)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "SPIELER %u GEWÄHLT",
        [BT_STR_INSP_ST_CONNECTED]      = "Per Bluetooth verbunden",
        [BT_STR_INSP_ST_CONNECTING]     = "Verbinde per Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Gekoppelt (getrennt)",
        [BT_STR_INSP_ST_NO_BT]          = "Kein Bluetooth-Controller",
        [BT_STR_INSP_LIBRARY_FMT]       = "Bibliothek: %d von 4",
        [BT_STR_INSP_LIMIT_L1]          = "Limit: 2 aktive BT-",
        [BT_STR_INSP_LIMIT_L2]          = "Controller. Trenne einen,",
        [BT_STR_INSP_LIMIT_L3]          = "um einen zu verbinden.",
        [BT_STR_INSP_TIP_L1]            = "Drücke A auf einer Karte",
        [BT_STR_INSP_TIP_L2]            = "zum Wechseln, oder LB",
        [BT_STR_INSP_TIP_L3]            = "und halte SHARE am DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "BIBLIOTHEK (%d VON 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Platz: Spieler %u",
        [BT_STR_INSP_NO_PLAYER]         = "Kein Spieler zugewiesen",
        [BT_STR_INSP_NONE_SAVED]        = "Keine Controller gespeichert.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT sind schon aktiv.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Trenne einen unter Slots",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "für diesen Controller.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "Bis zu 4 Controller",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "speichern und bis zu 2",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "gleichzeitig verbinden.",
        [BT_STR_INSP_PAIR_MODE]         = "KOPPLUNGSMODUS",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. CREATE + PS halten bis",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Sync-Taste halten bis",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. SHARE + PS halten bis",
        [BT_STR_INSP_PAIR_STEP1B]       = "   Licht schnell blinkt.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Y zum Suchen drücken.",
        [BT_STR_INSP_SCANNING]          = "Suche nach Geräten...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Suche gestoppt",
        [BT_STR_INSP_SELECT_AND_A]      = "Wählen und A drücken.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "BIBLIOTHEK",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "Deine Controller",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Finde deinen",
        [BT_STR_EMPTY_TITLE_FIND2]      = "Controller",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "Noch keine Controller gekoppelt.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Suche nach Geräten in der Nähe...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "Keine Geräte gefunden.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Controller in Kopplungsmodus setzen.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Öffne Suchen und drücke Y.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "Am DualShock 4: SHARE + PS halten.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Gekoppelte Geräte",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Geräte in der Nähe",
        [BT_STR_LIST_NO_PLAYER]         = "Kein Spieler",

        [BT_STR_REMAP_TITLE]            = "Tastenbelegung",
        [BT_STR_REMAP_PROMPT]           = "Drücke die Controller-Taste für die markierte Aktion.",
        [BT_STR_REMAP_WAITING]          = "Warte auf Taste",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Limit von 2 BT-Controllern. Trenne erst einen.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin aktiv. Warte auf Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin aktiv. USB nicht verfügbar.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Suche Controller. Halte SHARE + PS.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Suche läuft.",
        [BT_STR_STATUS_NONE_FOUND]      = "Keine Geräte gefunden.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Zwei Controller verbunden (2/2 BT).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "Controller verbunden (1/2 BT aktiv).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "Controller verbindet.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "Controller getrennt.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adapter bereit.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Bluetooth-Start fehlgeschlagen. Siehe Log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth getrennt. Schließe USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth erkannt. Starte USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "Warte auf Plugin-Antwort per USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "Schreiben auf Plugin-USB fehlgeschlagen.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Xenia-Vorschau. Bluetooth nicht verfügbar.",
    },
    [BT_LANG_IT] = {
        [BT_STR_HEADER_SUBTITLE]        = "XBOX 360  ·  ACCESSORI",
        [BT_STR_ADAPTER_READY_FMT]      = "Adattatore pronto  ·  %d/%u BT attivi",
        [BT_STR_ADAPTER_OFFLINE]        = "Adattatore offline",

        [BT_STR_HINT_BACK_TO_MENU]      = "B o Sinistra torna al menu",
        [BT_STR_HINT_ENTER_PANEL]       = "A o Destra entra nel pannello",
        [BT_STR_HINT_IDENTIFY_DS4]      = "Identifica: tieni premuto SHARE su DS4",
        [BT_STR_HINT_FOUR_PAIRED]       = "Quattro controller associati (limite)",

        [BT_STR_REMAP_CANCEL_HINT]      = "Back   Annulla rimappatura",
        [BT_STR_ACT_OPEN]               = "Apri",
        [BT_STR_ACT_PAIR]               = "Associa",
        [BT_STR_ACT_SWITCH_PLAYER]      = "Cambia giocatore",
        [BT_STR_ACT_CONNECT]            = "Connetti",
        [BT_STR_ACT_STOP_SCAN]          = "Ferma ricerca",
        [BT_STR_ACT_SCAN]               = "Cerca",
        [BT_STR_ACT_DISCONNECT]         = "Disconnetti",
        [BT_STR_ACT_FORGET]             = "Dimentica",
        [BT_STR_ACT_STOP]               = "Ferma",
        [BT_STR_ACT_IDENTIFY]           = "Identifica",
        [BT_STR_ACT_BACK]               = "Indietro",
        [BT_STR_ACT_EXIT]               = "Esci",

        [BT_STR_NAV_CONTROLLERS]        = "Controller",
        [BT_STR_NAV_PAIRED]             = "Associati",
        [BT_STR_NAV_SCAN]               = "Cerca",

        [BT_STR_SLOT_OFFICIAL_FREE]     = "Ufficiale / Libero",
        [BT_STR_SLOT_FREE]              = "Slot libero",
        [BT_STR_DEV_CONTROLLER]         = "Controller",
        [BT_STR_DEV_KEYBOARD]           = "Tastiera",
        [BT_STR_DEV_PHONE]              = "Telefono",
        [BT_STR_DEV_AUDIO]              = "Audio",
        [BT_STR_DEV_COMPUTER]           = "Computer",
        [BT_STR_DEV_GENERIC_BT]         = "Dispositivo Bluetooth",
        [BT_STR_PLAYER_FMT]             = "Giocatore %u",

        [BT_STR_BADGE_THIS_CTRL]        = "QUESTO CONTROLLER",
        [BT_STR_BADGE_BT_CONNECTED]     = "BT CONNESSO",
        [BT_STR_BADGE_CONNECTING]       = "CONNESSIONE",
        [BT_STR_BADGE_PAIRED]           = "ASSOCIATO",
        [BT_STR_BADGE_NO_BT]            = "SENZA BT",
        [BT_STR_BADGE_FREE]             = "LIBERO",
        [BT_STR_BADGE_ALREADY_PAIRED]   = "ASSOCIATO",

        [BT_STR_INSP_BT_CONNECTIONS]    = "CONNESSIONI BLUETOOTH",
        [BT_STR_INSP_ACTIVE_MAX_FMT]    = "%d / %u attivi (massimo)",
        [BT_STR_INSP_PLAYER_SEL_FMT]    = "GIOCATORE %u SELEZIONATO",
        [BT_STR_INSP_ST_CONNECTED]      = "Connesso via Bluetooth",
        [BT_STR_INSP_ST_CONNECTING]     = "Connessione Bluetooth",
        [BT_STR_INSP_ST_PAIRED_OFF]     = "Associato (disconnesso)",
        [BT_STR_INSP_ST_NO_BT]          = "Nessun controller BT",
        [BT_STR_INSP_LIBRARY_FMT]       = "Libreria: %d di 4",
        [BT_STR_INSP_LIMIT_L1]          = "Limite di 2 controller BT",
        [BT_STR_INSP_LIMIT_L2]          = "attivi. Disconnettine uno",
        [BT_STR_INSP_LIMIT_L3]          = "per connetterne un altro.",
        [BT_STR_INSP_TIP_L1]            = "Premi A su una scheda",
        [BT_STR_INSP_TIP_L2]            = "per cambiare giocatore,",
        [BT_STR_INSP_TIP_L3]            = "o LB + SHARE su DS4.",
        [BT_STR_INSP_LIB_HEAD_FMT]      = "LIBRERIA (%d DI 4)",
        [BT_STR_INSP_SAVED_SLOT_FMT]    = "Slot: Giocatore %u",
        [BT_STR_INSP_NO_PLAYER]         = "Nessun giocatore",
        [BT_STR_INSP_NONE_SAVED]        = "Nessun controller salvato.",
        [BT_STR_INSP_PAIRED_FULL_L1]    = "2/2 BT sono già attivi.",
        [BT_STR_INSP_PAIRED_FULL_L2]    = "Disconnettine uno prima",
        [BT_STR_INSP_PAIRED_FULL_L3]    = "di collegare questo.",
        [BT_STR_INSP_PAIRED_TIP_L1]     = "Puoi salvare fino a 4",
        [BT_STR_INSP_PAIRED_TIP_L2]     = "controller e collegarne",
        [BT_STR_INSP_PAIRED_TIP_L3]     = "fino a 2 insieme.",
        [BT_STR_INSP_PAIR_MODE]         = "MODALITÀ ASSOCIAZIONE",
        [BT_STR_INSP_PAIR_TITLE_DS4]    = "DualShock 4",
        [BT_STR_INSP_PAIR_TITLE_DS5]    = "DualSense",
        [BT_STR_INSP_PAIR_TITLE_XBOX]   = "Xbox Wireless Controller",
        [BT_STR_INSP_PAIR_STEP1_DS5]    = "1. Tieni CREATE + PS finché",
        [BT_STR_INSP_PAIR_STEP1_XBOX]   = "1. Tieni il tasto Sync finché",
        [BT_STR_INSP_PAIR_STEP1A]       = "1. Tieni SHARE + PS finché",
        [BT_STR_INSP_PAIR_STEP1B]       = "   la luce lampeggia.",
        [BT_STR_INSP_PAIR_STEP2]        = "2. Premi Y per cercare.",
        [BT_STR_INSP_SCANNING]          = "Ricerca dispositivi...",
        [BT_STR_INSP_SCAN_STOPPED]      = "Ricerca ferma",
        [BT_STR_INSP_SELECT_AND_A]      = "Seleziona e premi A.",

        [BT_STR_EMPTY_TAG_LIBRARY]      = "LIBRERIA",
        [BT_STR_EMPTY_TITLE_PAIRED]     = "I tuoi controller",
        [BT_STR_EMPTY_TITLE_FIND1]      = "Trova il tuo",
        [BT_STR_EMPTY_TITLE_FIND2]      = "controller",
        [BT_STR_EMPTY_BODY_NO_PAIRED]   = "Nessun controller associato.",
        [BT_STR_EMPTY_BODY_SEARCHING]   = "Ricerca dispositivi vicini...",
        [BT_STR_EMPTY_BODY_NONE_FOUND]  = "Nessun dispositivo trovato.",
        [BT_STR_EMPTY_BODY_PAIR_MODE]   = "Metti il controller in associazione.",
        [BT_STR_EMPTY_SUB_OPEN_SCAN]    = "Apri Cerca e premi Y per cercare.",
        [BT_STR_EMPTY_SUB_HOLD_SHARE]   = "Su DualShock 4, tieni SHARE + PS.",
        [BT_STR_LIST_PAIRED_DEVICES]    = "Dispositivi associati",
        [BT_STR_LIST_NEARBY_DEVICES]    = "Dispositivi vicini",
        [BT_STR_LIST_NO_PLAYER]         = "Nessuno",

        [BT_STR_REMAP_TITLE]            = "Rimappatura tasti",
        [BT_STR_REMAP_PROMPT]           = "Premi il tasto del controller per l'azione evidenziata.",
        [BT_STR_REMAP_WAITING]          = "In attesa di tasto",

        [BT_STR_STATUS_LIMIT_2_ACTIVE]  = "Limite di 2 controller BT attivi. Disconnettine uno.",
        [BT_STR_STATUS_PLUGIN_WAITING_BT] = "Plugin attivo. In attesa del Bluetooth.",
        [BT_STR_STATUS_PLUGIN_NO_USB]   = "Plugin attivo. Registro USB non disponibile.",
        [BT_STR_STATUS_PAIRING_DS4]     = "Ricerca controller. Tieni SHARE + PS.",
        [BT_STR_STATUS_SCAN_ACTIVE]     = "Ricerca in corso.",
        [BT_STR_STATUS_NONE_FOUND]      = "Nessun dispositivo trovato.",
        [BT_STR_STATUS_TWO_DS4_UP]      = "Due controller connessi (2/2 BT attivi).",
        [BT_STR_STATUS_ONE_DS4_UP]      = "Controller connesso (1/2 BT attivo).",
        [BT_STR_STATUS_DS4_CONNECTING]  = "Controller in connessione.",
        [BT_STR_STATUS_DS4_DISCONNECTED] = "Controller disconnesso.",
        [BT_STR_STATUS_ADAPTER_READY]   = "Adattatore pronto.",
        [BT_STR_STATUS_BT_INIT_FAILED]  = "Avvio Bluetooth fallito. Controlla il log.",
        [BT_STR_STATUS_BT_REMOVING]     = "Bluetooth disconnesso. Chiusura USB.",
        [BT_STR_STATUS_BT_DETECTED]     = "Bluetooth rilevato. Avvio USB/HCI.",
        [BT_STR_STATUS_WAIT_PLUGIN_USB] = "In attesa del plugin via USB.",
        [BT_STR_STATUS_USB_WRITE_FAIL]  = "Impossibile scrivere sulla USB del plugin.",
        [BT_STR_STATUS_XENIA_PREVIEW]   = "Anteprima Xenia. Bluetooth non disponibile.",
    },
};
#endif

static bool ci_contains(const char *haystack, const char *needle)
{
    if (!haystack || !needle || !needle[0]) return false;
    for (size_t i = 0; haystack[i] != '\0'; i++) {
        size_t j = 0;
        while (needle[j] != '\0') {
            char a = haystack[i + j];
            char b = needle[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
            j++;
        }
        if (needle[j] == '\0') return true;
    }
    return false;
}

static bool ci_prefix(const char *str, const char *prefix)
{
    if (!str || !prefix) return false;
    for (size_t i = 0; prefix[i] != '\0'; i++) {
        char a = str[i];
        char b = prefix[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

void bt_i18n_set(bt_lang_t lang)
{
    if ((unsigned)lang < (unsigned)BT_LANG_COUNT)
        g_lang = lang;
}

bt_lang_t bt_i18n_get(void)
{
    return g_lang;
}

const char *bt_i18n_code(bt_lang_t lang)
{
    if ((unsigned)lang >= (unsigned)BT_LANG_COUNT)
        return "en";
    return k_lang_codes[lang];
}

bt_lang_t bt_i18n_from_xbox_language(uint32_t xlang)
{
    /* XGetLanguage() / XCONFIG_USER_LANGUAGE values:
     * 1=English, 3=German, 4=French, 5=Spanish, 6=Italian, 9=Portuguese.
     * Non-Latin scripts (Japanese/Korean/Chinese/Russian/Polish) fall back to English
     * because the embedded Lato glyph atlas covers Latin-1. */
    switch (xlang) {
    case 9u: return BT_LANG_PT;
    case 5u: return BT_LANG_ES;
    case 4u: return BT_LANG_FR;
    case 3u: return BT_LANG_DE;
    case 6u: return BT_LANG_IT;
    case 1u:
    default: return BT_LANG_EN;
    }
}

bool bt_i18n_from_locale_str(const char *str, bt_lang_t *out)
{
    if (!str || !str[0] || !out) return false;
    if (ci_prefix(str, "pt") || ci_contains(str, "portug")) {
        *out = BT_LANG_PT;
        return true;
    }
    if (ci_prefix(str, "es") || ci_contains(str, "span") || ci_contains(str, "espa")) {
        *out = BT_LANG_ES;
        return true;
    }
    if (ci_prefix(str, "fr") || ci_contains(str, "fren") || ci_contains(str, "fran")) {
        *out = BT_LANG_FR;
        return true;
    }
    if (ci_prefix(str, "de") || ci_contains(str, "germ") || ci_contains(str, "deut")) {
        *out = BT_LANG_DE;
        return true;
    }
    if (ci_prefix(str, "it") || ci_contains(str, "ital")) {
        *out = BT_LANG_IT;
        return true;
    }
    if (ci_prefix(str, "en") || ci_contains(str, "engl")) {
        *out = BT_LANG_EN;
        return true;
    }
    return false;
}

const char *bt_i18n_str(bt_str_id_t id)
{
#ifdef BT_I18N_PLUGIN_ONLY
    /* O plugin só publica este aviso. O restante da tabela é da tela do BTManager. */
    if (id == BT_STR_STATUS_LIMIT_2_ACTIVE) {
        static const char *const k_limit[BT_LANG_COUNT] = {
            [BT_LANG_PT] = "Limite de 2 controles BT ativos. Desconecte um primeiro.",
            [BT_LANG_EN] = "Limit of 2 active BT controllers. Disconnect one first.",
            [BT_LANG_ES] = "Límite de 2 mandos BT activos. Desconecta uno.",
            [BT_LANG_FR] = "Limite de 2 manettes BT actives. Déconnectez-en une.",
            [BT_LANG_DE] = "Limit von 2 BT-Controllern. Trenne erst einen.",
            [BT_LANG_IT] = "Limite di 2 controller BT attivi. Disconnettine uno.",
        };
        return k_limit[g_lang];
    }
    (void)id;
    return "";
#else
    if ((unsigned)id >= (unsigned)BT_STR_COUNT)
        return "";
    const char *s = k_strings[g_lang][id];
    return s ? s : k_strings[BT_LANG_EN][id];
#endif
}

const char *bt_i18n_phrase(uint32_t phrase_id)
{
    if (phrase_id >= (sizeof(k_phrases[0]) / sizeof(k_phrases[0][0])))
        return NULL;
    return k_phrases[g_lang][phrase_id];
}

bool bt_i18n_is_warning_status(const char *msg)
{
    if (!msg || !msg[0]) return false;
    static const char *const k_warn_tokens[] = {
        "Limite", "Limit", "Límite",
        "Falha", "Fail", "Error", "Échec", "fehlgeschlagen", "fallit",
        "desconectado", "disconnected", "desconectado", "déconnecté", "getrennt", "disconnesso",
        "ausente", "missing", "Falta", "absent", "fehlt", "assente",
        "incompat",
    };
    for (size_t i = 0; i < sizeof(k_warn_tokens) / sizeof(k_warn_tokens[0]); i++) {
        if (ci_contains(msg, k_warn_tokens[i])) return true;
    }
    return false;
}
