#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "bose_qc_ultra.h"

typedef struct {
    uint8_t last_tx[256];
    size_t last_tx_len;
    uint8_t current_volume;
    uint8_t current_mode;
    bose_mode modes[10];
    uint8_t immersion_mode;
    uint8_t eq_low, eq_mid, eq_high;
    uint8_t shortcut;
    char device_name[64];
    uint8_t mic_monitoring;
    uint16_t auto_off;
    uint8_t auto_stop_music;
    uint8_t auto_call_answering;
    uint8_t remember_last_mode;
    uint8_t multipoint_enabled;
    uint16_t favourites;
    uint8_t guid[16];
    bose_voice_prompts_options voice_prompts_options;
    char paired_device_ids[4][6];
    uint8_t paired_device_len;
} mock_ctx_t;

typedef enum {
    _BOSE_INTENT_GET = 0x01,
    _BOSE_INTENT_SET = 0x02,
    _BOSE_INTENT_RESPONSE = 0x03,
    _BOSE_INTENT_NOTFOUND = 0x04,
    _BOSE_INTENT_MULTI = 0x05,
    _BOSE_INTENT_END = 0x06,
    _BOSE_INTENT_MORE = 0x07
} _bose_intent_t;

static bose_mode make_none(uint8_t index) {
    bose_mode m = {
        .index = index,
        .is_created_by_user = 1,
        .is_favourite = 0,
        .name = "None",
        .anc_level = 0x0a,
        .is_active_sense_enabled = 0,
        .immersive_voice_mode = 0,
        .is_wind_reduction_enabled = 0,
    };
    return m;
}

static void _bose_build_frame(uint8_t c1, uint8_t c2, uint8_t intent,
                              const uint8_t* payload, size_t payload_len,
                              uint8_t* rx) {
    rx[0] = c1;
    rx[1] = c2;
    rx[2] = intent;
    rx[3] = (uint8_t)payload_len;
    if (payload_len > 0 && payload) memcpy(&rx[4], payload, payload_len);
}

static void _bose_fill_mode_payload(mock_ctx_t* m, uint8_t mode_index,
                                    uint8_t payload[47]) {
    memset(payload, 0, 47);
    payload[0] = mode_index;
    payload[2] = 0x01;
    payload[3] = m->modes[mode_index].is_created_by_user;
    payload[5] = m->modes[mode_index].is_favourite;

    memcpy(&payload[6], m->modes[mode_index].name,
           strlen(m->modes[mode_index].name));

    payload[41] = 0x02;
    payload[42] = m->modes[mode_index].anc_level;
    payload[43] = m->modes[mode_index].is_active_sense_enabled;
    payload[44] = m->modes[mode_index].immersive_voice_mode;
    payload[46] = m->modes[mode_index].is_wind_reduction_enabled;
}

typedef int (*mock_handler_t)(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                              uint8_t* rx, uint8_t intent);

// =========================================================================
// 2.1 VOLUME
// =========================================================================
// 2.1.1 Get current volume
static int _handle_volume(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                          uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 5);
        m->current_volume = tx[4];
    }
    uint8_t p[2] = {0x1f, m->current_volume};
    _bose_build_frame(0x05, 0x05, _BOSE_INTENT_RESPONSE, p, 2, rx);
    return 0;
}

// =========================================================================
// 2.2 MODES
// =========================================================================
// 2.2.1 Get current mode index & 2.2.2 Set current mode
static int _handle_set_mode(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                            uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_MULTI) {
        assert(tx_len == 6);
        m->current_mode = tx[4];
        uint8_t p[] = {m->current_mode};
        _bose_build_frame(0x1f, 0x03, _BOSE_INTENT_END, p, 1, rx);
    } else {
        uint8_t p[] = {m->current_mode};
        _bose_build_frame(0x1f, 0x03, _BOSE_INTENT_RESPONSE, p, 1, rx);
    }
    return 0;
}

// 2.2.3 Get informations about mode
static int _handle_mode_info(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                             uint8_t* rx, uint8_t intent) {
    assert(tx_len == 5);
    uint8_t payload[0x2f];
    _bose_fill_mode_payload(m, tx[4], payload);
    _bose_build_frame(0x1f, 0x06, _BOSE_INTENT_RESPONSE, payload, 0x2f, rx);
    return 0;
}

// 2.2.4 Get list of modes
static int _handle_list_modes(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                              uint8_t* rx, uint8_t intent) {
    static int step = 0;
    if (tx_len > 0) step = 0;

    if (step == 0)
        _bose_build_frame(0x1f, 0x01, _BOSE_INTENT_MORE, NULL, 0, rx);
    else if (step == 1) {
        uint8_t p[] = {0x31, 0x2e, 0x30, 0x2e, 0x30};
        _bose_build_frame(0x1f, 0x00, _BOSE_INTENT_RESPONSE, p, 5, rx);
    } else if (step == 2) {
        uint8_t p[] = {0x03, 0x07, 0x00, 0x00, 0x00, 0x1f, 0x02};
        _bose_build_frame(0x1f, 0x02, _BOSE_INTENT_RESPONSE, p, 7, rx);
    } else if (step == 3) {
        uint8_t p[] = {m->current_mode};
        _bose_build_frame(0x1f, 0x03, _BOSE_INTENT_RESPONSE, p, 1, rx);
    } else if (step == 4) {
        uint8_t p[] = {m->remember_last_mode};
        _bose_build_frame(0x1f, 0x05, _BOSE_INTENT_RESPONSE, p, 1, rx);
    } else if (step >= 5 && step <= 14) {
        uint8_t payload[47];
        _bose_fill_mode_payload(m, step - 5, payload);
        _bose_build_frame(0x1f, 0x06, _BOSE_INTENT_RESPONSE, payload, 47, rx);
    } else if (step == 15) {
        uint8_t p[] = {0x0a, 0x03, 0xff};
        _bose_build_frame(0x1f, 0x08, _BOSE_INTENT_RESPONSE, p, 3, rx);
    } else if (step == 16)
        _bose_build_frame(0x1f, 0x01, _BOSE_INTENT_END, NULL, 0, rx);

    step++;
    return 0;
}

// 2.2.5 Create mode
static int _handle_create_mode(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                               uint8_t* rx, uint8_t intent) {
    assert(tx_len == 43);
    uint8_t payload[0x2f];

    m->modes[tx[4]].is_created_by_user = 1;
    m->modes[tx[4]].anc_level = tx[43 - 4];
    m->modes[tx[4]].immersive_voice_mode = tx[43 - 2];
    m->modes[tx[4]].is_wind_reduction_enabled = tx[43 - 1];

    size_t name_len = strlen(m->modes[tx[4]].name);
    memcpy(m->modes[tx[4]].name, &tx[7], name_len);
    m->modes[tx[4]].name[name_len] = '\0';

    _bose_fill_mode_payload(m, tx[4], payload);

    _bose_build_frame(0x1f, 0x06, _BOSE_INTENT_RESPONSE, payload, 0x2f, rx);
    return 0;
}

// 2.2.6 Get favourites & 2.2.7 Set favourites
static int _handle_favs(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                        uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        uint8_t low = tx[5];
        uint8_t high = tx[6];
        m->favourites = (uint16_t)(low | (high << 8));
    }
    uint8_t p[] = {
        0x0a,
        (uint8_t)(m->favourites >> 8),
        (uint8_t)(m->favourites & 0xFF),
    };
    _bose_build_frame(0x1f, 0x08, _BOSE_INTENT_RESPONSE, p, 3, rx);
    return 0;
}

// 2.2.8 Delete mode
static int _handle_delete_mode(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                               uint8_t* rx, uint8_t intent) {
    m->modes[tx[4]] = make_none(tx[4]);
    _bose_build_frame(0x1f, 0x09, _BOSE_INTENT_END, NULL, 0, rx);
    return 0;
}

// 2.2.9 Get remember last mode & 2.2.10 Set remember last mode
static int _handle_remember_mode(mock_ctx_t* m, const uint8_t* tx,
                                 size_t tx_len, uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 5);
        m->remember_last_mode = tx[4];
    }
    uint8_t p[] = {m->remember_last_mode};
    _bose_build_frame(0x1f, 0x05, _BOSE_INTENT_RESPONSE, p, 1, rx);
    return 0;
}

// =========================================================================
// 2.3 IMMERSION MODE
// =========================================================================
// 2.3.1 Get current immersion mode & 2.3.2 Set immersion mode
static int _handle_immersion(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                             uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 5);
        m->immersion_mode = tx[4];
    }
    uint8_t p[] = {m->immersion_mode};
    _bose_build_frame(0x05, 0x0f, _BOSE_INTENT_RESPONSE, p, 1, rx);
    return 0;
}

// 2.3.3 Get current immersion mode calibration & 2.3.4 Calibrate immersion mode
static int _handle_immersion_calib(mock_ctx_t* m, const uint8_t* tx,
                                   size_t tx_len, uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_GET) {
        uint8_t p[0x62];
        memset(p, 0x03, 0x62);  // Random data, only for testing purpose
        _bose_build_frame(0x05, 0x11, _BOSE_INTENT_RESPONSE, p, 0x62, rx);
    } else {
        static int step = 0;
        if (tx_len > 0) step = 0;
        if (step == 0)
            _bose_build_frame(0x05, 0x11, _BOSE_INTENT_MORE, NULL, 0, rx);
        else {
            uint8_t p[] = {0x01};
            _bose_build_frame(0x05, 0x11, _BOSE_INTENT_END, p, 1, rx);
        }
        step++;
    }
    return 0;
}

// =========================================================================
// 2.4 EQUALIZER
// =========================================================================
// 2.4.1 Get equalizer settings & 2.4.2 Set equalizer settings
static int _handle_eq(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                      uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 6);
        assert(tx[5] < 3);
        uint8_t* fields[] = {&m->eq_low, &m->eq_mid, &m->eq_high};
        *fields[tx[5]] = tx[4];
    }
    uint8_t p[0x0c] = {0xf6,      0x0a, m->eq_low, 0x00, 0xf6,       0x0a,
                       m->eq_mid, 0x01, 0xf6,      0x0a, m->eq_high, 0x02};
    _bose_build_frame(0x01, 0x07, _BOSE_INTENT_RESPONSE, p, 0x0c, rx);
    return 0;
}

// =========================================================================
// 2.5 SHORTCUT
// =========================================================================
// 2.5.1 Get current shortcut & 2.5.2 Set shortcut
static int _handle_shortcut(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                            uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 7);
        m->shortcut = tx[6];
    }
    uint8_t p[] = {0x80, 0x09, m->shortcut, 0x00, 0x09, 0x40, 0x0a};
    _bose_build_frame(0x01, 0x09, _BOSE_INTENT_RESPONSE, p, 7, rx);
    return 0;
}

// =========================================================================
// 2.6 SETTINGS
// =========================================================================
// 2.6.1 Device name
static int _handle_device_name(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                               uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 0x1A + 4);
        size_t len = tx[3] - 1;  // first payload byte is always 0x00
        memcpy(m->device_name, &tx[4], len);
        m->device_name[len] = '\0';
    }
    uint8_t payload[0x1A] = {0};
    size_t n_len = strlen(m->device_name);
    if (n_len > 0x1A) n_len = 0x1A;
    memcpy(&payload[1], m->device_name, n_len);
    _bose_build_frame(0x01, 0x02, _BOSE_INTENT_RESPONSE, payload, 0x1A, rx);
    return 0;
}

// 2.6.2 Level of microphone monitoring
static int _handle_mic_mon(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                           uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 6);
        m->mic_monitoring = tx[5];
    }
    uint8_t p[] = {0x01, m->mic_monitoring, 0x0f};
    _bose_build_frame(0x01, 0x0b, _BOSE_INTENT_RESPONSE, p, 3, rx);
    return 0;
}

// 2.6.3 Auto off time
static int _handle_auto_off(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                            uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        assert(tx[3] < 3);
        if (tx[3] == 1)
            m->auto_off = tx[4];
        else if (tx[3] == 2)
            m->auto_off =
                tx[4] |
                (tx[5]
                 << 8);  // little endian e.g. tx[4]=a0, tx[5]=05 -> 0x05A0
    }
    uint8_t p[] = {m->auto_off & 0xff, 0x00, (m->auto_off >> 8) & 0xff};
    _bose_build_frame(0x01, 0x04, _BOSE_INTENT_RESPONSE, p, 3, rx);
    return 0;
}

// 2.6.4 Auto stopping music & 2.6.5 Auto call answering & 2.7.1 Multipoint
// connections
static int _handle_single_byte_settings(mock_ctx_t* m, const uint8_t* tx,
                                        size_t tx_len, uint8_t* rx,
                                        uint8_t intent) {
    uint8_t cmd2 = tx_len ? tx[1] : m->last_tx[1];
    uint8_t* val = (cmd2 == 0x18) ? &m->auto_stop_music
                                  : ((cmd2 == 0x1b) ? &m->auto_call_answering
                                                    : &m->multipoint_enabled);
    if (intent == _BOSE_INTENT_SET) {
        assert(tx_len == 5);
        *val = tx[4];
    }
    uint8_t p[] = {*val};
    _bose_build_frame(0x01, cmd2, _BOSE_INTENT_RESPONSE, p, 1, rx);
    return 0;
}

// 2.6.6 Voice prompts options
static int _handle_voice_prompts(mock_ctx_t* m, const uint8_t* tx,
                                 size_t tx_len, uint8_t* rx, uint8_t intent) {
    if (intent == _BOSE_INTENT_SET) {
        m->voice_prompts_options.is_default_language = (tx[4] >> 6) & 1;
        m->voice_prompts_options.device_prompts_enabled = (tx[4] >> 5) & 1;
        m->voice_prompts_options.language_code = tx[4] & 0b00011111;
        m->voice_prompts_options.battery_info_on_power_up = tx[5];
    }
    uint8_t p[7] = {
        ((m->voice_prompts_options.is_default_language & 1) << 6) |
            ((m->voice_prompts_options.device_prompts_enabled & 1) << 5) |
            (m->voice_prompts_options.language_code & 0x1F),
        0x00,
        0x01,
        0x81,
        0xe5,
        0x01,
        m->voice_prompts_options.battery_info_on_power_up};

    _bose_build_frame(0x01, 0x03, _BOSE_INTENT_RESPONSE, p, 7, rx);
    return 0;
}

// =========================================================================
// 2.7 BLUETOOTH MULTIPOINT & PAIRS
// =========================================================================
// 2.7.2 Get paired devices identifiers & 2.7.3 Get paired device info
static int _handle_paired_devices(mock_ctx_t* m, const uint8_t* tx,
                                  size_t tx_len, uint8_t* rx, uint8_t intent) {
    uint8_t cmd2 = tx_len ? tx[1] : m->last_tx[1];
    if (cmd2 == 0x04) {
        uint8_t p[10 * 6 + 1] = {0x03};
        for (int i = 0; i < m->paired_device_len; i++) {
            memcpy(&p[i * 6 + 1], &m->paired_device_ids[i], 6);
        }
        _bose_build_frame(0x04, 0x04, _BOSE_INTENT_RESPONSE, p, 13, rx);
    } else {
        uint8_t p[14] = {0x64, 0x89, 0xf1, 0x26, 0x8e, 0x8e, 0x01,
                         0x02, 0x03, 'P',  'h',  'o',  'n',  'e'};
        _bose_build_frame(0x04, 0x05, _BOSE_INTENT_RESPONSE, p, 14, rx);
    }
    return 0;
}

// =========================================================================
// 2.8 INFORMATIONS
// =========================================================================
// 2.8.1 Get current playing media informations
static int _handle_media_info(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                              uint8_t* rx, uint8_t intent) {
    static int step = 0;
    if (tx_len > 0) step = 0;
    if (step == 0)
        _bose_build_frame(0x05, 0x06, _BOSE_INTENT_MORE, NULL, 0, rx);
    else if (step == 1) {
        uint8_t p[] = {0x00, 'S', 'o', 'n', 'g', ' ', '1'};
        _bose_build_frame(0x05, 0x06, _BOSE_INTENT_RESPONSE, p, 7, rx);
    } else if (step == 2) {
        uint8_t p[] = {0x01, 'A', 'r', 't', 'i', 's', 't', ' ', 'A'};
        _bose_build_frame(0x05, 0x06, _BOSE_INTENT_RESPONSE, p, 9, rx);
    } else
        _bose_build_frame(0x05, 0x06, _BOSE_INTENT_END, NULL, 0, rx);
    step++;
    return 0;
}

// 2.8.2 Get firmware version & 2.8.3 Get headphones serial number
static int _handle_info_strings(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                                uint8_t* rx, uint8_t intent) {
    uint8_t cmd2 = tx_len ? tx[1] : m->last_tx[1];
    const char* str = (cmd2 == 0x05) ? "1.6.7+g6ebabd2" : "SN1234567890";
    _bose_build_frame(0x00, cmd2, _BOSE_INTENT_RESPONSE, (const uint8_t*)str,
                      strlen(str), rx);
    return 0;
}

// 2.8.4 Get product GUID
static int _handle_guid(mock_ctx_t* m, const uint8_t* tx, size_t tx_len,
                        uint8_t* rx, uint8_t intent) {
    _bose_build_frame(0x00, 0x0c, _BOSE_INTENT_RESPONSE, m->guid, 0x10, rx);
    return 0;
}

typedef struct {
    uint8_t cmd1;
    uint8_t cmd2;
    mock_handler_t handler;
} dispatch_entry_t;

static const dispatch_entry_t dispatch_table[] = {
    {0x05, 0x05, _handle_volume},
    {0x1f, 0x06, _handle_mode_info},
    {0x1f, 0x01, _handle_list_modes},
    {0x1f, 0x03, _handle_set_mode},
    {0x1f, 0x08, _handle_favs},
    {0x1f, 0x09, _handle_delete_mode},
    {0x1f, 0x05, _handle_remember_mode},
    {0x05, 0x0f, _handle_immersion},
    {0x05, 0x11, _handle_immersion_calib},
    {0x01, 0x07, _handle_eq},
    {0x01, 0x09, _handle_shortcut},
    {0x01, 0x02, _handle_device_name},
    {0x01, 0x0b, _handle_mic_mon},
    {0x01, 0x04, _handle_auto_off},
    {0x01, 0x18, _handle_single_byte_settings},
    {0x01, 0x1b, _handle_single_byte_settings},
    {0x01, 0x0a, _handle_single_byte_settings},
    {0x01, 0x03, _handle_voice_prompts},
    {0x04, 0x04, _handle_paired_devices},
    {0x04, 0x05, _handle_paired_devices},
    {0x05, 0x06, _handle_media_info},
    {0x00, 0x05, _handle_info_strings},
    {0x00, 0x07, _handle_info_strings},
    {0x00, 0x0c, _handle_guid},
};

int mock_transport(const uint8_t* tx, size_t tx_len, uint8_t* rx, size_t rx_len,
                   void* user_ctx) {
    mock_ctx_t* m = (mock_ctx_t*)user_ctx;

    // Store last frame for multi result endpoints got by not providing tx
    if (tx_len > 0) {
        memcpy(m->last_tx, tx, tx_len);
        m->last_tx_len = tx_len;
    }

    uint8_t cmd1 = tx_len ? tx[0] : m->last_tx[0];
    uint8_t cmd2 = tx_len ? tx[1] : m->last_tx[1];
    uint8_t intent = tx_len ? tx[2] : m->last_tx[2];

    // Special case: the same command for two different intents
    if (cmd1 == 0x1f && cmd2 == 0x06 && intent == _BOSE_INTENT_SET) {
        return _handle_create_mode(m, tx, tx_len, rx, intent);
    }

    size_t table_size = sizeof(dispatch_table) / sizeof(dispatch_table[0]);
    for (size_t i = 0; i < table_size; i++) {
        if (dispatch_table[i].cmd1 == cmd1 && dispatch_table[i].cmd2 == cmd2) {
            return dispatch_table[i].handler(m, tx, tx_len, rx, intent);
        }
    }

    return -1;
}