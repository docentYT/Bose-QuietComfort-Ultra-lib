#include "bose_qc_ultra.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

enum {
    INTENT_GET = 0x01,
    INTENT_SET = 0x02,
    INTENT_RESPONSE = 0x03,
    INTENT_NOTFOUND = 0x04,
    INTENT_MULTI = 0x05,
    INTENT_END = 0x06,
    INTENT_MORE = 0x07
};

// TODO: Some endpoints returns confirmation value. Should it be validated?
static int _bose_validate_response_header(const uint8_t* rx, size_t rx_len,
                                          uint8_t c1, uint8_t c2) {
    if (rx_len < 4) return 0;

    if (rx[0] == c1 && rx[1] == c2 &&
        (rx[2] == INTENT_RESPONSE || rx[2] == INTENT_END ||
         rx[2] == INTENT_MORE)) {
        if (rx_len >= (size_t)(rx[3] + 4)) {
            return 1;
        }
    }
    return 0;
}

static int _bose_query_get(bose_transport_fn transport, void* ctx, uint8_t cmd1,
                           uint8_t cmd2, uint8_t* rx_buf, size_t rx_len,
                           uint8_t** out_payload, uint8_t* out_len) {
    uint8_t tx[4] = {cmd1, cmd2, INTENT_GET, 0x00};

    int res = transport(tx, 4, rx_buf, rx_len, ctx);
    if (res != 0) return res;

    if (!_bose_validate_response_header(rx_buf, rx_len, cmd1, cmd2)) return -1;

    if (out_payload) *out_payload = &rx_buf[4];
    if (out_len) *out_len = rx_buf[3];
    return 0;
}

static int _bose_query_set(bose_transport_fn transport, void* ctx, uint8_t cmd1,
                           uint8_t cmd2, const uint8_t* payload,
                           uint8_t payload_len, uint8_t* rx_buf, size_t rx_len,
                           uint8_t** out_rx_payload, uint8_t intent) {
    uint8_t tx[256];
    if (payload_len > 250) return -2;

    tx[0] = cmd1;
    tx[1] = cmd2;
    tx[2] = intent;
    tx[3] = payload_len;
    if (payload_len > 0 && payload != NULL) {
        memcpy(&tx[4], payload, payload_len);
    }

    int res = transport(tx, payload_len + 4, rx_buf, rx_len, ctx);
    if (res != 0) return res;

    if (!_bose_validate_response_header(rx_buf, rx_len, cmd1, cmd2)) return -1;

    if (out_rx_payload) *out_rx_payload = &rx_buf[4];
    return 0;
}

#define IMPLEMENT_BOSE_SETTING_CORE(GET_NAME, SET_NAME, CMD1, CMD2, TYPE,      \
                                    PARAM, RX_LEN, GET_OFFSET, SET_PAYLOAD,    \
                                    SET_LEN, INTENT_SET)                       \
    int GET_NAME(bose_transport_fn transport, void* ctx, TYPE* PARAM) {        \
        uint8_t rx[RX_LEN], *p;                                                \
        int res =                                                              \
            _bose_query_get(transport, ctx, CMD1, CMD2, rx, RX_LEN, &p, NULL); \
        if (res == 0) *PARAM = (TYPE)p[GET_OFFSET];                            \
        return res;                                                            \
    }                                                                          \
                                                                               \
    int SET_NAME(bose_transport_fn transport, void* ctx, TYPE PARAM) {         \
        uint8_t rx[RX_LEN];                                                    \
        uint8_t payload[] = SET_PAYLOAD;                                       \
        return _bose_query_set(transport, ctx, CMD1, CMD2, payload, SET_LEN,   \
                               rx, RX_LEN, NULL, INTENT_SET);                  \
    }

#define IMPLEMENT_BOSE_BOOL_SETTING(GET_NAME, SET_NAME, CMD1, CMD2)      \
    IMPLEMENT_BOSE_SETTING_CORE(GET_NAME, SET_NAME, CMD1, CMD2, uint8_t, \
                                enabled, 5, /* RX_LEN */                 \
                                0,          /* GET_OFFSET */             \
                                {enabled},  /* SET_PAYLOAD */            \
                                1,          /* SET_LEN */                \
                                INTENT_SET)

#define IMPLEMENT_BOSE_STR_GETTER(FUNC_NAME, CMD1, CMD2)                    \
    int FUNC_NAME(bose_transport_fn transport, void* ctx, char* out_str,    \
                  size_t max_len) {                                         \
        uint8_t rx[256], *p, len;                                           \
        int res =                                                           \
            _bose_query_get(transport, ctx, CMD1, CMD2, rx, 256, &p, &len); \
        if (res == 0) {                                                     \
            size_t c_len = (len > max_len - 1) ? max_len - 1 : len;         \
            memcpy(out_str, p, c_len);                                      \
            out_str[c_len] = '\0';                                          \
        }                                                                   \
        return res;                                                         \
    }

// =========================================================================
// 2.1 VOLUME
// =========================================================================

IMPLEMENT_BOSE_SETTING_CORE(bose_get_volume, bose_set_volume, 0x05, 0x05,
                            uint8_t, vol, 6, /* RX_LEN */
                            1,               /* GET_OFFSET */
                            {vol},           /* SET_PAYLOAD */
                            1,               /* SET_LEN */
                            INTENT_SET)

// =========================================================================
// 2.2 MODES
// =========================================================================

static void _bose_parse_mode(bose_mode* mode, const uint8_t* rx,
                             size_t rx_len) {
    mode->index = rx[4];
    mode->is_created_by_user = rx[7];
    mode->is_favourite = rx[9];

    char* name_start = (char*)&rx[10];
    size_t name_len = strlen(name_start);
    memcpy(mode->name, name_start, name_len);
    mode->name[name_len] = '\0';

    mode->anc_level = rx[rx_len - 5];
    mode->is_active_sense_enabled = rx[rx_len - 4];
    mode->immersive_voice_mode = rx[rx_len - 3];
    mode->is_wind_reduction_enabled = rx[rx_len - 1];
}

#define BOSE_CURRENT_MODE_INDEX_PAYLOAD(PARAM) (uint8_t)(mode_index), 0x01
IMPLEMENT_BOSE_SETTING_CORE(
    bose_get_current_mode_index, bose_set_current_mode, 0x1f, 0x03, uint8_t,
    mode_index, 5,                                 /* RX_LEN */
    0,                                             /* GET_OFFSET */
    {BOSE_CURRENT_MODE_INDEX_PAYLOAD(mode_index)}, /* SET_PAYLOAD */
    2,                                             /* SET_LEN */
    INTENT_MULTI)

int bose_get_informations_about_mode(bose_transport_fn transport, void* ctx,
                                     uint8_t mode_index, bose_mode* mode) {
    uint8_t tx[5] = {0x1f, 0x06, INTENT_GET, 0x01, mode_index};
    uint8_t rx[51];

    int res = transport(tx, 5, rx, 51, ctx);
    if (res != 0) return res;

    if (!_bose_validate_response_header(rx, 51, 0x1f, 0x06)) return -1;

    _bose_parse_mode(mode, rx, 51);
    return 0;
}

int bose_get_list_of_modes(bose_transport_fn transport, void* ctx,
                           uint8_t* current_mode,
                           uint8_t* is_remembering_last_mode,
                           bose_mode modes[10]) {
    uint8_t tx[4] = {0x1f, 0x01, INTENT_MULTI, 0x00};
    uint8_t rx[51];

    *current_mode = 0xff;
    *is_remembering_last_mode = 0;

    size_t modes_found = 0;

    // Phase 1: Wysłanie żądania inicjującego strumień
    int res = transport(tx, 4, rx, 51, ctx);
    if (res != 0) return res;

    // Słuchawki powinny odpowiedzieć intencją MORE (0x07) potwierdzającą start
    // sesji
    if (rx[2] != 0x07) {
        return -1;
    }

    while (1) {
        size_t rx_len = sizeof(rx) / sizeof(rx[0]);
        res = transport(NULL, 0, rx, 51, ctx);
        if (res != 0) return res;
        if (rx_len < 4) continue;

        uint8_t cmd1 = rx[0];
        uint8_t cmd2 = rx[1];
        uint8_t intent = rx[2];
        uint8_t len = rx[3];

        if (cmd1 == 0x1f && cmd2 == 0x01 && intent == INTENT_END) {
            break;
        }

        if (rx_len < (size_t)(4 + len)) continue;

        if (cmd1 == 0x1f && intent == INTENT_RESPONSE) {
            if (cmd2 == 0x03 && len >= 1)
                *current_mode = rx[4];
            else if (cmd2 == 0x05 && len >= 1)
                *is_remembering_last_mode = rx[4];
            else if (cmd2 == 0x06 && len == 0x2f && modes != NULL)
                _bose_parse_mode(&modes[modes_found++], rx, rx_len);
        }
    }
    return 0;
}

int bose_create_mode(bose_transport_fn transport, void* ctx, bose_mode mode) {
    uint8_t p[0x27] = {mode.index, 0x00, 0x0e};
    memset(&p[3], 0, 24);
    strncpy((char*)&p[3], mode.name, 24);

    p[35] = mode.anc_level;
    p[36] = 0x00;
    p[37] = mode.immersive_voice_mode;
    p[38] = mode.is_wind_reduction_enabled;

    enum { RX_LEN = 51 };
    uint8_t rx[RX_LEN];
    int res = _bose_query_set(transport, ctx, 0x1f, 0x06, p, 0x27, rx, RX_LEN,
                              NULL, INTENT_SET);
    // if (res == 0 && mode_confirm) {
    //     _bose_parse_mode(mode_confirm, rx, RX_LEN);
    // }
    return res;
}

static int _bose_transport_and_parse_favourites(bose_transport_fn transport,
                                                uint8_t* tx, size_t tx_len,
                                                void* ctx, uint16_t* mask) {
    uint8_t rx[7];
    int res = transport(tx, tx_len, rx, 7, ctx);

    if (res == 0 && _bose_validate_response_header(rx, 7, 0x1f, 0x08)) {
        if (mask) *mask = (uint16_t)(rx[6] | (rx[5] << 8));
        return 0;
    }
    return -1;
}

int bose_get_favourites(bose_transport_fn transport, void* ctx,
                        uint16_t* fav_mask) {
    uint8_t tx[4] = {0x1f, 0x08, INTENT_GET, 0x00};
    return _bose_transport_and_parse_favourites(transport, tx, 4, ctx,
                                                fav_mask);
}

int bose_set_favourites(bose_transport_fn transport, void* ctx,
                        uint16_t fav_mask) {
    uint8_t tx[7] = {0x1f,
                     0x08,
                     INTENT_SET,
                     0x03,
                     0x0a,
                     (uint8_t)(fav_mask & 0xff),
                     (uint8_t)((fav_mask >> 8) & 0xff)};

    return _bose_transport_and_parse_favourites(transport, tx, 7, ctx, NULL);
}

int bose_delete_mode(bose_transport_fn transport, void* ctx,
                     uint8_t mode_index) {
    uint8_t rx[4];
    return _bose_query_set(transport, ctx, 0x1f, 0x09, &mode_index, 1, rx, 4,
                           NULL, INTENT_SET);
}

IMPLEMENT_BOSE_BOOL_SETTING(bose_get_remember_last_mode,
                            bose_set_remember_last_mode, 0x1f, 0x05)

// =========================================================================
// 2.3 IMMERSION MODE
// =========================================================================

IMPLEMENT_BOSE_SETTING_CORE(bose_get_current_immersion_mode,
                            bose_set_immersion_mode, 0x05, 0x0f, uint8_t,
                            immersion_mode, 5, /* RX_LEN */
                            0,                 /* GET_OFFSET */
                            {immersion_mode},  /* SET_PAYLOAD */
                            1,                 /* SET_LEN */
                            INTENT_SET)

int bose_get_immersion_calibration(bose_transport_fn transport, void* ctx,
                                   uint8_t xyz_calib[98]) {
    uint8_t tx[4] = {0x05, 0x11, INTENT_GET, 0x00};
    uint8_t rx[0x62 + 4];

    int res = transport(tx, 4, rx, 0x62 + 4, ctx);
    if (res != 0) return res;

    if (_bose_validate_response_header(rx, 0x62 + 4, 0x05, 0x11)) {
        memcpy(xyz_calib, &rx[4], 0x62);
        return 0;
    }
    return -1;
}

int bose_calibrate_immersion_mode(bose_transport_fn transport, void* ctx) {
    uint8_t tx[4] = {0x05, 0x11, INTENT_MULTI, 0x00};
    uint8_t rx[5];
    int res = transport(tx, 4, rx, 5, ctx);
    if (res != 0) return res;
    return transport(NULL, 0, rx, 5, ctx);
}

// =========================================================================
// 2.4 EQUALIZER
// =========================================================================

static int _bose_transport_and_parse_equalizer_settings(
    bose_transport_fn transport, uint8_t* tx, size_t tx_len, void* ctx,
    uint8_t eq[3]) {
    uint8_t rx[16];
    int res = transport(tx, tx_len, rx, 16, ctx);
    if (res != 0) return res;

    if (_bose_validate_response_header(rx, 16, 0x01, 0x07)) {
        if (eq) {
            eq[0] = rx[6];
            eq[1] = rx[10];
            eq[2] = rx[14];
        }
        return 0;
    }
    return -1;
}

int bose_get_equalizer_settings(bose_transport_fn transport, void* ctx,
                                uint8_t eq[3]) {
    uint8_t tx[4] = {0x01, 0x07, INTENT_GET, 0x00};
    return _bose_transport_and_parse_equalizer_settings(transport, tx, 4, ctx,
                                                        eq);
}

int bose_set_equalizer_settings(bose_transport_fn transport, void* ctx,
                                uint8_t band, uint8_t value) {
    uint8_t tx[6] = {0x01, 0x07, INTENT_SET, 0x02, value, band};
    return _bose_transport_and_parse_equalizer_settings(transport, tx, 6, ctx,
                                                        NULL);
}

// =========================================================================
// 2.5 SHORTCUT
// =========================================================================

#define BOSE_SHORTCUT_PAYLOAD(PARAM) 0x80, 0x09, (uint8_t)(PARAM)

IMPLEMENT_BOSE_SETTING_CORE(
    bose_get_current_shortcut, bose_set_shortcut, 0x01, 0x09, uint8_t,
    shortcut_type, 11,                      /* RX_LEN */
    2,                                      /* GET_OFFSET */
    {BOSE_SHORTCUT_PAYLOAD(shortcut_type)}, /* SET_PAYLOAD */
    3,                                      /* SET_LEN */
    INTENT_SET)

// =========================================================================
// 2.6 SETTINGS
// =========================================================================

int bose_get_device_name(bose_transport_fn transport, void* ctx,
                         char name[26]) {
    uint8_t rx[0x1A + 4], *p, name_len;
    int res = _bose_query_get(transport, ctx, 0x01, 0x02, rx, 0x1A + 4, &p,
                              &name_len);
    if (res == 0) {
        name_len = name_len - 1;  // first payload byte is always 0x00
        memcpy(name, &p[1], name_len);
        name[name_len] = '\0';
    }
    return res;
}

int bose_set_device_name(bose_transport_fn transport, void* ctx,
                         const char* name) {
    uint8_t p[0x1A], rx[0x1A + 4];
    size_t len = strlen(name);
    if (len > 0x1A) len = 0x1A;
    memcpy(&p[0], name, len);
    return _bose_query_set(transport, ctx, 0x01, 0x02, p, 0x1A, rx, 0x1A + 4,
                           NULL, INTENT_SET);
}

#define BOSE_MICROPHONE_LEVEL_PAYLOAD(PARAM) 0x01, (uint8_t)(PARAM)
IMPLEMENT_BOSE_SETTING_CORE(
    bose_get_microphone_monitoring_level, bose_set_microphone_monitoring_level,
    0x01, 0x0b, uint8_t, level, 7,          /* RX_LEN */
    1,                                      /* GET_OFFSET */
    {BOSE_MICROPHONE_LEVEL_PAYLOAD(level)}, /* SET_PAYLOAD */
    2,                                      /* SET_LEN */
    INTENT_SET)

int bose_get_auto_off_time(bose_transport_fn transport, void* ctx,
                           uint32_t* seconds) {
    uint8_t rx[7], *p;
    int res = _bose_query_get(transport, ctx, 0x01, 0x04, rx, 7, &p, NULL);
    if (res == 0) {
        if (p[0] == 0x00 && p[2] == 0x05)
            *seconds = 24 * 3600;
        else
            *seconds = p[0] * 60;
    }
    return res;
}

int bose_set_auto_off_time(bose_transport_fn transport, void* ctx,
                           uint32_t seconds) {
    uint32_t minutes = seconds / 60;
    uint8_t p[2] = {(uint8_t)(minutes & 0xff),
                    (uint8_t)((minutes >> 8) & 0xff)};
    uint8_t rx[7];

    return _bose_query_set(transport, ctx, 0x01, 0x04, p,
                           (minutes <= 0xff) ? 1 : 2, rx, 7, NULL, INTENT_SET);
}

IMPLEMENT_BOSE_BOOL_SETTING(bose_get_auto_stopping_music,
                            bose_set_auto_stopping_music, 0x01, 0x18)
IMPLEMENT_BOSE_BOOL_SETTING(bose_get_auto_call_answering,
                            bose_set_auto_call_answering, 0x01, 0x1b)

int bose_get_voice_prompts_options(bose_transport_fn transport, void* ctx,
                                   bose_voice_prompts_options* prompts) {
    uint8_t tx[4] = {0x01, 0x03, 0x01, 0x00};
    uint8_t rx[11];

    int res = transport(tx, 4, rx, 11, ctx);
    if (res != 0) return res;

    if (_bose_validate_response_header(rx, 11, 0x01, 0x03)) {
        prompts->is_default_language = (rx[4] >> 6) & 1;
        prompts->device_prompts_enabled = (rx[4] >> 5) & 1;
        prompts->language_code = rx[4] & 0b00011111;
        prompts->battery_info_on_power_up = rx[10];
        return 0;
    }
    return -1;
}

int bose_set_voice_prompts_options(bose_transport_fn transport, void* ctx,
                                   bose_voice_prompts_options prompts) {
    uint8_t bits = (prompts.device_prompts_enabled ? 0b00100000 : 0x00) |
                   (uint8_t)(prompts.language_code & 0b00011111);
    uint8_t tx[6] = {0x01, 0x03, INTENT_SET,
                     0x02, bits, prompts.battery_info_on_power_up};
    uint8_t rx[11];
    return transport(tx, 6, rx, 11, ctx);
}

// =========================================================================
// 2.7 BLUETOOTH
// =========================================================================

IMPLEMENT_BOSE_BOOL_SETTING(bose_are_multipoint_connections_enabled,
                            bose_set_multipoint_connections, 0x01, 0x0a)

int bose_get_paired_devices_identifiers(bose_transport_fn transport, void* ctx,
                                        uint8_t device_ids[][6],
                                        size_t* devices_len) {
    uint8_t rx[256], *p;
    uint8_t p_len;

    if (*devices_len > 0 && device_ids != NULL) {
        memset(device_ids, 0, *devices_len * 6);
    }

    int res = _bose_query_get(transport, ctx, 0x04, 0x04, rx, 256, &p, &p_len);
    if (res != 0) {
        return res;
    }
    if (p_len < 1) {
        return -2;
    }
    size_t total_devices_in_payload = (p_len - 1) / 6;
    size_t devices_to_copy = total_devices_in_payload > *devices_len
                                 ? *devices_len
                                 : total_devices_in_payload;

    *devices_len = total_devices_in_payload;

    for (size_t i = 0; i < devices_to_copy; i++) {
        memcpy(device_ids[i], &p[1 + (i * 6)], 6);
    }

    return 0;
}

int bose_get_paired_device_info(bose_transport_fn transport, void* ctx,
                                const uint8_t target_id[6],
                                bose_paired_device_info* info) {
    uint8_t tx[10] = {0x04, 0x05, INTENT_GET, 0x06};
    memcpy(&tx[4], target_id, 6);

    uint8_t rx
        [128];  // TODO:
                // https://github.com/docentYT/Bose-QuietComfort-Ultra-Protocol/issues/1

    int res = transport(tx, 10, rx, 128, ctx);
    if (res != 0) return res;

    if (_bose_validate_response_header(rx, 256, 0x04, 0x05)) {
        info->is_connected = rx[10];
        size_t name_len = rx[3] - 9;
        if (name_len > 63)
            name_len =
                63;  // TODO:
                     // https://github.com/docentYT/Bose-QuietComfort-Ultra-Protocol/issues/1
        memcpy(info->name, &rx[13], name_len);
        info->name[name_len] = '\0';
        return 0;
    }
    return -1;
}

// =========================================================================
// 2.8 INFORMATIONS
// =========================================================================

int bose_get_current_playing_media_info(bose_transport_fn transport, void* ctx,
                                        char* title, size_t max_title,
                                        char* artist, size_t max_artist) {
    uint8_t tx[4] = {0x05, 0x06, INTENT_MULTI, 0x00};
    uint8_t rx[256];

    int res = transport(tx, 4, rx, 256, ctx);
    if (res != 0) return res;

    if (rx[2] != 0x07) {
        return -1;
    }

    title[0] = '\0';
    artist[0] = '\0';

    while (1) {
        size_t rx_len = sizeof(rx) / sizeof(rx[0]);
        res = transport(NULL, 0, rx, 256, ctx);
        if (res != 0) return res;
        if (rx_len < 4) continue;

        uint8_t cmd1 = rx[0];
        uint8_t cmd2 = rx[1];
        uint8_t intent = rx[2];
        uint8_t payload_l = rx[3];

        if (cmd1 == 0x05 && cmd2 == 0x06 && intent == INTENT_END) {
            break;
        }

        if (cmd1 == 0x05 && cmd2 == 0x06 && intent == INTENT_RESPONSE &&
            payload_l >= 2) {
            char* dest = (rx[4] == 0x00) ? title : artist;
            size_t max_l = (rx[4] == 0x00) ? max_title : max_artist;

            if (max_l > 0) {
                size_t len = (payload_l > max_l) ? max_l : payload_l;
                memcpy(dest, &rx[5], len - 1);
                dest[len - 1] = '\0';
            }
        }
    }

    return 0;
}

IMPLEMENT_BOSE_STR_GETTER(
    bose_get_firmware_version, 0x00,
    0x05)  // TODO:
           // https://github.com/docentYT/Bose-QuietComfort-Ultra-Protocol/issues/2
IMPLEMENT_BOSE_STR_GETTER(
    bose_get_serial_number, 0x00,
    0x07)  // TODO:
           // https://github.com/docentYT/Bose-QuietComfort-Ultra-Protocol/issues/3

int bose_get_product_guid(bose_transport_fn transport, void* ctx,
                          uint8_t guid[16]) {
    uint8_t tx[4] = {0x00, 0x0c, INTENT_GET, 0x00};
    uint8_t rx[0x10 + 4];

    int res = transport(tx, 4, rx, 0x10 + 4, ctx);
    if (res != 0) return res;

    if (_bose_validate_response_header(rx, 0x10 + 4, 0x00, 0x0c)) {
        memcpy(guid, &rx[4], 0x10);
        return 0;
    }
    return -1;
}