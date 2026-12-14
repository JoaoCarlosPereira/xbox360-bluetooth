#ifndef BT_I18N_H
#define BT_I18N_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BT_LANG_PT = 0,
    BT_LANG_EN = 1,
    BT_LANG_ES = 2,
    BT_LANG_FR = 3,
    BT_LANG_DE = 4,
    BT_LANG_IT = 5,
    BT_LANG_COUNT = 6
} bt_lang_t;

typedef enum {
    /* Header & global status */
    BT_STR_HEADER_SUBTITLE = 0,
    BT_STR_ADAPTER_READY_FMT,
    BT_STR_ADAPTER_OFFLINE,

    /* Contextual hints */
    BT_STR_HINT_BACK_TO_MENU,
    BT_STR_HINT_ENTER_PANEL,
    BT_STR_HINT_IDENTIFY_DS4,
    BT_STR_HINT_FOUR_PAIRED,

    /* Footer actions */
    BT_STR_REMAP_CANCEL_HINT,
    BT_STR_ACT_OPEN,
    BT_STR_ACT_PAIR,
    BT_STR_ACT_SWITCH_PLAYER,
    BT_STR_ACT_CONNECT,
    BT_STR_ACT_STOP_SCAN,
    BT_STR_ACT_SCAN,
    BT_STR_ACT_DISCONNECT,
    BT_STR_ACT_FORGET,
    BT_STR_ACT_STOP,
    BT_STR_ACT_IDENTIFY,
    BT_STR_ACT_BACK,
    BT_STR_ACT_EXIT,

    /* Navigation tabs */
    BT_STR_NAV_CONTROLLERS,
    BT_STR_NAV_PAIRED,
    BT_STR_NAV_SCAN,

    /* Device & slot labels */
    BT_STR_SLOT_OFFICIAL_FREE,
    BT_STR_SLOT_FREE,
    BT_STR_DEV_CONTROLLER,
    BT_STR_DEV_KEYBOARD,
    BT_STR_DEV_PHONE,
    BT_STR_DEV_AUDIO,
    BT_STR_DEV_COMPUTER,
    BT_STR_DEV_GENERIC_BT,
    BT_STR_PLAYER_FMT,

    /* Card badges */
    BT_STR_BADGE_THIS_CTRL,
    BT_STR_BADGE_BT_CONNECTED,
    BT_STR_BADGE_CONNECTING,
    BT_STR_BADGE_PAIRED,
    BT_STR_BADGE_NO_BT,
    BT_STR_BADGE_FREE,
    BT_STR_BADGE_ALREADY_PAIRED,

    /* Inspector panel */
    BT_STR_INSP_BT_CONNECTIONS,
    BT_STR_INSP_ACTIVE_MAX_FMT,
    BT_STR_INSP_PLAYER_SEL_FMT,
    BT_STR_INSP_ST_CONNECTED,
    BT_STR_INSP_ST_CONNECTING,
    BT_STR_INSP_ST_PAIRED_OFF,
    BT_STR_INSP_ST_NO_BT,
    BT_STR_INSP_LIBRARY_FMT,
    BT_STR_INSP_LIMIT_L1,
    BT_STR_INSP_LIMIT_L2,
    BT_STR_INSP_LIMIT_L3,
    BT_STR_INSP_TIP_L1,
    BT_STR_INSP_TIP_L2,
    BT_STR_INSP_TIP_L3,
    BT_STR_INSP_LIB_HEAD_FMT,
    BT_STR_INSP_SAVED_SLOT_FMT,
    BT_STR_INSP_NO_PLAYER,
    BT_STR_INSP_NONE_SAVED,
    BT_STR_INSP_PAIRED_FULL_L1,
    BT_STR_INSP_PAIRED_FULL_L2,
    BT_STR_INSP_PAIRED_FULL_L3,
    BT_STR_INSP_PAIRED_TIP_L1,
    BT_STR_INSP_PAIRED_TIP_L2,
    BT_STR_INSP_PAIRED_TIP_L3,
    BT_STR_INSP_PAIR_MODE,
    BT_STR_INSP_PAIR_TITLE_DS4,
    BT_STR_INSP_PAIR_TITLE_DS5,
    BT_STR_INSP_PAIR_TITLE_XBOX,
    BT_STR_INSP_PAIR_STEP1_DS5,
    BT_STR_INSP_PAIR_STEP1_XBOX,
    BT_STR_INSP_PAIR_STEP1A,
    BT_STR_INSP_PAIR_STEP1B,
    BT_STR_INSP_PAIR_STEP2,
    BT_STR_INSP_SCANNING,
    BT_STR_INSP_SCAN_STOPPED,
    BT_STR_INSP_SELECT_AND_A,

    /* Empty panel & lists */
    BT_STR_EMPTY_TAG_LIBRARY,
    BT_STR_EMPTY_TITLE_PAIRED,
    BT_STR_EMPTY_TITLE_FIND1,
    BT_STR_EMPTY_TITLE_FIND2,
    BT_STR_EMPTY_BODY_NO_PAIRED,
    BT_STR_EMPTY_BODY_SEARCHING,
    BT_STR_EMPTY_BODY_NONE_FOUND,
    BT_STR_EMPTY_BODY_PAIR_MODE,
    BT_STR_EMPTY_SUB_OPEN_SCAN,
    BT_STR_EMPTY_SUB_HOLD_SHARE,
    BT_STR_LIST_PAIRED_DEVICES,
    BT_STR_LIST_NEARBY_DEVICES,
    BT_STR_LIST_NO_PLAYER,

    /* Remap wizard */
    BT_STR_REMAP_TITLE,
    BT_STR_REMAP_PROMPT,
    BT_STR_REMAP_WAITING,

    /* Status bar messages (< 64 UTF-8 bytes) */
    BT_STR_STATUS_LIMIT_2_ACTIVE,
    BT_STR_STATUS_PLUGIN_WAITING_BT,
    BT_STR_STATUS_PLUGIN_NO_USB,
    BT_STR_STATUS_PAIRING_DS4,
    BT_STR_STATUS_SCAN_ACTIVE,
    BT_STR_STATUS_NONE_FOUND,
    BT_STR_STATUS_TWO_DS4_UP,
    BT_STR_STATUS_ONE_DS4_UP,
    BT_STR_STATUS_DS4_CONNECTING,
    BT_STR_STATUS_DS4_DISCONNECTED,
    BT_STR_STATUS_ADAPTER_READY,
    BT_STR_STATUS_BT_INIT_FAILED,
    BT_STR_STATUS_BT_REMOVING,
    BT_STR_STATUS_BT_DETECTED,
    BT_STR_STATUS_WAIT_PLUGIN_USB,
    BT_STR_STATUS_USB_WRITE_FAIL,
    BT_STR_STATUS_XENIA_PREVIEW,

    BT_STR_COUNT
} bt_str_id_t;

void        bt_i18n_set(bt_lang_t lang);
bt_lang_t   bt_i18n_get(void);
const char *bt_i18n_code(bt_lang_t lang);

/* Maps Xbox 360 XGetLanguage() / XCONFIG_USER_LANGUAGE numbers to bt_lang_t. */
bt_lang_t   bt_i18n_from_xbox_language(uint32_t xlang);

/* Parses a locale/language string (e.g. "pt-BR", "English", "es-ES.xzp").
 * Returns true and writes *out if recognized, false otherwise. */
bool        bt_i18n_from_locale_str(const char *str, bt_lang_t *out);

const char *bt_i18n_str(bt_str_id_t id);
const char *bt_i18n_phrase(uint32_t phrase_id);

/* True when a status bar message represents a warning/error in the current language. */
bool        bt_i18n_is_warning_status(const char *msg);

#ifdef __cplusplus
}
#endif

#endif /* BT_I18N_H */
