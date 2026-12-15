// ============================================================
//  SpoolmanScale – Localization (i18n)
//  lang.h - String IDs, enum, T() macro
//  Languages: DE (0) | EN (1) | FR (2)
// ============================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

// LANG_COUNT is the sentinel loadPrefs() clamps against: the NVS byte is not
// trustworthy, and an out-of-range value would index a column that is not there.
enum Lang { LANG_DE = 0, LANG_EN = 1, LANG_FR = 2, LANG_COUNT };
extern Lang g_lang;

// Date format, the NVS byte "date_fmt". Unknown values read as DD.MM.YYYY.
enum DateFormat : uint8_t { DATE_FMT_DMY = 0, DATE_FMT_ISO = 1, DATE_FMT_US = 2 };
extern uint8_t g_date_fmt;

enum StringID {
  // Navigation
  STR_CANCEL,
  STR_BACK,
  STR_CONFIRM,
  STR_ENTER_NEW_ID,

  // Mainscreen Labels
  STR_LBL_SPOOLMAN,
  STR_LBL_SCALE,
  STR_LBL_LAST_USED,
  STR_LBL_LAST_DRIED,
  STR_LBL_TEMP,
  STR_LBL_VENDOR,

  // Mainscreen Status
  STR_WAIT_SCAN,
  STR_TAG_FOUND,
  STR_NO_WIFI,
  STR_WAIT,
  STR_WAIT_SCAN_SM,
  STR_UNKNOWN,
  STR_NOT_READABLE,
  STR_TODAY,
  STR_YESTERDAY,
  STR_DAYS_AGO,
  STR_ERR_SAVE,
  STR_NOT_IN_SPOOLMAN,
  STR_ARCHIVED,
  STR_READING_TAG,
  // The long phase after the tag is read: the fast lookups missed and the
  // whole inventory is being pulled. Without a line of its own the display
  // sits on "reading tag" for seconds and looks like a failed read.
  STR_SEARCHING_INVENTORY,
  STR_SEARCHING_INVENTORY_KB,

  // Mainscreen Buttons
  STR_BTN_WEIGHT,
  STR_BTN_DRIED,
  STR_BTN_LINK,

  // Welcome Screen

  // WiFi Setup
  STR_WIFI_TITLE,
  STR_WIFI_SCAN,
  STR_WIFI_NO_NET,
  STR_WIFI_PASS_HINT,
  STR_WIFI_PASS_PLACEHOLDER,
  STR_WIFI_CONNECTING,

  // Spoolman IP
  STR_SPOOLMAN_TITLE,

  // Settings
  STR_SETTINGS_TITLE,
  STR_TILE_CONNECTION,
  STR_TILE_CONN_SUB,
  STR_TILE_SCALE,
  STR_TILE_SCALE_SUB,
  STR_TILE_DISPLAY,
  STR_TILE_DISPLAY_SUB,
  STR_TILE_SYSTEM,
  STR_TILE_SYSTEM_SUB,

  // Connection
  STR_BTN_WIFI_SETTINGS,
  STR_BTN_WIFI_NONE,
  STR_BTN_WIFI_STATUS,
  STR_BTN_WIFI_STATUS_SUB,
  STR_BTN_WEB_SUB,
  STR_WEB_SERVER,
  STR_WEB_MAINT,
  STR_WEB_CONFIG,
  STR_WEB_SERVER_HINT,
  STR_WEB_SERVER_INFO,
  STR_WEB_MAINT_HINT,
  STR_WEB_MAINT_SUB,
  STR_WEB_CONFIG_HINT,
  STR_WEB_CONFIG_SUB,

  // Scale
  STR_SCALE_TITLE,
  STR_BTN_CALIBRATE,
  STR_BTN_BAGWEIGHT,

  // Calibration
  STR_CAL_TITLE,
  STR_CAL_ZERO_ERR,
  STR_BTN_CALCULATE,

  // Bag weight
  STR_BAG_DESC,
  STR_BAG_SAVED,
  STR_BAG_INVALID,

  // Display
  STR_DISPLAY_TITLE,
  STR_BRIGHT_LABEL,
  STR_DIM_LABEL,
  STR_SLEEP_LABEL,

  // System
  STR_SYSTEM_TITLE,
  STR_BTN_LANG_SUB,
  STR_BTN_FW_UPDATE,
  STR_BTN_FW_SUB,
  STR_BTN_INFO,
  STR_BTN_INFO_SUB,

  // Language screen
  STR_LANG_TITLE,
  STR_LANG_HINT,
  STR_DATE_FMT_LABEL,

  // OTA
  STR_OTA_TITLE,
  STR_OTA_BROWSER,
  STR_OTA_BROWSER_SUB,
  STR_OTA_GITHUB,
  STR_OTA_GITHUB_SUB,
  STR_OTA_BROWSER_TITLE,
  STR_OTA_NO_WIFI,
  STR_OTA_OPEN_BROWSER,
  STR_OTA_WAITING,
  STR_OTA_UPLOADING,
  STR_OTA_SUCCESS,
  STR_OTA_FAIL,
  STR_OTA_CURRENT,

  // QR Popups
  STR_QR_KOFI_DESC,
  STR_QR_GITHUB_DESC,
  STR_QR_DISCORD_DESC,
  STR_QR_MAKER_DESC,

  // Weight popup
  STR_POPUP_DRIED_Q,
  STR_BTN_CONFIRMED,

  // Spool weight sub-popup
  // Link Flow
  STR_LINK_BAMBU_TITLE,
  STR_LINK_NTAG_TITLE,
  STR_BTN_ENTER_ID,
  STR_BTN_FROM_LIST,
  STR_LINK_ID_TITLE,
  STR_LINK_CHECKING,
  STR_LINK_ID_NOT_FOUND,
  STR_LINK_HTTP_ERR,
  STR_LINK_JSON_ERR,
  STR_LINK_NO_WIFI,
  STR_WARN_A_TITLE,
  STR_BTN_OVERWRITE,
  STR_WARN_B_TITLE,
  STR_WARN_B_DETAILS,
  STR_VENDOR_TITLE,
  STR_MAT_TITLE,
  STR_NO_VENDORS,
  STR_NO_MATERIALS,
  STR_NO_SPOOLS,
  STR_CONFIRM_LINK,
  STR_LINK_OK,

  // Tare
  STR_TARE_NOT_READY,

  STR_API_ERROR,

  // Reboot popup
  STR_REBOOT_TITLE,
  STR_REBOOT_MSG,
  STR_REBOOT_BTN,

  // WiFi quality
  STR_WIFI_QUAL_EXCELLENT,
  STR_WIFI_QUAL_GOOD,
  STR_WIFI_QUAL_MEDIUM,
  STR_WIFI_QUAL_WEAK,
  STR_WIFI_STATUS_CONNECTED,
  STR_WIFI_STATUS_DISCONNECTED,

  // Numpad buttons
  STR_BTN_SAVE,

  // Spool list title
  STR_SPOOLS_ALL,

  // Settings calibration sub
  STR_CAL_FACTOR_SHORT,

  // Archive confirm
  STR_ARCHIVE_CONFIRM,

  // Weight popup archive button
  // Bag weight current label
  STR_BAG_CURRENT,

  // Warn popup A fields
  STR_WARN_A_SPOOL_INFO,
  STR_WARN_A_SPOOL_SHORT,

  // Link entry context
  STR_LINK_CTX_NOT_IN_SM,

  // Weight popup buttons (with snprintf)
  // First boot welcome screen
  STR_FIRSTBOOT_TITLE,

  // Extra fields screen
  STR_EXTRA_FIELDS_TITLE,
  STR_EXTRA_FIELDS_CHECKING,
  STR_EXTRA_FIELDS_ALL_OK,
  STR_EXTRA_FIELDS_MISSING,
  STR_EXTRA_FIELDS_CREATING,
  STR_EXTRA_FIELDS_CREATE_FAIL,
  STR_EXTRA_FIELDS_NO_WIFI,
  STR_EXTRA_FIELDS_NO_SPOOLMAN,

  // Calibration reminder screen (end of first setup)
  STR_CAL_REMINDER_TITLE,
  STR_CAL_REMINDER_NOW,

  // Calibration TARE hint

  // Extra fields test button

  // Spoolman IP validation
  STR_SPOOLMAN_TESTING,
  STR_SPOOLMAN_FAIL,
  STR_SPOOLMAN_RETRY,
  STR_SPOOLMAN_SKIP,

  // More info filament screen
  STR_BTN_MORE_INFO,

  // GitHub OTA check screen
  STR_GH_OTA_TITLE,
  STR_GH_OTA_CHECK_BTN,
  STR_GH_OTA_CHECKING,
  STR_GH_OTA_NO_WIFI,
  STR_GH_OTA_UP_TO_DATE,
  STR_GH_OTA_UPDATE_AVAIL,
  STR_GH_OTA_UPDATE_BTN,
  STR_GH_OTA_FLASHING,
  STR_GH_OTA_FLASH_OK,
  STR_GH_OTA_FLASH_FAIL,
  STR_GH_OTA_INSTALLED,
  STR_GH_OTA_PRERELEASE,
  STR_GH_OTA_AUTOCHECK,
  STR_GH_OTA_OLDER,
  STR_GH_OTA_DOWNGRADE_BTN,
  STR_GH_OTA_DOWNGRADE_ASK,

  // Last Used Mode screen
  STR_BTN_LASTUSED_MODE,
  STR_BTN_LASTUSED_MODE_SUB,
  STR_LASTUSED_TITLE,
  STR_LASTUSED_OPT_OSM,
  STR_LASTUSED_OPT_WEIGHED,
  STR_LASTUSED_DESC_OSM,
  STR_LASTUSED_DESC_WEIGHED,
  STR_LASTUSED_OPT_FILAMAN,
  STR_LASTUSED_DESC_FILAMAN_USED,
  STR_LASTUSED_DESC_FILAMAN_WEIGHED,
  STR_BTN_LASTUSED_MODE_SUB_FM,
  STR_LASTUSED_OPT_BAMBUDDY,
  STR_LASTUSED_DESC_BAMBUDDY_USED,
  STR_LASTUSED_DESC_BAMBUDDY_WEIGHED,
  STR_BTN_LASTUSED_MODE_SUB_BB,
  STR_BB_CAP_TITLE,
  STR_BB_CAP_BODY,
  STR_BB_CAP_RAISE,
  STR_BB_CAP_KEEP,
  STR_BB_DRIED_TITLE,
  STR_BB_DRIED_OFF,
  STR_BB_DRIED_OFF_SUB,
  STR_BB_DRIED_SPOOLMAN,
  STR_BB_DRIED_SPOOLMAN_SUB,
  STR_BB_DRIED_SPOOLMAN_NA,
  STR_BB_DRIED_NOTE,
  STR_BB_DRIED_NOTE_SUB,
  STR_BB_DRIED_INFO,
  STR_BB_INV_OWN,
  STR_BB_INV_SPOOLMAN,
  STR_BACKEND_INVENTORY,

  // AMS view
  STR_AMSV_TITLE,
  STR_AMSV_BTN,
  STR_AMSV_BTN_SUB,
  STR_AMSV_RELOAD,
  STR_AMSV_LOADING,
  STR_AMSV_UNIT,
  STR_AMSV_UNIT_HT,
  STR_AMSV_UNIT_EXT,
  STR_AMSV_EMPTY,
  STR_AMSV_HUM_PCT,
  STR_AMSV_HUM_LEVEL,
  STR_AMSV_OFFLINE,
  STR_AMSV_UNKNOWN,
  STR_AMSV_NO_AMS,
  STR_AMSV_NO_PRINTER,
  STR_AMSV_ERR_HTTP,
  STR_AMSV_ERR_NET,
  STR_AMSV_ERR_FULL,
  STR_AMSV_DRYING_TIME,   // "%d C, %d min" - two arguments
  STR_AMSV_DRYING_TEMP,   // "%d C" - one argument
  STR_AMSV_JOB,
  STR_AMSV_JOB_PAUSED,
  STR_AMSV_STATE_FINISH,
  STR_AMSV_STATE_FAILED,
  STR_AMSV_STATE_IDLE,
  STR_AMSV_STATE_PREPARE,
  STR_AMSV_PRN_OF,
  STR_AMSV_PICK_HEAD,
  STR_AMSV_ASSIGNED,
  STR_AMSV_MOVED,
  STR_AMSV_ASSIGN_FAIL,
  STR_BBAMS_ASK,
  STR_BBAMS_ASK_SUB,
  STR_BBAMS_ASK_INFO,

  // Factory Reset
  STR_BTN_FACTORY_RESET,
  STR_BTN_FACTORY_RESET_SUB,
  STR_FACTORY_RESET_TITLE,
  STR_FACTORY_RESET_MSG,
  STR_FACTORY_RESET_CONFIRM,

  // Copy spool flow
  STR_BTN_COPY_SPOOL,
  STR_COPY_TITLE,
  STR_COPY_ID_BTN,
  STR_COPY_ACTIVE_BTN,
  STR_COPY_ARCHIVED_BTN,
  STR_COPY_CONFIRM_TITLE,
  STR_COPY_OK,
  STR_COPY_FAIL,
  STR_COPY_NO_SPOOLS,

  // First boot skip button

  // Unlink spool
  STR_UNLINK_BTN,
  STR_UNLINK_TITLE,
  STR_UNLINK_MSG,
  STR_UNLINK_CONFIRM,

  // Scale boot status
  STR_WIFI_CONNECTING_BOOT,
  STR_BOOTING,

  // Reboot button in system screen
  STR_BTN_REBOOT,
  STR_BTN_REBOOT_SUB,

  // Whole gram toggle
  STR_WHOLE_GRAM,

  // List limit info items
  STR_LIST_MORE_VENDORS,
  STR_LIST_MORE_MATS,

  // Auto-Weight
  STR_AUTO_WEIGHT_INFO,
  // Location
  STR_BTN_LOCATION,
  STR_LOCATION_TITLE,
  STR_LOCATION_NONE,
  STR_LOCATION_LOADING,
  STR_LOCATION_NO_WIFI,
  STR_LOCATION_NO_LOCATIONS,
  STR_LOCATION_HINT_EMPTY,
  STR_LOCATION_LIMIT_HIT,

  // No spools hint (link flow)

  // Auto location popup toggle
  STR_BTN_AUTO_LOC_POPUP,

  // Drying reminder
  STR_BTN_DRYING_REMINDER,
  STR_DRYING_REMINDER_TITLE,

  // Drying Reminder Screen
  STR_DRY_MODE_OFF,
  STR_DRY_MODE_MATERIAL,
  STR_DRY_MODE_MANUAL,
  STR_DRY_OFF_DESC,
  STR_DRY_MAT_HINT,
  STR_DRY_MAT_HDR_MAT,
  STR_DRY_MAT_HDR_YELLOW,
  STR_DRY_MAT_HDR_RED,
  STR_DRY_MAN_YELLOW_LBL,
  STR_DRY_MAN_RED_LBL,
  STR_DRY_MAN_EDIT_HINT,
  STR_DRY_MAN_INFO,
  STR_DRY_DAYS_UNIT,
  STR_DRY_NUMPAD_YELLOW_TITLE,
  STR_DRY_NUMPAD_RED_TITLE,
  STR_DRY_MAT_EFF_NOTE,
  STR_DRY_SEALED_HDR,

  // Backend selection (Spoolman / FilaMan)
  STR_BACKEND_TITLE,
  STR_BACKEND_ADDRESS,
  STR_BACKEND_APIKEY,
  STR_BACKEND_DEVICE_TOKEN,
  STR_BACKEND_SET,
  STR_BACKEND_MISSING,

  // Web interface, shared by the firmware upload and the credential entry
  STR_WEB_TITLE,
  STR_BTN_WEB_SETUP,
  STR_BTN_NEXT,
  STR_ON,
  STR_OFF,
  STR_BTN_OPEN_BROWSER,
  STR_NOT_AFFILIATED,
  STR_LINK_NO_TAG,

  // Main screen weight box and More-info detail grid. These were inline
  // g_lang ternaries until they moved into the table.
  STR_LBL_SCALE_SPOOL_CAP,
  STR_LBL_TOTAL_CAP,
  STR_LBL_WO_BAG_CAP,
  STR_LBL_HEX_COLOR,
  STR_LBL_PRODUCTION_DATE,
  STR_LBL_ARTICLE_NO_SHORT,
  STR_LBL_SPOOL_WEIGHT_EMPTY,

  // Status bar address selector on the WiFi status screen. The third state
  // labels itself with backendName() and needs no entry of its own.
  STR_BTN_IP_STATUSBAR,
  STR_IP_BAR_DEVICE,

  // Remote link, triggered from the FilaMan web UI
  STR_REMOTE_LINK_TITLE,
  STR_REMOTE_LINK_QUESTION,
  STR_REMOTE_LINK_CONFIRM,
  STR_REMOTE_LINK_NO_DETAILS,
  STR_REMOTE_LINK_TIMEOUT,

  // Tag versus spool comparison, shown in the remote link popup on a mismatch
  STR_REMOTE_LINK_COL_TAG,
  STR_REMOTE_LINK_COL_SPOOL,
  STR_REMOTE_LINK_ROW_MATERIAL,
  STR_REMOTE_LINK_ROW_COLOR,

  // FilaMan options sub screen
  STR_BTN_MORE_OPTIONS,
  // Snapmaker U1 / SpoolLink: writing to Spoolman's card_uids list
  STR_CU_WRITE,
  STR_CU_WRITE_SUB,
  STR_CU_WRITE_INFO,
  STR_CU_NOT_WRITTEN,
  STR_TAG_ON_OTHER_SPOOL,
  STR_WARN_A_ADD_TITLE,
  STR_WARN_A_ADD_INFO,
  STR_WARN_A_ADD_SHORT,
  STR_BTN_ADD_UID,
  STR_UNLINK_MULTI_MSG,
  STR_BTN_UNLINK_ONE,
  STR_BTN_UNLINK_ALL,
  STR_FLM_AUTOLINK,
  STR_FLM_AUTOLINK_SUB,

  STR_TARE_FROM_FILAMENT,
  STR_TARE_FROM_BRAND,
  STR_SPOOL_WEIGHT_BAG_HINT,
  STR_FLM_TAGLESS,
  STR_FLM_TAGLESS_SUB,
  STR_REMOTE_LINK_WEIGH,
  STR_SCREENOFF_LABEL,
  STR_SCREENOFF_NEVER,
  STR_FLM_AUTOLINK_INFO,
  STR_FLM_TAGLESS_INFO,
  // Auto AMS assignment (FilaMan)
  STR_AMS_TITLE,
  STR_AMS_SUB,
  STR_AMS_INFO,
  STR_AMS_MODE_OFF,
  STR_AMS_MODE_ASK,
  STR_AMS_MODE_ALWAYS,
  STR_AMS_OFF_DESC,
  STR_AMS_ASK_DESC,
  STR_AMS_ALWAYS_DESC,
  STR_AMS_WINDOW_LBL,
  STR_AMS_WINDOW_HINT,
  STR_AMS_SEC_UNIT,
  STR_AMS_TIMER_LBL,
  STR_AMS_TIMER_HINT,
  STR_AMS_TIMER_YES,
  STR_AMS_TIMER_NO,
  STR_AMS_POPUP_Q,
  STR_AMS_POPUP_STARTS_IN,
  STR_AMS_POPUP_CLOSES_IN,
  STR_AMS_BTN_YES,
  STR_AMS_ERR_FORBIDDEN,
  STR_AMS_ERR_HTTP,
  STR_AMS_POPUP_SAVED,
  STR_AMS_WINDOW_RUNNING,
  STR_AMS_SRV_ON,
  STR_AMS_SRV_OFF,
  STR_AMS_POPUP_WILL_SAVE,

  // Creating a spool from the tag itself, when no template fits
  STR_NEWTAG_BTN,
  STR_NEWTAG_TITLE,
  STR_NEWTAG_MSG,
  STR_NEWTAG_LABEL_W,
  STR_NEWTAG_OK,
  STR_NEWTAG_FAIL,

  // Which Spoolman extra field holds the tag UID. Every project in the
  // ecosystem picked a different one, so the scale lets the user say.
  STR_TAG_FIELD,
  STR_TAG_FIELD_INFO,
  STR_TF_NATIVE,
  STR_TF_NATIVE_SUB,
  STR_TF_NATIVE_NA,
  STR_TF_NATIVE_INFO,
  STR_TF_TAG,
  STR_TF_TAG_SUB,
  STR_TF_TAG_INFO,
  STR_TF_NFCID,
  STR_TF_NFCID_SUB,
  STR_TF_NFCID_INFO,
  STR_TF_CARDUIDS,
  STR_TF_CARDUIDS_SUB,
  STR_TF_CARDUIDS_INFO,
  // The extra fields menu the choice lives in
  STR_EF_LAST_DRIED,
  STR_EF_LAST_DRIED_INFO,
  STR_EF_PRESENT,
  STR_EF_MISSING,
  STR_EF_CREATE_ROW,
  // Shown while a list flow is loading the inventory, which blocks for
  // seconds on a large one.
  STR_LOADING_SPOOLS,
  STR_LOADING_FILTER,

  // Web interface. Prefixed STR_W_ so the block stays together and a web
  // string is recognisable at the call site.
  STR_W_NAV_STATUS,
  STR_W_NAV_BACKEND,
  STR_W_NAV_DRYING,
  STR_W_NAV_TAGS,
  STR_W_NAV_SETTINGS,
  STR_W_NAV_LOGS,
  STR_W_NAV_FIRMWARE,
  STR_W_DISCLAIMER,
  STR_W_SAVE,
  STR_W_SAVED,
  STR_W_ERROR,
  STR_W_DEFAULTS,
  STR_W_OFF_TITLE,
  STR_W_OFF_BODY,
  STR_W_OFF_WHERE,
  STR_W_OFF_PATH,
  STR_W_OFF_RELOAD,
  STR_W_BACK_STATUS,
  STR_W_C_NETWORK,
  STR_W_C_HARDWARE,
  STR_W_C_INVENTORY,
  STR_W_C_ACCESS,
  STR_W_C_DEVICE,
  STR_W_R_WIFI,
  STR_W_R_ADDRESS,
  STR_W_R_NAME,
  STR_W_R_GATEWAY,
  STR_W_R_SCALE,
  STR_W_R_NFC,
  STR_W_R_SD,
  STR_W_R_UPTIME,
  STR_W_R_BACKEND,
  STR_W_R_REACHABLE,
  STR_W_R_SCANS,
  STR_W_S_READY,
  STR_W_S_MISSING,
  STR_W_S_ON,
  STR_W_S_OFF,
  STR_W_S_YES,
  STR_W_S_NO,
  STR_W_S_NOWIFI,
  STR_W_ACCESS_NOTE,
  STR_W_RESTART,
  STR_W_RESTART_NOTE,
  STR_W_RESTART_ASK,
  STR_W_RESTARTING,
  STR_W_RESTART_WAIT,
  STR_W_RESTART_SD,
  STR_W_RESTART_LONG,
  STR_W_RESTART_GONE,
  STR_W_RELOAD,
  STR_W_C_BACKEND_ADDR,
  STR_W_HOST_LABEL,
  STR_W_HOST_HINT,
  STR_W_HOST_PORTHINT,
  STR_W_HOST_EMPTY,
  STR_W_HOST_HTTPS,
  STR_W_HOST_TESTING,
  STR_W_HOST_OK,
  STR_W_HOST_FAIL,
  STR_W_C_CREDS,
  STR_W_APIKEY,
  STR_W_DEVICE_CODE,
  STR_W_REGISTER,
  STR_W_SET,
  STR_W_UNSET,
  STR_W_NO_CREDS,
  STR_W_C_DRYING,
  STR_W_DRY_MATERIAL,
  STR_W_DRY_STORAGE,
  STR_W_DRY_SEALED,
  STR_W_DRY_DAYS,
  STR_W_DRY_MULT,
  STR_W_DRY_MULT_HINT,
  STR_W_C_DEVNAME,
  STR_W_DEVNAME_HINT,
  STR_W_DEVNAME_BAD,
  STR_W_DEVNAME_NOW,
  STR_W_C_LIMITS,
  STR_W_LIMIT_SPOOLS,
  STR_W_LIMIT_LOCS,
  STR_W_LIMIT_HINT,
  STR_W_LIMIT_WARN,
  STR_W_C_DISPLAY,
  STR_W_GAIN,
  STR_W_GAIN_HINT,
  STR_W_C_WRITETAG,
  STR_W_TAG_SPOOL,
  STR_W_TAG_PICK,
  STR_W_TAG_ONTAG,
  STR_W_TAG_WILLBE,
  STR_W_TAG_NOTAG,
  STR_W_TAG_ONREADER,
  STR_W_TAG_PICKFIRST,
  STR_W_TAG_BLANK,
  STR_W_TAG_UNKNOWN,
  STR_W_TAG_WRITE,
  STR_W_TAG_OVERWRITE,
  STR_W_TAG_MATCHES,
  STR_W_TAG_ERASE,
  STR_W_TAG_ERASE_ASK,
  STR_W_TAG_LINK,
  STR_W_TAG_RELINK,
  STR_W_TAG_QUEUED,
  STR_W_TAG_NOLIST,
  STR_W_TAG_SKU,
  STR_W_TAG_NOZZLE,
  STR_W_TAG_BED,
  STR_W_TAG_WEIGHT,
  STR_W_TAG_DIA,
  STR_W_TAG_LENGTH,
  STR_W_TAG_COMPARE,
  STR_W_C_LOGS,
  STR_W_LOG_VIEW,
  STR_W_LOG_DELETE,
  STR_W_LOG_DELETE_ASK,
  STR_W_LOG_NOSD,
  STR_W_LOG_NOSD_HINT,
  STR_W_LOG_EMPTY,
  STR_W_C_FIRMWARE,
  STR_W_FW_INSTALLED,
  STR_W_FW_FILE,
  STR_W_FW_FLASH,
  STR_W_FW_HINT,
  STR_W_FW_OK,
  STR_W_FW_RESTARTING,
  STR_W_FW_FAIL,
  STR_W_FW_RETRY,
  STR_W_FW_CHANNEL,
  STR_W_FW_CH_STABLE,
  STR_W_FW_CH_PRE,
  STR_W_FW_LATEST,
  STR_W_FW_CHECK,
  STR_W_FW_CHECKING,
  STR_W_FW_UPTODATE,
  STR_W_FW_AVAIL,
  STR_W_FW_INSTALL,
  STR_W_FW_INSTALLING,
  STR_W_FW_NOWIFI,
  STR_W_FW_BUSY,
  STR_W_FW_CHECK_FAIL,
  STR_W_FW_GH_HINT,
  STR_W_FW_RELEASED,
  STR_W_FW_SINCE,
  STR_W_FW_NOTES,
  STR_W_FW_WHATSNEW,
  STR_W_FW_UNPUBLISHED,
  STR_W_FW_UNKNOWN,
  STR_W_FW_HIDE,
  STR_W_FW_CONFIRM,
  STR_W_FW_REBOOTS,
  STR_W_FW_OLDER,
  STR_W_FW_DOWNGRADE,
  STR_W_FW_DOWNWARN,
  STR_W_R_WEIGHT,
  STR_W_LOAD_FAIL,
  STR_W_LOG_NOTE,
  STR_W_C_SESSION,
  STR_W_SESSION_NOTE,
  STR_W_SESSION_EMPTY,
  STR_W_SESSION_REFRESH,
  STR_W_SESSION_BUSY,
  STR_W_SESSION_UPDATED,
  STR_W_SESSION_LINES,
  STR_W_SESSION_PAUSED,
  STR_W_SESSION_NEW,
  STR_W_SESSION_COPY,
  STR_W_SESSION_COPIED,
  STR_W_SESSION_COPYFAIL,
  STR_W_TAG_NOTE,
  STR_W_TAG_SIZES,
  STR_W_FM_SETUP,
  STR_W_BB_SETUP,
  STR_OTA_KEEP_POWER,
  STR_W_KOFI,
  STR_SP_LOCKED_TITLE,
  STR_SP_LOCKED_INFO,
  STR_SP_WEB_OFF,
  STR_SP_CLEAR,
  STR_SP_CLEAR_ASK,
  STR_W_LOG_DELETE_ALL,
  STR_W_LOG_DELETE_ALL_ASK,
  STR_W_LOG_COUNT,
  STR_W_LOG_COUNT_ONE,
  STR_W_LOG_DELETE_ALL_ASK_ONE,
  STR_TZ_TITLE,
  STR_TZ_HINT,

  // FilaMan fields: what the scale writes, and what it leaves to the Bambu
  // Lab plugin
  STR_FLM_FIELDS,
  STR_FLM_FIELDS_SUB,
  STR_FLM_FIELDS_INFO,
  STR_FLM_TAGFIELD,
  STR_FLM_TAGFIELD_INFO,
  STR_FLM_BTAGS,
  STR_FLM_BTAGS_SUB,
  STR_FLM_BTAGS_INFO,
  STR_FLM_EXTID,
  STR_FLM_EXTID_SUB,
  STR_FLM_EXTID_INFO,
  STR_TAG_FOUND_DUP,

  // Device name: the whole name rather than a label with ".local" nailed on,
  // and what the network makes of it
  STR_W_R_MDNS,
  STR_W_DEVNAME_ALSO,
  STR_W_DEVNAME_DNS_WAIT,
  STR_W_DEVNAME_DNS_OK,
  STR_W_DEVNAME_DNS_OTHER,
  STR_W_DEVNAME_DNS_NONE,
  STR_W_MDNS,
  STR_W_MDNS_HINT,

  // Spool status (FilaMan). Six fixed ids on the server, no CRUD endpoint,
  // so the labels are static here. Id 6 reuses STR_ARCHIVED.
  STR_STATUS_TITLE,
  STR_STATUS_NEW,
  STR_STATUS_OPENED,
  STR_STATUS_DRYING,
  STR_STATUS_ACTIVE,
  STR_STATUS_EMPTY,
  STR_STATUS_UNKNOWN,

  // Writing a tag. The remote trigger offers the write next to the link, the
  // device asks after a link of its own, and the results come back as ids
  // because tag_write.cpp cannot include lang.h - T() collides with
  // ArduinoJson's template parameter.
  STR_REMOTE_LINK_WRITE,
  STR_REMOTE_LINK_Q_WRITE,
  STR_TW_ASK_TITLE,
  STR_TW_ASK_HINT,
  STR_TW_BTN_WRITE,
  STR_TW_BTN_SKIP,
  STR_TW_OK,
  STR_TW_ERR_NO_TAG,
  STR_TW_ERR_NOT_NTAG,
  STR_TW_ERR_BACKEND,
  STR_TW_ERR_SPACE,
  STR_TW_ERR_WRITE,
  STR_FLM_REMOTE_WRITE,
  STR_FLM_REMOTE_WRITE_SUB,
  STR_FLM_REMOTE_WRITE_INFO,
  STR_W_TAG_TOOSMALL,
  // Results of a write or an erase, shown as their own modal: the status line
  // is repainted by the NFC poll later in the same loop pass, so anything put
  // there is gone before it can be read.
  STR_TW_FAILED,
  STR_TW_OK_INFO,
  STR_TW_ERASE_ASK_TITLE,
  STR_TW_ERASE_ASK_HINT,
  STR_TW_BTN_ERASE,
  STR_TW_BTN_KEEP,
  STR_TW_ERASED,
  STR_TW_ERASED_INFO,
  STR_TW_ERASE_FAILED,
  STR_BTN_OK,

  // A device screen that points at a web page opens the switch that page
  // needs and says so. The web footer names the same menu on every page, so
  // the line on the device stays short enough for one row at font 12 - and
  // it spells the path with ">" rather than the entity the web strings use.
  STR_WEB_GATE_OPENED,
  STR_W_FOOT_GATE_OFF,
  STR_W_FOOT_GATE_ALL,

  // Replaces the archive button on a spool that is already archived. Carries
  // the weight in its subtitle, so the button says what it will write.
  // The backend options, mirrored in the browser from the one registry.
  // Appended rather than grouped with the other web strings: the array in
  // lang.cpp is positional, so inserting in the middle moves every entry
  // after it - and this table gets appended to from two branches at once.
  STR_W_LOADING,
  STR_W_ON_DEVICE,
  STR_W_NO_OPTIONS,
  STR_W_C_BACKEND,
  STR_W_BACKEND_NOTE,
  STR_W_BACKEND_ASK,

  // Waking on load. Documented in user_options.h from the day it was written
  // and never switchable - loadPrefs() read it, display_power.cpp acted on it,
  // and nothing ever wrote it.
  STR_W_WAKE,
  STR_W_WAKE_HINT,

  // The scale saying what it actually knows. A calibration taken while the ADC
  // was off the bus stores a factor built from -1 samples, and until now the
  // only way back was erasing NVS.
  STR_CAL_RESET_CONFIRM,
  STR_CAL_RANGE_ERR,
  STR_CAL_IMPLAUSIBLE,
  STR_W_R_I2C,
  STR_W_RESCAN,

  // Writing a tag after a link. Backend independent: what goes on a tag is an
  // agreement between the tag and whoever reads it, and no backend sees it.
  STR_TW_OPT_ASK,
  STR_TW_OPT_ASK_INFO,
  STR_TW_OPT_FMT,
  STR_TW_OPT_FMT_INFO,
  STR_TW_FMT_OPENSPOOL,
  STR_TW_FMT_FILAMAN,
  STR_TW_FMT_ACE,
  STR_W_TAGOPT_NOTE,
  STR_W_LOG_DOWNLOAD,
  // Same in both languages: it labels a 68px button and "Kalibrierung
  // zuruecksetzen" does not fit on one.
  // Shown at the top of the link list when nothing matched the tag's material
  // and the filter was dropped to keep the list from being empty.
  STR_LIST_MAT_IGNORED,
  // The tag disagrees with the spool it is bound to. The hint carries one %s,
  // which is both sides of the comparison already laid out over two lines.
  STR_TW_OPT_MISM,
  STR_TW_OPT_MISM_SUB,
  STR_TW_OPT_MISM_INFO,
  STR_TW_MISM_TITLE,
  STR_TW_MISM_HINT,
  STR_TW_BTN_REWRITE,
  STR_TW_MISM_TAG,
  STR_TW_MISM_SERVER,
  // The tag page says in German what tag_write.cpp reports in English. That
  // file cannot reach lang.h - T() collides with ArduinoJson's template
  // parameter - so it hands out the parts and page_tags.cpp assembles them.
  STR_W_TW_WRITING,
  STR_W_TW_ERASING,
  STR_W_TW_WROTE,
  STR_W_TW_LINKED,
  STR_W_TW_LINKED_NOTE,
  STR_W_TW_LINK_FAIL,
  STR_W_TW_ERASED,
  STR_W_TW_ERASE_FAIL,
  STR_W_TAG_KIND_MIFARE,
  STR_W_TAG_KIND_NTAG,
  STR_W_TAG_KIND_BYTES,
  // What the unlink is about to clear, listed by name.
  STR_UNLINK_SOURCES,
  // Writing after a link: off, ask, or straight away.
  STR_TW_MODE_OFF,
  STR_TW_MODE_ASK,
  STR_TW_MODE_ALWAYS,

  // Hardware self diagnosis. One banner string, one title and one body per
  // finding - the banner has to fit a 480 px strip, the body explains the
  // cause and names the wire to look at.
  STR_DIAG_TAP,
  STR_DIAG_BTN_LATER,
  STR_DIAG_BTN_RECHECK,
  STR_DIAG_BUS_EMPTY_BANNER,
  STR_DIAG_BUS_EMPTY_TITLE,
  STR_DIAG_BUS_EMPTY_TEXT,
  STR_DIAG_NAU_MISSING_BANNER,
  STR_DIAG_NAU_MISSING_TITLE,
  STR_DIAG_NAU_MISSING_TEXT,
  STR_DIAG_PN532_MISSING_BANNER,
  STR_DIAG_PN532_MISSING_TITLE,
  STR_DIAG_PN532_MISSING_TEXT,
  STR_DIAG_PN532_MUTE_BANNER,
  STR_DIAG_PN532_MUTE_TITLE,
  STR_DIAG_PN532_MUTE_TEXT,
  STR_DIAG_UNCAL_BANNER,
  STR_DIAG_UNCAL_TITLE,
  STR_DIAG_UNCAL_TEXT,
  STR_DIAG_INVERTED_BANNER,
  STR_DIAG_INVERTED_TITLE,
  STR_DIAG_INVERTED_TEXT,
  STR_DIAG_NOISY_BANNER,
  STR_DIAG_NOISY_TITLE,
  STR_DIAG_NOISY_TEXT,
  // The full instruction behind the "?" on the calibration screen. The screen
  // itself has room for one line and a numpad, not for four steps.
  STR_CAL_HELP_TITLE,
  STR_CAL_HELP_TEXT,
  // The same finding on the status page in the browser.
  STR_W_R_DIAG,
  STR_W_S_DIAG_OK,

  // ---- PN532 reset line, the optional hardware modification ----
  STR_NFCRST_HINT_TITLE,
  STR_NFCRST_HINT_TEXT,
  STR_NFCRST_LATER,
  STR_NFCRST_NEVER,
  STR_NFCRST_ROW,
  STR_NFCRST_ROW_SUB,
  STR_NFCRST_ROW_DONE,
  STR_NFCRST_OK_TITLE,
  STR_NFCRST_OK_TEXT,
  STR_NFCRST_FAIL_TITLE,
  STR_NFCRST_FAIL_TEXT,

  // Copying the chip's hardware uid into extra.rfid_tag, for Happy Hare
  STR_HW_UID_WRITE,
  STR_HW_UID_WRITE_SUB,
  STR_HW_UID_WRITE_INFO,

  // A link that had to go somewhere else than the selected source
  STR_TF_NOREL_TITLE,
  STR_TF_NOREL_TEXT,

  // Asking for the tag on the other flange right after a link
  STR_TAG2_ASK,
  STR_TAG2_ASK_SUB,
  STR_TAG2_ASK_INFO,
  STR_TAG2_TITLE,
  STR_TAG2_PROMPT,
  STR_TAG2_CLOSES_IN,
  STR_TAG2_BTN_DONE,
  STR_TAG2_LINKED,

  // A device built without a load cell: the switch, what the home screen says
  // in its place, and how the other two interfaces name the state.
  STR_NO_SCALE,
  STR_SCALE_FITTED,
  STR_SCALE_FITTED_INFO,
  STR_TILE_SCALE_SUB_OFF,
  STR_W_SCALE_FITTED,
  STR_W_SCALE_FITTED_HINT,
  STR_W_S_SCALE_OFF,

  // The web interface's lock: a numeric password for the two writing gates,
  // typed on the device, asked for by the browser. And the two refusals a
  // browser can run into on the way in.
  STR_WEB_PASS,
  STR_WEB_PASS_SET,
  STR_WEB_PASS_UNSET,
  STR_WEB_PASS_INFO,
  STR_WEB_PASS_TITLE,
  STR_WEB_PASS_HINT,
  STR_W_R_PASSWORD,
  STR_W_S_SET,
  STR_W_S_NOTSET,
  STR_W_PASS_NOTE,
  STR_W_AUTH_NEEDED,
  STR_W_BAD_HOST,
  STR_W_BAD_ORIGIN,

  // The address test's result line. "%d spools" used to be English on both
  // sides.
  STR_SPOOLS_COUNT,

  // The second tag's outcome, said in a modal because the status line is
  // repainted by the NFC poll a moment later - and the offer to move a tag
  // that another spool holds.
  STR_TAG2_LINKED_INFO,
  STR_TAG2_FAILED,
  STR_TAGMOVE_HINT,
  STR_TAGMOVE_BTN,
  STR_TAGMOVE_FAILED,
  STR_TAGMOVE_FROM,
  STR_TAGMOVE_TO,

  // Format strings that were literals in the screens: minutes on the display
  // screen, days in the drying table, the fresh weight in the spool lists.
  STR_MINUTES_FMT,
  STR_DAYS_ABBR_FMT,
  STR_NEW_SPOOL_WEIGHT_FMT,
  STR_LBL_DIFF_CAP,           // zone 4, the scale-minus-backend difference

  // Web: the styled file input on the firmware page, and the access card's
  // name for the maintenance gate.
  STR_W_FW_CHOOSE,
  STR_W_FW_NOFILE,
  STR_W_R_MAINT_GATE,

  // The AMS question's third answer, and the AMS view in window mode.
  STR_AMS_BTN_VIEW,
  STR_AMSV_WINDOW_HEAD,
  STR_AMSV_BTN_WINDOW,
  STR_W_HOST_SAVED_ONLY,      // the address took, the test could not run
  STR_BTN_WIFI_CHANGE,
  STR_BTN_WIFI_PORTAL,        // WiFi setup by phone: button, screen, page
  STR_PORTAL_TITLE,
  STR_PORTAL_STEP_JOIN,
  STR_PORTAL_STEP_OPEN,
  STR_PORTAL_NET_FMT,
  STR_PORTAL_PASS_FMT,
  STR_PORTAL_OPENS_ITSELF,
  STR_PORTAL_ANDROID_HINT,
  STR_PORTAL_WAITING,
  STR_PORTAL_RECEIVED,
  STR_PORTAL_START_FAILED,
  STR_PORTAL_PAGE_INTRO,
  STR_PORTAL_PAGE_NETWORK,
  STR_PORTAL_PAGE_CHOOSE,
  STR_PORTAL_PAGE_OTHER,
  STR_PORTAL_PAGE_PASS,
  STR_PORTAL_PAGE_SUBMIT,
  STR_PORTAL_PAGE_DONE,
  STR_PORTAL_PAGE_ERR_SSID,
  STR_PORTAL_PAGE_ERR_PASS,
  STR_BB_KEY_MISSING,         // address test: BamBuddy answers, no key yet
  STR_BB_KEY_REJECTED,

  // The AMS view's info mode, and the detail card behind a bay.
  STR_AMSV_INFO,
  STR_AMSV_INFO_HINT,
  STR_AMSV_EXT_NO_PICK,
  STR_AMSD_BAY,               // "%s - bay %d", the unit name and the tray
  STR_AMSD_REMAINING,
  STR_AMSD_OF,                // "%s of %s", two weights already formatted
  STR_AMSD_NO_WEIGHT,
  STR_AMSD_NO_SPOOL,
  STR_AMSD_LOADING,
  STR_AMSD_FAIL,
  STR_AMSD_BACKUP,            // "Backup %s", a bay label
  STR_AMSD_DRIED_Q,           // confirm: record today's drying for this bay
  STR_AMSD_SAVING,
  STR_AMSD_WRITE_FAIL,
  // The main screen and More Info spelled this caption out as the literal
  // "Material", which reads the same in German and English and so never needed
  // the table. It is not a French word, so in French it stood out as the one
  // untranslated label on the busiest screen. Appended here rather than filed
  // with the other main screen labels: the table is positional.
  STR_LBL_MATERIAL,
  // The same story for these: each was a literal because German and English
  // happen to agree on it, and French does not. The number pads still compare
  // their keys against "DEL"; only the label on the key comes from here.
  STR_LBL_STATUS,             // status chip caption (More Info, AMS bay card)
  STR_WIFI_ROW_STATUS,        // WiFi info row
  STR_WIFI_ROW_GATEWAY,       // WiFi info and WiFi connected rows
  STR_IP_BAR_NAME,            // IP bar mode that shows the device name
  STR_SERVER_TITLE,           // "%s Server": backend address screen title
  STR_BACKEND_UUID,           // "%s UUID": More Info caption
  STR_LANG_SCREEN_TITLE,      // language screen title
  STR_KEY_DEL,                // delete key of the number pads
  STR_AMSD_DRIED_Q_ALL,       // confirm, when the whole unit is on offer too
  STR_AMSD_DRIED_ALL,         // "All %d spools in %s", count and unit name
  STR_AMSD_DRIED_ONE,         // the single-spool answer beside it
  STR_AMSD_BATCH_RUNNING,     // "Saving %d spools ...", count
  STR_AMSD_BATCH_DONE,        // "%d of %d saved", saved and total
  STR_AMSV_DRYING_MIN,        // "Drying %d min" - a cycle without a target temperature
  STR_AMSV_DRYING,            // "Drying" - neither figure reported
  STR_AMSD_TYPE_CONFLICT,     // "Printer reports %s - ...", the printer's material
  STR_W_SNAPMAKER_HINT,       // what it costs and why it is off
  STR_PART_HINT_TITLE,        // device popup: the old partition table
  STR_PART_HINT_TEXT,
  STR_W_R_LAYOUT,             // status page, hardware card
  STR_W_S_LAYOUT_NEW,         // pill: "current"
  STR_W_S_LAYOUT_OLD,         // pill: "outdated"
  STR_W_S_LAYOUT_OLD_HINT,    // the line under the rows on the old table
  STR_W_R_FIRMWARE,
  STR_W_S_MB_OF,              // "%s of %s MB"
  STR_W_R_DATA_AREA,
  STR_W_S_DATA_UNUSED,        // "%s MB, not used yet"
  STR_W_S_NONE,
  STR_W_R_COREDUMP,
  STR_LINK_NO_CONNECTION,     // status line: the link request never got an answer
  STR_UNLINK_NO_CONNECTION,   // status line: the unlink never reached the server
  STR_NO_CONNECTION,          // weight line and id entry: the server did not answer
  STR_NO_CONNECTION_TO,       // status line, with the backend's name in it
  STR_SERVER_DOWN_TITLE,      // popup after an action found no server
  STR_SERVER_DOWN_TEXT,

  STR_W_R_LOGDEST,   // where the lines are kept
  STR_W_S_DEST_OFF,
  STR_W_S_DEST_SD,
  STR_W_S_DEST_INT,
  STR_W_R_LOGLVL,   // how much of it is kept
  STR_W_S_LVL_MIN,
  STR_W_S_LVL_NORM,
  STR_W_S_LVL_VERB,
  STR_W_LOG_INTERNAL,   // the ring in flash, in the file list
  STR_W_LOG_LINES_OF,
  STR_W_LOG_SRC_ALL,   // filter above the list
  STR_W_LOG_INT_NONE,
  STR_W_LOG_INT_NOTE,

  // The link flow's spool list, when it was handed out by the list cache
  STR_LIST_SPOOL_CHANGED,     // on top of a list rebuilt because a tapped spool had changed
  STR_LIST_AS_OF,             // under such a list: the clock time it was loaded, %02d:%02d
  STR_LIST_RELOAD,            // and the button beside it
  STR_TW_BUSY_WRITE,          // the card that stands while a tag is being written
  STR_TW_BUSY_ERASE,          // the same while it is being erased
  STR_TW_BUSY_HINT,           // below either: the spool has to stay where it is

  // Tag page in the browser: a MIFARE tag, and the spool the scale shows
  STR_W_TAG_NOREC,            // a MIFARE tag that is neither Bambu's nor Snapmaker's
  STR_W_TAG_TRAY,             // row caption, Bambu's tray UUID
  STR_W_TAG_ONSCALE,          // title of the middle card
  STR_W_TAG_NOSPOOL,          // that card when the scale shows no spool

  // Tag view on the device, from the NFC chip in the header
  STR_TV_TITLE,               // header of the card
  STR_TV_UID,                 // caption
  STR_TV_CHIP,                // caption over NTAG215, 496 bytes
  STR_TV_FMT_BLANK,           // the format cell of a blank NTAG
  STR_TV_FMT_UNKNOWN,         // of an NTAG holding something unreadable
  STR_TV_FMT_NONE,            // of a MIFARE tag that is neither Bambu's nor Snapmaker's
  STR_TV_BLANK_NOTE,          // in place of the fields, blank NTAG
  STR_TV_PLACE,               // the whole card, no tag on the reader
  STR_TV_READER_DOWN,         // the whole card, reader not answering
  STR_TV_WRITE,               // button, %d = spool id
  STR_TV_NOSPOOL,             // the same button, disabled: no spool to write
  STR_TV_TOOSMALL,            // disabled: the record does not fit
  STR_TV_ERASE_TITLE,         // the question behind the erase button
  STR_TV_ERASE_HINT,          // and its consequence

  // Tag page in the browser: linking the tag on the reader without writing it
  STR_W_TAG_LINKONLY,         // the button
  STR_W_TAG_RO_LINK,          // the note under the buttons for a read-only tag
  STR_W_TL_ASK_REPLACE,       // the spool has another tag, this one takes its place; %d, %s
  STR_W_TL_ASK_ADD,           // the same where both stay bound; %d, %s
  STR_W_TL_REFUSED,           // the request was not taken
  STR_W_TL_BUSY,              // %d = spool
  STR_W_TL_OK,                // %d = spool
  STR_W_TL_ALREADY,           // %d = spool
  STR_W_TL_HELD,              // %d = the spool that holds the tag
  STR_W_TL_CHANGED,           // another tag on the reader by the time it ran
  STR_W_TL_FAILED,            // the server answered no
  STR_COPY_CARD_TEMPLATE,     // copy confirmation: %s vendor, %d template spool id
  STR_COPY_CARD_WEIGHT,       // copy confirmation: %.0f net on the scale, %.0f empty spool
  STR_COPY_CARD_CREATE,       // copy confirmation: the confirming button

  // Bluetooth: the Connection tile, the screen behind it, the device scan
  STR_BT_TITLE,               // tile and screen title
  STR_BT_SWITCH,              // the master switch row
  STR_BT_SWITCH_SUB,          // what on means
  STR_BT_SCANNING,            // the loading overlay
  STR_BT_NONE_FOUND,          // after a scan that saw nothing
  STR_BT_UNNAMED,             // a device that did not say its name
  STR_BT_INIT_FAILED,         // the stack could not start
  STR_BT_HELP,                // the ? on the screen
  STR_BT_DEVICES,             // the row into the list, and the list's title
  STR_BT_DEVICES_NONE_YET,    // the row before the first scan
  STR_BT_DEVICES_FMT,         // %d = devices the last scan saw
  STR_BT_SIG_STRONG,          // signal in words, three steps
  STR_BT_SIG_MEDIUM,
  STR_BT_SIG_WEAK,
  STR_BT_CARD_ADDRESS,        // the card's lines
  STR_BT_CARD_SIGNAL,
  STR_BT_CLOSE,               // the card's way out
  STR_BT_CARD_USE_PRINTER,    // the card's action: make this the printer
  STR_BT_CARD_IS_PRINTER,     // the card's role line
  STR_BT_CARD_FORGET_PRINTER, // the card's action when it is the printer

  // The label printer: its screen, its rows, what a print came back with
  STR_PRN_TITLE,              // row on the Bluetooth screen, the screen, popups
  STR_PRN_NONE,               // the row's subtitle without a printer
  STR_PRN_DEVICE,             // the device row
  STR_PRN_DEVICE_NONE,        // its subtitle without a printer
  STR_PRN_MODEL,
  STR_PRN_EXPERIMENTAL,       // after a model nobody printed on yet
  STR_PRN_MEDIA,              // the label stock row
  STR_PRN_MEDIA_FMT,          // %u x %u mm
  STR_PRN_TEST,
  STR_PRN_TEST_SUB,
  STR_PRN_FORGET,
  STR_PRN_OK,
  STR_PRN_ERR_NO_PRINTER,
  STR_PRN_ERR_RASTER,
  STR_PRN_ERR_TOO_WIDE,
  STR_PRN_ERR_MEDIA,
  STR_PRN_ERR_BLE_OFF,
  STR_PRN_ERR_CONNECT,
  STR_PRN_ERR_NOT_PRINTER,
  STR_PRN_ERR_STUCK,
  STR_PRN_ERR_WRITE,
  STR_PRN_HELP,               // the ? on the printer screen

  // The printer page in the browser
  STR_W_NAV_PRINTER,          // the tab
  STR_W_P_BLE_HINT,           // under the master switch
  STR_W_P_SUPPORTED_HINT,
  STR_W_P_DEVICES,            // the device list's label
  STR_BT_SCAN_WEB,            // the scan button
  STR_W_P_SCAN_HINT,
  STR_W_P_MEDIA_HINT,         // which way the two numbers go
  STR_W_P_TEST_HINT,
  STR_W_P_LAST_TEST,
  STR_W_P_QUEUED,             // a route's answer when the scale took the job
  STR_PRN_LABEL_PRINT,        // the button in the More info header
  STR_PRN_ERR_NO_SPOOL,       // pressed with nothing the backend knows on the pad
  // The captions on a printed label, short: the lines are 16 px on a 40 mm roll
  STR_LBL_L_COLOR,

  // The print card, while the raster is drawn
  STR_PRN_PH_RENDER,
  STR_PRN_PH_FIND,
  STR_PRN_PH_CONNECT,
  STR_PRN_PH_SEND,
  STR_PRN_PH_AWAIT,
  // Result card titles
  STR_PRN_DONE_TITLE,
  STR_PRN_DONE_MSG,
  STR_PRN_UNCONF_TITLE,
  STR_PRN_UNCONF_MSG,
  STR_PRN_FAIL_TITLE,
  // Below the device list while it hides the nameless ones
  STR_BT_FILTER_NOTE,
  STR_BT_SHOW_ALL_FMT,
  STR_BT_SHOW_NAMED,

  // The info screen's fifth code, the manual
  STR_QR_DOCS_TITLE,
  STR_QR_DOCS_DESC,

  // Tag page: Simon's cards, translated
  STR_W_C_ONSCALE,
  STR_W_TAG_BADGE_TAG,
  STR_W_TAG_PREVIEW,
  STR_W_TAG_NOTLINKED,
  STR_W_TAG_SPOOLID,
  STR_W_TAG_PROTO,
  STR_W_TAG_RAW,
  STR_W_TAG_RAW_TITLE,
  STR_W_COPY,
  STR_W_COPIED,
  // Tag page: status while writing
  STR_W_TW_BUSY_BTN,
  STR_W_TW_KEEP,
  STR_W_TW_RETRY,
  // Tag page: the second tag, driving the scale's own flow
  STR_W_T2_OFFER,
  STR_W_T2_OFFER_HINT,
  STR_W_T2_START,
  STR_W_T2_DONE_BTN,
  STR_W_T2_WAIT,
  STR_W_T2_WAIT_HINT,
  STR_W_T2_LEFT,
  STR_W_T2_LINKING,
  STR_W_T2_OK,
  STR_W_T2_OK_HINT,
  STR_W_T2_FAIL,
  STR_W_T2_EXPIRED,
  // Tag page: the scale's write question, answered here
  STR_W_ASK_WRITE,
  STR_W_ASK_OVER_TITLE,
  STR_W_ASK_OVER,
  STR_W_ASK_YES_OVER,
  STR_W_ASK_YES_WRITE,
  // Tag page: a write the scale did not take
  STR_W_TW_REFUSED,
  // Label: the date line, and the test label
  STR_LBL_L_FIRST,
  STR_LBL_L_ADDED,
  STR_LBL_TEST_BAND,
  STR_LBL_TEST_DONATE,
  // Extra fields screen: the verdict at the top
  STR_EF_HEAD_OK,
  STR_EF_HEAD_MISSING,
  STR_EF_BTN_CREATE,
  STR_EF_NATIVE_SUB,
  // The old partition table: an update that no longer fits
  STR_PART_HINT_BLOCKED,
  STR_PART_HINT_LATER,
  STR_PART_HINT_QR,
  STR_GH_OTA_TOO_BIG,
  // Firmware page: the upload with its own progress
  STR_W_FW_UPLOADING,
  STR_W_FW_TOOBIG,
  STR_PART_HINT_ERASE,
  STR_INIT_W_FAIL_TEXT,
  // Empty spool weight, weighed or typed in (issue #40)
  STR_TARE_ENTER_TITLE,
  STR_TARE_ENTER_REST,
  STR_TARE_ENTER_RANGE,
  STR_TARE_ENTER_OVER,
  // What else a Bambu tag says, on the tag card and the tags page
  STR_W_TAG_DRY,
  STR_W_TAG_CODE,
  STR_W_TAG_COLOR2,
  // The Bambu catalog's card on the tags page
  STR_W_BCAT_TITLE,
  STR_W_BCAT_NONE,
  STR_W_BCAT_STATE,
  STR_W_BCAT_BUSY,
  STR_W_BCAT_FAIL,
  STR_W_BCAT_LOAD,
  STR_W_BCAT_UPDATE,
  STR_W_BCAT_NOTE,
  STR_W_BCAT_UNCHANGED,
  // https to the backend
  STR_W_TLS_INSECURE,
  STR_W_TLS_INSECURE_HINT,
  STR_W_TLS_KEEP,
  STR_W_TLS_KEEP_HINT,
  // The address screen on the device
  STR_SP_HTTPS_TITLE,
  // The printer page's print position card, and the calibration page
  STR_W_P_CAL_TITLE,
  STR_W_P_CAL_ROLL,
  STR_W_P_CAL_LEFT,
  STR_W_P_CAL_CENTER,
  STR_W_P_CAL_RIGHT,
  STR_W_P_CAL_OFFSET,
  STR_W_P_CAL_PRINT,
  STR_W_P_CAL_HINT,
  STR_LBL_CAL_EDGE,
  STR_W_P_CAL_HINT2,
  // The print position screen on the device
  STR_PRN_OFFSET_HINT,
  STR_PRN_OFFSET_HELP,
  // Thermal labels and the dryer
  STR_PRN_HEAT_SHORT,
  STR_PRN_HEAT_HELP,
  // A Bambu tag that does not describe the spool it is linked to
  STR_LINK_MISMATCH_TITLE,
  STR_BTN_LINK_ANYWAY,
  STR_TAG_MISMATCH_STATUS,
  STR_W_TL_MISMATCH,
  STR_TAG_VIEW_SPOOL,
  STR_W_NAV_THEME,
  STR_W_C_THEME,
  STR_W_THEME_HINT,
  STR_W_THEME_DARK,
  STR_W_THEME_LIGHT,
  STR_W_THEME_ACTIVE,
  STR_W_THEME_APPLY,
  STR_W_THEME_LATER,
  STR_W_THEME_RESTARTING,
  STR_W_THEME_SPOOLMAN_DARK,
  STR_W_THEME_SPOOLMAN_LIGHT,
  STR_W_THEME_FILAMAN_DARK,
  STR_W_THEME_FILAMAN_LIGHT,
  STR_W_THEME_FOLLOW_H,
  STR_W_THEME_FOLLOW,
  STR_W_THEME_FOLLOW_HINT,
  STR_W_THEME_AFTER,
  STR_W_THEME_OWN_H,
  STR_W_THEME_OWN_HINT,
  STR_W_THEME_ACCENT,
  STR_W_THEME_ACCENT_HINT,
  STR_W_THEME_TONE,
  STR_W_THEME_TONE_HINT,
  STR_W_THEME_SCHEME_OWN,
  STR_W_THEME_OWN_COLOUR,
  STR_W_THEME_HUE,
  STR_W_THEME_STRENGTH,
  STR_W_THEME_STRENGTH_HINT,
  STR_W_THEME_PREVIEW,
  STR_W_THEME_RESET,
  STR_W_THEME_ON_BG,
  STR_W_THEME_PLUS_OWN,
  STR_W_COL_ORANGE,
  STR_W_COL_PINK,
  STR_W_COL_BLUE,
  STR_W_COL_VIOLET,
  STR_W_COL_YELLOW,
  STR_W_COL_PETROL,
  STR_W_COL_RED,
  STR_W_COL_GREEN,
  STR_W_COL_SAND,
  STR_W_THEME_LIGHT_NOTE,
  STR_TAG_ON_FILAMENT,
  STR_SM_AUTH_MISSING,
  STR_SM_AUTH_REJECTED,
  STR_W_SM_AUTH_HINT,
  STR_W_SM_AUTH_KIND,
  STR_W_SM_AUTH_NONE,
  STR_W_SM_AUTH_KEY,
  STR_W_SM_AUTH_BEARER,
  STR_W_SM_AUTH_BASIC,
  STR_W_SM_USER,
  STR_W_SM_SECRET,
  STR_W_SM_AUTH_PLAIN,
  STR_W_THEME_WEB_H,
  STR_W_THEME_WEB_OS,
  STR_W_THEME_WEB_OS_HINT,
  STR_W_SM_SECRET_LONG,
  STR_W_SM_AUTH_REBIND,
  STR_W_THEME_TEXT_ADJUSTED,
  STR_W_BACKEND_THEME_NOTE,
  STR_THEME_RESET_OWN,
  STR_THEME_RESET_OWN_SUB,
  STR_W_THEME_UNSAVED,
  STR_AMS_MAIN_ASSIGN,
  STR_W_C_SHOT,
  STR_W_SHOT_NOTE,
  STR_W_SHOT_TAKE,
  STR_W_SHOT_BUSY,
  STR_W_SHOT_SAVE_ALL,
  STR_W_SHOT_DROP_ALL,
  STR_W_SHOT_AT_WEB,
  STR_W_SHOT_AT_PANEL,
  STR_W_SHOT_FAIL,
  STR_W_SHOT_EMPTY,
  STR_TAGNEW_SEARCHING,
  STR_TAGNEW_FOUND,
  STR_TAGNEW_FROM_DB,
  STR_TAGNEW_FROM_TAG,
  STR_TAGNEW_BAMBUDDY,
  STR_TAGNEW_NEEDS_CATALOG,
  STR_TAGNEW_FAILED,
  STR_TAGNEW_CREATING,
  STR_TAGNEW_CREATE_FAIL,
  STR_TAGNEW_FILAMENT_ONLY,
  STR_TAGNEW_OK_BOTH,
  STR_TAGNEW_SPOOL_UNSURE,
  STR_W_THEME_PRESETS,
  STR_W_THEME_PRESETS_HINT,
  STR_W_THEME_BAMBUDDY_DARK,
  STR_W_THEME_BAMBUDDY_LIGHT,
  STR_TAGNEW_PRICE_BTN,
  STR_PRICE_PAD_TITLE,
  STR_PRICE_PAD_INFO,
  STR_TAGNEW_PRICE_LOST,
  STR_DBPICK_BTN,
  STR_DBPICK_LOADING,
  STR_DBPICK_MAKER_TITLE,
  STR_DBPICK_OWNED,
  STR_DBPICK_OTHER_MAKERS,
  STR_DBPICK_NOT_LISTED,
  STR_DBPICK_COLOR_TITLE,
  STR_DBPICK_ALL,
  STR_DBPICK_FAM_RED,
  STR_DBPICK_FAM_ORANGE,
  STR_DBPICK_FAM_YELLOW,
  STR_DBPICK_FAM_GREEN,
  STR_DBPICK_FAM_BLUE,
  STR_DBPICK_FAM_PURPLE,
  STR_DBPICK_FAM_PINK,
  STR_DBPICK_FAM_BROWN,
  STR_DBPICK_FAM_BLACK,
  STR_DBPICK_FAM_GREY,
  STR_DBPICK_FAM_WHITE,
  STR_DBPICK_FAM_MULTI,
  STR_DBPICK_FAM_CLEAR,
  STR_DBPICK_SIZE_TITLE,
  STR_DBPICK_NEEDS_NEWER,
  STR_DBPICK_FAILED,
  STR_DBPICK_EMPTY,
  STR_DBPICK_LINE_TITLE,
  STR_DBPICK_LINE_OTHER,
  STR_DBPICK_PICK_LETTER,
  STR_DBPICK_FM_NO_PLUGIN,
  STR_TAGNEW_FROM_FDB,
  STR_TAGDB_TITLE,
  STR_TAGDB_TAG,
  STR_TAGDB_DB,
  STR_TAGDB_COLOR,
  STR_TAGDB_NOZZLE_MIN,
  STR_TAGDB_NOZZLE_MAX,
  STR_TAGDB_WEIGHT,
  STR_TAGDB_KEEP,
  STR_TAGDB_TAKE,
  STR_TAGNEW_TAG_PLUS_DB,
  STR_DBPICK_CORE_TITLE,
  STR_DBPICK_CORE_NONE,
  STR_BB_DRIED_NATIVE,
  STR_BB_DRIED_NATIVE_SUB,
  STR_BB_DRIED_OLDER_ONLY,
  STR_PRN_ERR_NOT_NIIMBOT,
  STR_PRN_ERR_COVER,
  STR_PRN_ERR_NO_PAPER,
  STR_PRN_ERR_NO_RIBBON,
  STR_PRN_ERR_BUSY,
  STR_PRN_ERR_PRINTER,
  STR_PRN_ERR_MODEL_MISMATCH,
  STR_PRN_ERR_MODEL_UNKNOWN,
  STR_W_P_RESTART_HINT,
  STR_PRN_ERR_BLE_RESTART,
  STR_W_P_CAL_FILLS,
  STR_W_NAV_LABEL,
  STR_W_L_TEMPLATE,
  STR_W_L_ARRANGE,
  STR_W_L_P_STANDARD,
  STR_W_L_P_COMPACT,
  STR_W_L_P_BIG_QR,
  STR_W_L_ARRANGE_HINT,
  STR_W_L_FIELDS,
  STR_W_L_F_NAME,
  STR_W_L_F_DATE,
  STR_W_L_F_QR,
  STR_W_L_F_BRAND,
  STR_W_L_OPTIONS,
  STR_W_L_O_PLAIN,
  STR_W_L_O_ADDED,
  STR_W_L_DATE_HINT,
  STR_W_L_SPOOL,
  STR_W_L_SAMPLE,
  STR_W_L_NO_PRINTER,
  STR_W_L_PRINT,
  STR_W_L_PRINT_HINT,
  STR_W_L_LAST_PRINT,
  STR_W_L_PREVIEW_FAIL,
  STR_W_L_OFF_PAD,
  STR_PRN_ERR_SERVER_LABEL,
  STR_PRN_OWN_LAYOUT,
  STR_W_L_SOURCE,
  STR_W_L_SRC_SCALE,
  STR_W_L_SRC_HINT,
  STR_W_L_SRC_LOADING,
  STR_W_L_SRC_FAILED,
  STR_W_L_SRC_SERVER,
  STR_W_L_PREVIEW_LOADING,
  STR_W_L_SRC_NO_SPOOL,

  // Auto-tare while the pad is empty
  STR_BTN_AUTO_TARE,
  STR_BTN_AUTO_TARE_INFO,

  // The mark on the TARE button while auto-tare is on
  STR_TARE_AUTO_MARK,

  // The bag weight at 0: the menu row says so, and the weight popup has one
  // button instead of two
  STR_BAG_OFF_SUB,
  STR_LBL_SPOOL_TARE_CAP,
  STR_BAG_HELP_TEXT,
  STR_W_C_EMBED,
  STR_W_EMBED_FM_INTRO,
  STR_W_EMBED_FM_DOWNLOAD,
  STR_W_EMBED_FM_UPLOAD,
  STR_W_EMBED_OPEN_AS,
  STR_W_EMBED_BB_INTRO,
  STR_W_EMBED_BB_STEP1,
  STR_W_EMBED_BB_STEP2,
  STR_W_EMBED_BB_IP,
  STR_W_EMBED_BB_FIXIP,
  STR_W_EMBED_NOTE,
  STR_W_EMBED_HTTPS,
  STR_W_OPEN,
  STR_W_COPY_FAILED,
  STR_DBPICK_SM_UNREACHABLE,
  STR_DATE_FMT_DMY,
  STR_DATE_FMT_ISO,
  STR_DATE_FMT_US,
  STR_W_L_SRC_ROTATED,
  // Releasing the tags after a spool is archived
  STR_FREE_TAG_ASK,
  STR_FREE_TAG_ERASE_LINE,
  STR_BTN_FREE_TAG,
  // Label editor: more arrangements, upright labels, a line budget
  STR_W_L_P_MATERIAL_BIG,
  STR_W_L_P_TEXT_ONLY,
  STR_W_L_ORIENT,
  STR_W_L_FLAT,
  STR_W_L_UPRIGHT,
  STR_W_L_CAP,
  STR_W_L_CAP_FULL,
  STR_W_L_CAP_OVER,
  // Label editor: more fields, an own line
  STR_LBL_L_EMPTY,
  STR_LBL_L_NET,
  STR_LBL_L_NOZZLE,
  STR_LBL_L_TEMPS,
  STR_LBL_L_STORED,
  STR_LBL_L_DRIED,
  STR_W_L_F_SPOOL_W,
  STR_W_L_F_NET_W,
  STR_W_L_F_TEMPS,
  STR_W_L_F_LOCATION,
  STR_W_L_F_DRIED,
  STR_W_L_F_TEXT,
  STR_W_L_TEXT_HINT,
  STR_W_L_CHANGE_HINT,
  // Label editor: the filament's label
  STR_W_L_KIND,
  STR_W_L_KIND_SPOOL,
  STR_W_L_KIND_FILAMENT,
  STR_W_L_KIND_HINT,
  STR_W_L_FIL_NO_PAGE,
  // The print sheet on the scale
  STR_PS_PRINT,
  STR_PS_ASK,
  STR_PS_ASK_SUB,
  STR_PS_SERVER,
  STR_PS_SERVER_SUB,
  STR_PS_MORE_WEB,
  // A fact on a printed label, caption and value on one line
  STR_LBL_FACT_FMT,
  // Label editor: the drying, and the switches that print nothing
  STR_LBL_L_DRYING,
  STR_W_L_F_DRYING,
  STR_W_L_GAP_SPOOL,
  STR_W_L_GAP_BACKEND,
  // Printer page: how a model prints, and the recommended printers
  STR_W_P_METHOD_DIRECT,
  STR_W_P_METHOD_RIBBON,
  STR_W_P_SHOP_TITLE,
  STR_W_P_SHOP_HINT,
  // Bluetooth screen: the way to the recommended printers
  STR_BT_REC_NONE,
  STR_BT_REC_NONE_SUB,
  STR_BT_REC_OTHER,
  STR_BT_REC_OTHER_SUB,
  STR_BT_REC_LABELS,
  STR_BT_REC_RIBBON,
  STR_BT_REC_SUPPLY_SUB,
  // Printer page: the box worded for the printer at hand
  STR_W_P_REC_NONE_TEXT,
  STR_W_P_REC_NONE_BTN,
  STR_W_P_REC_OTHER_TEXT,
  STR_W_P_REC_OTHER_BTN,
  STR_W_P_REC_M220_TEXT,
  STR_W_P_REC_LABELS_BTN,
  STR_W_P_REC_M2_TEXT,
  STR_W_P_REC_RIBBON_BTN,
  // Tag erase refused: another tag than the one asked about lies on the reader
  STR_TW_ERR_OTHER_TAG,
  // Printer screen: the model and label stock grids
  STR_PRN_TAG_RECOMMENDED,
  STR_PRN_TAG_EXPERIMENTAL,
  // Spoolman: the companion field beside the native tags
  STR_TAG_COMP,
  STR_TAG_COMP_INFO,
  STR_TAG_COMP_OFF,
  STR_TAG_COMP_OFF_SUB,
  STR_TAG_COMP_TAG,
  STR_TAG_COMP_TAG_SUB,
  STR_TAG_COMP_NFCID,
  STR_TAG_COMP_NFCID_SUB,
  // Printer page: only BLE printers, and the way to what a printer needs
  STR_W_P_BLE_ONLY,
  STR_W_P_NEEDS_LINK,
  // Printer page: the Bluetooth bar, the device tile and the model cards
  STR_W_P_RESTART_NEEDED,     // the bar's pill while the radio waits for a restart
  STR_W_P_EMPTY_HINT,         // the tile without a printer
  STR_W_P_PICK_HINT,          // the tile without a printer, after a scan found some
  STR_W_P_CHANGE,             // the tile's scan button once there is a printer
  STR_W_P_SPEC_RIBBON,        // a model card's last word: prints through a ribbon

  // The card for a spool the inventory does not know
  STR_UNK_ASK,           // the settings row
  STR_UNK_ASK_SUB,       // its subtitle
  STR_UNK_ASK_INFO,      // its help text
  STR_UNK_SUGGEST_ONE,   // caption over the one matching spool
  STR_UNK_SUGGEST_MANY,  // caption over the chips, %d spools
  STR_UNK_SUGGEST_NEW,   // caption over the create note
  STR_UNK_STORED_HIT,    // the grams on file (%s, as the list row), equal to the scale
  STR_UNK_STORED,        // the grams on file (%s, as the list row)
  STR_UNK_NONE_LINE,     // the create note, first line
  STR_UNK_NONE_SUB,      // the create note, second line
  STR_UNK_MORE,          // the last chip, %d further spools
  STR_UNK_BTN_ALL,       // button: the whole link list
  STR_UNK_BTN_OTHER,     // button: the tiles with every way
  STR_UNK_BTN_WEIGH,     // button: close and only weigh
  STR_UNK_TILE_COPY,     // tile: the copy entry
  STR_UNK_NET,           // what lies on the pad, without the empty spool
  STR_UNK_GROSS,         // what lies on the pad, all of it
  STR_UNK_UID,           // an NTAG without data, by its chip
  STR_UNK_NO_COLOR,      // the swatch of a tag that names no colour

  // What a spool created off the pad starts with (ui_common.cpp spoolStartText)
  STR_TAGNEW_W_OF,        // what is left of the label: used, or full on a default core
  STR_TAGNEW_W_FULL,      // a full spool filing its measured weight
  STR_TAGNEW_W_NOT,       // nothing on the pad: filed as full
  STR_TAGNEW_W_NO_TARE,   // on the pad, but no empty spool weight to subtract
  STR_TAGNEW_W_OVER,      // more than a full spool can weigh: filed as full
  STR_TAGNEW_W_OVER_TARE, // the same, with an inherited empty spool to check
  STR_COPY_CARD_TARE,     // copy card line 3: the weight line and the template's empty spool

  // Printing on the PC through FilaMan (ui/pc_print_popup.cpp)
  STR_PCP_TITLE,          // the card's title
  STR_PCP_SUB,            // under it: what it takes on the PC
  STR_PCP_SPOOL,          // the two kinds of label
  STR_PCP_FILAMENT,
  STR_PCP_SENDING,        // while the request is on its way
  STR_PCP_SENT_TITLE,     // filed
  STR_PCP_SENT_TEXT,      // what to do in the browser, quoting FilaMan's own button
  STR_PCP_FAIL_TITLE,     // refused; FilaMan's own reason goes under it
  STR_PCP_NO_ROUTE,       // a FilaMan before 1.4.3

  // Spool by ID (ui/spool_id_pad.cpp, app/id_spool.cpp)
  STR_BTN_SPOOL_BY_ID,        // the main screen's left slot while empty, and the pad's title
  STR_IDPAD_INFO,             // beside the keys: where the id is, and that nothing saves on its own
  STR_IDPAD_SEARCH,           // the pad's action button before a spool was found
  STR_IDPAD_SEARCHING,        // in the answer column while the server is asked
  STR_IDPAD_THIS_SPOOL,       // the action button once the spool is shown
  STR_IDPAD_NOT_FOUND,        // %d: the id that was typed
  STR_IDPAD_NOT_FOUND_HINT,   // under it
  STR_ID_SPOOL_STATUS,        // the status line while a spool is shown by its id
  STR_SMAMS_ASK_INFO,
  STR_W_C_AMS_SOURCE,
  STR_W_AMS_SOURCE_HINT,
  STR_W_AMS_SOURCE_ADDR,
  STR_SMAMS_LOC,
  STR_SMAMS_LOC_SUB,
  STR_SMAMS_LOC_INFO,
  STR_AMSV_ERR_READONLY,
  STR_AMSV_ERR_UNKNOWN,
  STR_AMSV_ERR_INVENTORY,
  STR_AMSV_ERR_OFFLINE,
  STR_AMSD_TAKEOUT_Q,
  STR_AMSD_TAKEOUT_BTN,
  STR_W_AMS_SOURCE_SEEN,
  STR_W_AMS_SOURCE_RO,
  STR_W_AMS_SOURCE_UNSEEN,
  // Creality CFS tags
  STR_W_CREALITY_HINT,
  STR_TW_ERR_NOT_BLANK,
  STR_TW_CFS_ASK_TITLE,
  STR_TW_CFS_ASK_HINT,
  STR_TW_CFS_REPLACE,
  STR_TW_CFS_UPD_TITLE,
  STR_TW_CFS_UPD_HINT,
  STR_TW_CFS_OVR_TITLE,
  STR_TW_CFS_OVR_HINT,
  STR_TW_CFS_SID_TITLE,
  STR_TW_CFS_SID_HINT,
  // Backend page: a second, parked server set
  STR_W_C_SERVER_SETS,
  STR_W_SETS_HINT,
  STR_W_SETS_ACTIVE,
  STR_W_SETS_PARKED,
  STR_SETS_SWITCH_TO,
  STR_W_SETS_CREATE_ASK,
  STR_W_SETS_NAME_PH,
  STR_W_SETS_OFF_HINT,
  STR_W_SETS_EDIT,
  STR_W_SETS_DELETE,
  STR_W_SETS_DELETE_ASK,
  STR_COLOR_TILE_TWO,
  STR_COLOR_TILE_CLEAR,
  STR_W_SHOT_COPY,
  STR_W_SHOT_COPIED,
  STR_W_SHOT_COPY_HINT,
  STR_GH_OTA_NOT_CHECKED,
  STR_INFO_PRODUCT,
  STR_INFO_SUB_KOFI,
  STR_INFO_SUB_GITHUB,
  STR_INFO_SUB_DISCORD,
  STR_INFO_SUB_MAKER,
  STR_QR_SCAN_HINT,
  STR_WEB_QR_BTN,
  STR_WEB_QR_HINT,
  STR_WEB_OR,
  STR_WEB_STEP_CREDS,
  STR_WEB_STEP_CREDS_BB,
  STR_WEB_DRY_HINT,
  STR_OTA_FILE_NAME,
  STR_OTA_INSTALLED_CAP,
  STR_OTA_RETRY_HINT,
  STR_WB_SENT,
  STR_WB_UNCHANGED,
  STR_WB_RISE,
  STR_WP_RISE_LINE,
  STR_WP_SEND,
  STR_WP_SEND_ANYWAY,
  STR_WP_BAG_MINUS,
  STR_WP_REACTIVATE,
  STR_WP_REACT_SUB,
  STR_WP_BAG_ROW,
  STR_WP_BAG_SUB,
  STR_WP_BAG_HINT,
  STR_WP_AUTO_ROW,
  STR_WP_AUTO_SUB,
  STR_WP_ARCHIVE,
  STR_WP_OPTIONS,
  STR_WP_FULL,
  STR_WP_FULL_SUB,
  STR_WP_WEIGH_EMPTY,
  STR_WP_WEIGH_EMPTY_SUB,
  STR_WP_TYPE_EMPTY,
  STR_WP_TYPE_EMPTY_SUB,
  STR_SW_SCOPE_TITLE,
  STR_SW_ONLY_SPOOL,
  STR_SW_ALL_FILAMENT,
  STR_SW_ALL_VENDOR,
  STR_SW_CURRENT,

  // First setup frame and welcome (setup redesign)
  STR_SETUP_STEP_OF,
  STR_WELCOME_TRILINGUAL,
  STR_WELCOME_STEPS_AHEAD,
  STR_SETUP_TILE_WIFI,
  STR_SETUP_TILE_BACKEND,
  STR_SETUP_TILE_SERVER,
  STR_SETUP_TILE_SCALE,
  STR_SETUP_SKIP,
  STR_SETUP_START,
  STR_WIFI_RESCAN,
  STR_WIFI_CONNECTED_TO,
  STR_WIFI_CONN_DETAIL,
  STR_WIFI_NO_LINK,
  STR_WIFI_FAIL_HINT,
  STR_WIFI_PASS_AGAIN,
  STR_SETUP_NO_SERVER,
  STR_SP_EXAMPLE,
  STR_SP_CONNECT,
  STR_SP_IN_BROWSER,
  STR_SP_CONNECTED,
  STR_SP_REACHED,
  STR_SP_NO_ANSWER,
  STR_SP_NO_ANSWER_HINT,
  STR_WIFI_24_ONLY,
  STR_SETUP_LATER,
  STR_SETUP_CREDS_TITLE,
  STR_CAL_STEP_EMPTY,
  STR_CAL_STEP_PLACE,
  STR_CAL_STEP_CHECK,
  STR_CAL_EMPTY_PAN,
  STR_CAL_SCALE_NOW,
  STR_CAL_LATER_WHERE,
  STR_CAL_CUR_FACTOR,
  STR_CAL_ZERO_BTN,
  STR_CAL_PLACE_KNOWN,
  STR_CAL_ABOUT_1KG,
  STR_CAL_SHOWS_NOW,
  STR_CAL_ENTERED,
  STR_CAL_NEW_FACTOR,
  STR_CAL_AGAIN,
  STR_CAL_LOOKS_RIGHT,
  STR_WHOLE_GRAM_SUB,
  STR_CAL_RESET_ROW,
  STR_CAL_RESET_ROW_SUB,
  STR_SETUP_DONE_TITLE,
  STR_SETUP_DONE_PATH,
  STR_SETUP_DONE_CREDS,
  STR_SETUP_DONE_UNCAL,
  STR_SETUP_DONE_HINT,
  STR_SETUP_GO,
  STR_CAL_LIVE_G,
  STR_CAL_LIVE_RAW,
  STR_DRY_PAD_HINT_YELLOW,
  STR_DRY_PAD_HINT_RED,
  STR_AMS_PAD_HINT,
  STR_ID_PAD_LINK_TITLE,
  STR_ID_PAD_COPY_TITLE,
  STR_ID_PAD_WHERE,
  STR_TAGNEW_NEEDS_DENSITY,
  STR_TAGNEW_DENSITY_BTN,
  STR_DENSITY_PAD_TITLE,
  STR_DENSITY_PAD_HINT,
  STR_TAGNEW_DENSITY_TYPICAL,
  STR_DENSITY_PAD_TYPICAL,
  STR_DENSITY_TAKE,
  STR_DENSITY_CHANGE,
  STR_W_L_TAPE_FIXED,
  STR_REFUSED_ACCESS_TEXT,
  STR_REFUSED_ACCOUNT,
  STR_REFUSED_ACCOUNT_TEXT,
  STR_REFUSED_BUSY,
  STR_REFUSED_BUSY_TEXT,
  STR_TARE_MISSING,
  STR_TARE_MISSING_TEXT,
  STR_TARE_MISSING_ENTER,
  STR_WEIGHT_NOT_SAVED,
  STR_WEIGHT_NOT_SAVED_TEXT,
  STR_BACKEND_INTERNET,
  STR_ONLINE_TITLE,
  STR_ONLINE_OTHER,
  STR_ONLINE_OTHER_SUB,
  STR_ONLINE_NOTE,
  STR_ONLINE_SERVICE,
  STR_ONLINE_ACCOUNT,
  STR_ONLINE_PRO,
  STR_W_ONLINE_KEEPS,
  STR_W_ONLINE_ACTIVE,
  STR_W_ONLINE_PRO,
  STR_W_ONLINE_KEY_HINT,
  STR_W_ONLINE_ACCOUNT,
  STR_W_ONLINE_CONNECT,
  STR_W_ONLINE_OTHER_HINT,
  STR_W_ONLINE_ADDR,
  STR_W_ONLINE_HTTP,
  STR_W_ONLINE_HTTP_ASK,
  STR_W_ONLINE_REKEY,

  STR_W_L_P_BIG_ID,
  STR_W_L_P_BIG_ID_SIDE,
  STR_W_L_ID_SHARE,
  STR_W_THEME_SPOOLY_DARK,
  STR_W_THEME_SPOOLY_LIGHT,

  STR_IDPAD_NEW,              // the pad's action while the field is empty, after a plus sign
  STR_COPY_CTX_TAGLESS,       // New / Copy opened for a spool without a tag
  STR_CTX_NO_TAG,             // the copy-by-id pad's first hint line without a tag
  STR_NEWSPOOL_DONE,          // title of the card after a spool without a tag was created
  STR_NEWSPOOL_HINT_WRITE,    // its sentence without a printer
  STR_NEWSPOOL_HINT_LABEL,    // its sentence with a label printer
  STR_NEWSPOOL_HINT_NOT_SHOWN,// its sentence when the new spool is not on the display
  // Weight button: a tag is read but the pad is too light for its spool
  STR_WB_NO_SPOOL,
  // Busy card while a MIFARE (CFS) tag is written: title and hint
  STR_TW_HANDS_OFF,
  STR_TW_HANDS_OFF_HINT,
  STR_TW_UNF_TITLE,
  STR_TW_UNF_HINT,
  STR_TW_BTN_LEAVE,
  STR_TW_ERR_OTHER_TAG_W,
  STR_TW_CFS_DATA_TITLE,
  STR_TW_CFS_DATA_HINT,
  STR_TW_CFS_DATA_CFS,
  STR_TW_CFS_DATA_TEXT,
  STR_TW_CFS_DATA_UNKNOWN,
  STR_TW_BTN_OVERWRITE,
  STR_W_P_MORE_MODELS_FMT,
  STR_W_P_CHANGE_MODEL,
  STR_W_P_MODEL_DONE,
  STR_W_P_WHY_M220,
  STR_W_P_WHY_M2,
  STR_W_P_BUY_LINK,
  STR_PRN_TAG_UNTRIED_SHORT,
  // Logs page: the session log card, its toolbar and full screen view
  STR_W_SESSION_FULL,
  STR_W_LIVE_FOLLOW,
  STR_W_LIVE_PAUSE,
  STR_W_LIVE_FILTER,
  STR_W_LIVE_SMALLER,
  STR_W_LIVE_LARGER,
  STR_W_SESSION_FULL_EXIT,
  STR_W_P_WISH_LINK,
  STR_AMSV_UNIT_3H,
  STR_TAG2_UNCLEAR,
  STR_TAG2_READING,
  STR_WIFI_KNOWN_WORD,
  STR_WIFI_SAVED_TITLE,
  STR_WIFI_SAVED_COUNT,
  STR_WIFI_ST_CONN_PREF,
  STR_WIFI_ST_PREFERRED,
  STR_WIFI_ST_SAVED,
  STR_WIFI_CONNECT_NOW,
  STR_WIFI_FORGET,
  STR_WIFI_PREF_KEEP,
  STR_WIFI_SAVED_NONE,
  STR_W_WIFI_INRANGE,
  STR_W_WIFI_SCAN_BTN,
  STR_W_WIFI_OPEN,
  STR_W_WIFI_CONNECT,
  STR_W_WIFI_ASK,
  STR_W_WIFI_ASK_FORGET,
  STR_W_WIFI_TRYING,
  STR_W_WIFI_AWAY_NAME,
  STR_W_WIFI_AWAY_MENU,
  STR_W_WIFI_UP,
  STR_W_WIFI_FAIL,
  STR_W_WIFI_GONE,
  STR_W_WIFI_HINT,
  STR_W_WIFI_SCAN_FAIL,
  STR_W_WIFI_BUSY,
  STR_W_WIFI_PICK,
  STR_AMSV_HOTEND_L,
  STR_AMSV_HOTEND_R,
  STR_AMSD_PRINTING,
  STR_AMSD_LOADED,
  STR_AMSD_PRINTING_LEFT,
  STR_AMSD_PRINTING_RIGHT,
  STR_AMSD_LOADED_LEFT,
  STR_AMSD_LOADED_RIGHT,
  STR_OPT_PRICE_NONE,
  STR_OPT_SPOOL,
  STR_OPT_SPOOL_SUB,
  STR_OPT_DENSITY,
  STR_OPT_DONE,
  STR_SPICK_TITLE,
  STR_SPICK_AUTO,
  STR_SPICK_FROM_TAG,
  STR_SPICK_FROM_DB,
  STR_SPICK_FROM_FILAMENT,
  STR_SPICK_FROM_VENDOR,
  STR_SPICK_FROM_TEMPLATE,
  STR_SPICK_UNKNOWN,
  STR_SPICK_RECENT,
  STR_SPICK_TYPED_NAME,
  STR_SPICK_MAKERS,
  STR_SPICK_TYPE_BTN,
  STR_SPICK_MAKERS_HINT,
  STR_SPICK_MAKER_HINT,
  STR_SPICK_SPOOLS,
  STR_SPOOL_KIND_ANY,
  STR_SPOOL_KIND_PLASTIC,
  STR_SPOOL_KIND_CARDBOARD,
  STR_SPOOL_KIND_METAL,
  STR_W_NAV_SPOOLS,
  STR_W_SPOOLS_INTRO,
  STR_W_SPOOLS_NAME,
  STR_W_SPOOLS_WEIGHT,
  STR_W_SPOOLS_NAME_PH,
  STR_W_SPOOLS_TAKE,
  STR_W_SPOOLS_TAKEN,
  STR_W_SPOOLS_REMOVE,
  STR_W_SPOOLS_ADD,
  STR_W_SPOOLS_COUNT,
  STR_W_SPOOLS_EMPTY,
  STR_W_SPOOLS_NOW,
  STR_W_SPOOLS_STEADY,
  STR_W_SPOOLS_MOVING,
  STR_W_SPOOLS_INVALID,
  STR_SPICK_MINE,
  STR_SPICK_SERVER,
  STR_WP_PICK_EMPTY,
  STR_WP_PICK_EMPTY_SUB,
  STR_SPICK_FROM_SPOOL,
  STR_SPICK_NO_OFFSET,
  STR_PRN_MEDIA_UNCHECKED,
  STR_W_P_MEDIA_OTHER,
  STR_W_P_MEDIA_WIDTH,
  STR_W_P_MEDIA_LENGTH,
  STR_W_P_MEDIA_USE,
  STR_W_P_MEDIA_RANGE,
  STR_W_P_MEDIA_ST_CHECKED,
  STR_W_P_MEDIA_ST_UNCHECKED,
  STR_W_P_MEDIA_ST_RANGE,
  STR_W_P_MEDIA_ST_LARGE,
  STR_W_P_MEDIA_ST_SMALL,
  STR_W_LBL_UNCHECKED,
  STR_W_L_COLOR_AS,
  STR_W_L_COLOR_HEX,
  STR_W_L_COLOR_NAME,
  STR_W_L_COLOR_HINT,
  STR_W_P_MEDIA_ST_UNCHECKED_SHORT,
  STR_W_TAG_KIND_VICINITY,
  STR_W_NFC_WAKE,
  STR_W_NFC_WAKE_HINT,
  STR_W_NFC_WAKE_LOCKED,
  STR_W_NFC_WAKE_DETAIL,
  STR_W_NFC_WAKE_DOCS,
  // Sound tab of the Display/Sound screen (ui/display_screen.cpp)
  STR_SOUND_TITLE,            // the tab, and the master switch row
  STR_SOUND_SUB,              // under the master switch: where the speaker goes
  STR_SND_NFC,
  STR_SND_WRITE,
  STR_SND_WEIGHT,
  STR_SND_VOLUME_LABEL,
  STR_SND_SET,                // which tone set plays
  STR_SND_SET_BEEP,
  STR_SND_SET_CHIME,
  STR_SND_ASK,                // a write request from FilaMan or the browser
  STR_SND_PRINT,
  STR_SND_UPDATE,
  STR_SND_LINK,
  STR_TAG2_OTHER_SPOOL,       // a Bambu chip of another spool, not linked as the second tag

  // Remembered WiFi networks: the connected one becomes the preferred one
  STR_WIFI_PREFER,            // saved networks popup and the browser's WiFi card

  // Tag page: unlink and move
  STR_W_TAG_UNLINK,
  STR_W_TL_UNLINK_BTN,
  STR_W_TL_UNLINK_ASK,        // %d = the spool the scale shows for the tag
  STR_W_TL_UNLINK_ASK_ANY,
  STR_W_TL_MOVE_ASK,          // %d holder, %d target
  STR_W_TL_MOVE_ASK_WRITE,    // %d holder, %d target
  STR_W_TL_UNLINKING,
  STR_W_TL_CHECKING,
  STR_W_TL_MOVING,            // %d from, %d to
  STR_W_TL_UNLINKED,          // %d
  STR_W_TL_MOVED,             // %d from, %d to
  STR_W_TL_NOT_LINKED,
  STR_W_TL_NOT_SHOWN,         // %d = the spool that holds the tag
  STR_W_TL_ON_FILAMENT,       // %d = the filament
  STR_W_TL_UNLINK_FAILED,     // %d
  STR_W_TL_HELD_WRITE,        // %d = the spool that holds the tag
  // Status and backend pages: the backend's own web interface
  STR_W_BACKEND_OPEN,         // %s = the backend's name
  STR_W_TL_HALF_MOVED,        // %d = spool taken off, %s = why the rest failed
  // Settings page: the fuel gauge's battery in the header
  STR_W_BAT_PCT,
  STR_W_BAT_PCT_HINT,
  // Tag view: the first colour as its value
  STR_W_TAG_COLOR_HEX,
  STR_TW_OPT_OPTW,
  STR_TW_OPT_OPTW_SUB,
  STR_TW_OPT_OPTW_INFO,
  STR_OPTW_FAIL_TITLE,
  STR_OPTW_FAIL_GONE,
  STR_OPTW_FAIL_FULL,
  STR_OPTW_FAIL_AUX,
  STR_OPTW_FAIL_WRITE,
  STR_TV_CONSUMED,
  STR_TV_LEFT,
  STR_TV_PREHEAT,
  STR_TV_SERIAL,
  STR_TV_BATCH,
  STR_TV_WORKGROUP,
  STR_TV_PROPS,
  STR_TV_CODE,
  STR_TAGNEW_W_ASSUMED,
  STR_OPT_FULL,
  STR_OPT_FULL_ASSUMED,
  STR_OPT_FULL_RANGE,
  STR_EMBED_ANY,
  STR_EMBED_ANY_SUB,
  STR_EMBED_ANY_INFO,
  STR_W_EMBED_OPEN_ANY,
  STR_W_EMBED_NOTE_ANY,
  // Self diagnosis: a stored zero that held a load (Issue #102)
  STR_DIAG_ZERO_BANNER,
  STR_DIAG_ZERO_TITLE,
  STR_DIAG_ZERO_TEXT,
  STR_W_TAGRD_AUTO,           // web config, Creality/Snapmaker mode: automatic
  STR_W_TAGRD_ON,
  STR_W_TAGRD_OFF,
  STR_W_TAGRD_SEEN,           // a tag of the family has opened on this scale
  STR_W_TAGRD_UNSEEN,
  STR_W_C_CLIMATE,            // web status card: room climate from the SHT4x
  STR_W_R_HUMIDITY,
  STR_W_CLIMATE_NOW,          // right end of the 24 h axis
  STR_W_CLIMATE_NOTE,
  STR_CLIMATE_SPAN_FMT,       // climate screen: "Last 24 h", %s is the span
  STR_CLIMATE_RH_RANGE_FMT,   // "46 to 58 %", two whole percent
  STR_CLIMATE_T_RANGE_FMT,    // "20.6 to 22.3 °C", two temperatures and the unit
  STR_CLIMATE_UNIT_LABEL,     // language screen: caption of the °C / °F choice
  STR_UNIT_CELSIUS,
  STR_UNIT_FAHRENHEIT,
  STR_BTN_LANG_SUB_TEMP,      // the language tile's subtitle with a climate sensor
  STR_CLIMATE_HELP,           // the ? on the climate screen
  // ---- Room climate on the web drying page ----
  STR_W_CLIMATE_24H,
  STR_W_CLIMATE_ALL_DAYS,
  STR_W_CLIMATE_STATS_FMT,    // {lo} {lt} {hi} {ht} {m}, filled in by /climate.js
  STR_W_CLIMATE_SUM_FMT,      // {n} {d} {m} {x} {w}
  STR_W_CLIMATE_SUM1_FMT,     // {d} {m} {x}
  STR_W_CLIMATE_TODAY,
  STR_W_CLIMATE_SO_FAR,
  STR_W_CLIMATE_TIP_RH_FMT,   // {d} {m} {x} {t}
  STR_W_CLIMATE_TIP_T_FMT,    // {d} {m} {l} {h} {u}
  STR_W_CLIMATE_TODAY_FMT,    // {m} {x} {t}
  STR_W_CLIMATE_DAYS_EMPTY,
  STR_W_CLIMATE_KEY_MEAN,
  STR_W_CLIMATE_KEY_RH,
  STR_W_CLIMATE_KEY_T,
  // ---- Room climate in the drying reminder ----
  STR_DRY_CLIMATE_SWITCH,
  STR_W_DRY_CLIMATE_NOTE,
  STR_W_DRY_CLIMATE_RECENT_FMT,  // %d mean humidity, %.2f mean factor
  STR_W_DRY_CLIMATE_NO_DAYS,
  STR_DRY_HELP,               // the ? on the drying reminder
  STR_DRY_HELP_CLIMATE,       // the same with a climate sensor
  // ---- Web drying page, mode as on the scale ----
  STR_W_DRY_MODE,
  STR_W_DRY_MODE_OFF_HINT,
  STR_W_DRY_MODE_MAT_HINT,
  STR_W_DRY_MODE_MAN_HINT,
  // ---- TigerTag ----
  STR_TV_MESSAGE,             // tag view: the tag's free text
  STR_W_TAG_COLOR3,           // tag view and web: the third colour of a tricolour spool
  STR_TW_FMT_TIGERTAG,        // write format row
  STR_W_TAGOPT_TTW,           // web tag options: remaining weight onto a TigerTag
  STR_TTW_OWN,                // ... only tags the scale wrote for that spool
  STR_TTW_ALL,                // ... every TigerTag, a maker's too
  STR_TTW_FAIL_SPOOL,         // info popup: the TigerTag belongs to no such spool
  // ---- Tag screens: write and read, with their pickers ----
  STR_TW_ROW_AFTER_LINK,      // value row: what happens after a link
  STR_TWM_OFF_SUB,            // picker line under Off
  STR_TWM_ASK_SUB,            // ... Ask
  STR_TWM_ALWAYS_SUB,         // ... Always
  STR_TWF_OPENSPOOL_SUB,      // format picker lines
  STR_TWF_FILAMAN_SUB,
  STR_TWF_TIGERTAG_SUB,
  STR_TWF_ACE_SUB,
  STR_TWF_FOOTER,             // format picker note
  STR_TTW_ROW,                // value row: remaining weight onto a TigerTag
  STR_TTW_OFF_SUB,            // its picker lines
  STR_TTW_OWN_SUB,
  STR_TTW_ALL_SUB,
  STR_TTW_INFO,               // its help
  STR_TAGS_READ_TITLE,        // the read screen and its row
  STR_TAGS_READ_INFO,         // its header help
  STR_TR_ROW_CREALITY,        // value rows of the read screen
  STR_TR_ROW_SNAPMAKER,
  STR_TRM_AUTO_UNSEEN,        // picker line under Automatic, none seen yet
  STR_TRM_AUTO_SEEN,          // ... one seen
  STR_TRM_ON_SUB,
  STR_TRM_OFF_SUB,
  STR_TR_SUMMARY_SAME,        // row subtitle "Creality, Snapmaker: %s"
  STR_TR_SUMMARY,             // row subtitle "Creality %s, Snapmaker %s"
  // TigerTag: what a tag that is no filament holds, and the question before
  // overwriting or erasing a maker's TigerTag, whose signature goes with it.
  STR_TT_TYPE_RESIN,
  STR_TT_TYPE_OTHER,
  STR_TT_MAKER_TITLE,
  STR_TT_MAKER_HINT,
  STR_TW_SECT_KEEP,          // Write tags: heading over the two remaining-weight rows
  STR_W_SEC_CONN_SUB,        // Web settings: what the section Connection holds
  STR_W_SEC_SCALE_SUB,       // Web settings: what the section Spools & scale holds
  STR_W_SEC_DISPLAY_SUB,     // Web settings: what the section Display/Sound holds
  STR_W_SEC_SYSTEM_SUB,      // Web settings: what the section System holds
  STR_W_C_WAKE,              // Web settings: card title over the two wake switches
  STR_W_NFCRST_NOTE,         // Web settings: what the NFC reset check does
  STR_W_NFCRST_RUN,          // Web settings: button that starts the NFC reset check
  STR_W_NFCRST_PN7160,       // Web settings: the check does not apply to a PN7160
  STR_W_LOG_SHOW,            // Web logs: caption of the filter over the log list
  STR_W_LOG_LVL_MIN_SUB,     // Web logs: what the scope Minimal holds
  STR_W_LOG_LVL_NORM_SUB,    // Web logs: what the scope Normal holds
  STR_W_LOG_LVL_VERB_SUB,    // Web logs: what the scope Verbose adds
  STR_NFCRST_NOREADER_TITLE, // NFC reset check: the reader did not come back
  STR_NFCRST_NOREADER_TEXT,
  STR_W_NFCRST_BUSY,         // Web settings: the scale is busy, the check waits
  STR_W_LOG_LVL_OFF_NOTE,    // Web logs: what the scope still does with the log off
  STR_W_TAG_KIND_CFS,        // Web tags: a MIFARE tag the scale can write as CFS
  STR_W_CFS_OFF,             // Web tags: how to switch the CFS write on
  STR_W_CFS_LINK_NOTE,       // Web tags: a CFS write always links
  STR_W_CFS_CHANGED,         // Web tags: the tag asks another question now
  STR_W_CFS_REFUSED,         // Web tags: the tag cannot be written as CFS
  STR_W_CFS_MOVE_NOTE,       // Web tags: a CFS tag is moved, then written
  STR_W_CFS_WEAK,            // Web tags: the CFS write found no blank tag
  STR_W_TAG_FMT_ONCE,        // Web tags: the format list is for this write only, link follows
  STR_W_TAG_CODE_CR,         // Web tags: caption of Creality's material number on a CFS tag
  STR_W_TAG_CATALOG_NOTE,    // Web tags: CFS and TigerTag keep brand and material as catalogue numbers
  STR_W_BACKEND_ROW_LOCAL,   // Web backend choice: caption over the local backends
  STR_W_BACKEND_ROW_ONLINE,  // Web backend choice: caption over the online services
  STR_W_SPOOLY_KEY_STEP1,    // Web backend: Spooly key, step 1 (sign in)
  STR_W_SPOOLY_KEY_STEP2,    // Web backend: Spooly key, step 2 (Spooly's menu path)
  STR_W_SPOOLY_KEY_STEP3,    // Web backend: Spooly key, step 3 (create and paste)
  STR_BACKEND_ROW_LOCAL,     // Backend choice: caption over the local backends (setup)
  STR_BACKEND_ROW_ONLINE,    // Backend choice: caption of the online services' row
  STR_BACKEND_PRO_PLAN,      // Backend choice: under a partner's name, what it costs
  STR_SETUP_KEY_MAKE,        // Setup credentials, partner: step 1, %s = the service
  STR_SETUP_SPOOLY_PATH,     // Setup credentials, Spooly: its menu path to the keys
  STR_SETUP_SPOOLY_KIND,     // Setup credentials, Spooly: which kind of key
  STR_SETUP_KEY_ENTER,       // Setup credentials, partner: step 2
  STR_W_SETUP_BANNER,        // Web backend during the setup: %d step, %d steps
  STR_W_SEC_THEME_SUB,       // Web settings: the theme row, what the theme covers
  STR_SETUP_DONE_COLOURS,    // Setup summary: Start restarts into %s = the backend's colours
  STR_QR_OFF_TITLE,          // Print sheet and browser: the label goes without its QR code
  STR_QR_OFF_STOCK,          // QR note: %s = the label stock, "40 x 30 mm", too small for the code
  STR_QR_FIX_PRESET,         // QR note: %s = the arrangement whose code fits, "Compact"
  STR_QR_FIX_UPRIGHT,        // QR note: the code fits with the label upright
  STR_QR_FIX_FLAT,           // QR note: the code fits with the label flat
  STR_QR_FIX_LARGER,         // QR note: no arrangement fits, a larger label is needed
  STR_PRN_DONE_NO_QR,        // Print card title: printed, but without the QR code
  // Fuel gauge: the status page's battery card and the battery popup
  STR_W_C_BATTERY,            // Web status: the battery card's title
  STR_W_R_BAT_CHIP,           // Web status battery: which fuel gauge chip
  STR_W_R_BAT_CHARGE,         // Web status battery: charge in percent and what the cell does
  STR_W_S_BAT_RESTING,        // Web status battery: neither charging nor discharging
  STR_W_S_BAT_CHARGING,       // Web status battery: charging
  STR_W_S_BAT_DISCHARGING,    // Web status battery: discharging
  STR_W_S_BAT_FULL,           // Web status battery: fully charged
  STR_W_R_BAT_VOLTAGE,        // Web status battery: cell voltage
  STR_W_R_BAT_CURRENT,        // Web status battery: the gauge's averaged current
  STR_W_R_BAT_RATE,           // Web status battery: MAX17048 charge rate in %/h
  STR_W_R_BAT_TEMP,           // Web status battery: cell temperature
  STR_W_R_BAT_TO_EMPTY,       // Web status battery: estimated time until empty
  STR_W_R_BAT_TO_FULL,        // Web status battery: estimated time until full
  STR_W_R_BAT_REMAINING,      // Web status battery: charge left in mAh
  STR_W_S_BAT_MAH_OF,         // Web status battery: %d mAh left, %d mAh full capacity
  STR_W_R_BAT_HEALTH,         // Web status battery: state of health
  STR_W_S_BAT_HEALTH,         // Web status battery: %d health percent, %d charge cycles
  STR_W_BAT_LEARN_NOTE,       // Web status battery: BQ27Z746 learns the cell over one full cycle
  STR_W_BAT_RATE_NOTE,        // Web status battery: MAX17048 measures no current
  STR_W_C_STORAGE,            // Web status: card with SD card, flash layout and crash dump
  STR_LIST_SHOWN_OF,          // Link/copy list hint: %d rows shown of %d matching spools
  STR_LOAD_CELL,               // Settings row and picker title: the load cell's rated capacity (issue #116)
  STR_LOAD_CELL_NOT_SET,       // Load cell option: no size set, nothing is checked
  STR_LOAD_CELL_KG,            // Load cell option: %u = rated load in kg
  STR_LOAD_CELL_RECOMMENDED,   // Load cell picker: line under the 2 kg option
  STR_LOAD_CELL_FOOTER,        // Load cell picker: note at the foot, plain text
  STR_LOAD_CELL_SUB,           // Load cell row subtitle: %s = the size, e.g. 2 kg
  STR_LOAD_CELL_SUB_NONE,      // Load cell row subtitle while no size is set
  STR_LOAD_CELL_INFO,          // Load cell help popup and browser help, plain text
  STR_W_LOAD_CELL_HINT,        // Web settings: line under the load cell row, plain text
  STR_DIAG_LOAD_NOTICE_BANNER, // Main screen banner: load at or over the load cell's rated load
  STR_DIAG_LOAD_NOTICE_TITLE,  // Diagnosis popup title, load at the rated load
  STR_DIAG_LOAD_NOTICE_TEXT,   // Diagnosis popup text, formatted: a literal percent is %%
  STR_DIAG_LOAD_OVER_BANNER,   // Main screen banner: load over 120 % of the rated load
  STR_DIAG_LOAD_OVER_TITLE,    // Diagnosis popup title, load over the safe overload
  STR_DIAG_LOAD_OVER_TEXT,     // Diagnosis popup text, formatted: a literal percent is %%
  STR_LOAD_REFUSED_TITLE,      // Popup title after a weight was refused for the load cell's range
  STR_LOAD_REFUSED_TEXT,       // Popup text, formatted: %s = the cell size, e.g. 2 kg; a literal percent is %%
  STR_LOAD_CELL_SUB_NO_ZERO,  // Load cell row subtitle before a calibration under this firmware: %s = the size
  STR_SETUP_CELL_TEXT,        // First setup, load cell step: what the size is for, plain text
  STR_COUNT
};

// Deliberately without a bound: it comes from the initializer in lang.cpp, so
// the static_assert there can compare the two. Spelled [STR_COUNT][3] here,
// the definition inherits that bound, a short initializer is padded with
// nullptr, and nothing complains.
extern const char* const STRINGS[][3];

// Which string explains a TagWriteResult. Lives here rather than in either
// caller: the device popup and the tag page in the browser say the same thing
// about the same code, and two tables would have drifted apart.
StringID tagWriteResultString(uint8_t code);

// The row in the current language, or in English when that cell is empty. A row
// written with German and English only still compiles into the three-column
// table - C pads the missing cell with nullptr - and a %s handed nullptr
// restarts this board rather than printing "(null)". Falling back keeps such a
// row readable until its French is added.
static inline const char* langText(int id) {
  const char* s = STRINGS[id][g_lang];
  return s ? s : STRINGS[id][LANG_EN];
}

// Macro: T(STR_XXX) -> returns the string in the current language. LVGL can
// take it directly; lv_label_set_text() copies.
#define T(id) langText(id)

// A table string into a buffer, terminated - for the places that go on to
// format or append. It replaces strncpy(buf, T(id), sizeof(buf) - 1), which
// left the last byte to chance whenever a translation filled the buffer.
static inline void copyT(char* dst, size_t n, int id) {
  snprintf(dst, n, "%s", langText(id));
}
