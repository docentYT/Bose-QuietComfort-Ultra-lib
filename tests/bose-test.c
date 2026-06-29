#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bose_qc_ultra.h"
#include "transport-mockup.h"
#include "unity.h"

static mock_ctx_t ctx;

void setUp(void) {
    memset(&ctx, 0, sizeof(mock_ctx_t));

    uint8_t default_guid[16] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
    memcpy(ctx.guid, default_guid, 16);

    ctx.voice_prompts_options.is_default_language = 1;
    ctx.voice_prompts_options.device_prompts_enabled = 1;
    ctx.voice_prompts_options.battery_info_on_power_up = 1;
    ctx.voice_prompts_options.language_code = 0x0001;

    memcpy(ctx.paired_device_ids[0], "111111", 6);
    memcpy(ctx.paired_device_ids[1], "222222", 6);
    ctx.paired_device_len = 2;

    ctx.current_volume = 0x10;
    strcpy(ctx.device_name, "Bose QC Ultra");
    ctx.shortcut = 0x0e;
    ctx.favourites = 0b0000000000000111;

    ctx.modes[0] = (bose_mode){.index = 0,
                               .is_created_by_user = 0,
                               .is_favourite = 1,
                               .anc_level = 0x0a,
                               .name = "Quiet",
                               .is_active_sense_enabled = 1,
                               .immersive_voice_mode = 0,
                               .is_wind_reduction_enabled = 1};

    ctx.modes[1] = (bose_mode){.index = 1,
                               .is_created_by_user = 0,
                               .is_favourite = 1,
                               .anc_level = 0,
                               .name = "Aware",
                               .is_active_sense_enabled = 1,
                               .immersive_voice_mode = 0,
                               .is_wind_reduction_enabled = 0};

    ctx.modes[2] = (bose_mode){.index = 2,
                               .is_created_by_user = 0,
                               .is_favourite = 1,
                               .anc_level = 0x0a,
                               .name = "Immersion",
                               .is_active_sense_enabled = 1,
                               .immersive_voice_mode = 2,
                               .is_wind_reduction_enabled = 1};

    for (int i = 3; i < 10; i++) {
        ctx.modes[i] = make_none(i);
    }
}

void tearDown(void) {}

static void assert_modes_equal(const bose_mode* expected,
                               const bose_mode* actual) {
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->index, actual->index,
                                    "Mode index mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->is_created_by_user,
                                    actual->is_created_by_user,
                                    "Mode is_created_by_user mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->is_favourite,
                                    actual->is_favourite,
                                    "Mode is_favourite mismatch");
    TEST_ASSERT_EQUAL_STRING_MESSAGE(expected->name, actual->name,
                                     "Mode name mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->anc_level, actual->anc_level,
                                    "Mode anc_level mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->is_active_sense_enabled,
                                    actual->is_active_sense_enabled,
                                    "Mode is_active_sense_enabled mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->immersive_voice_mode,
                                    actual->immersive_voice_mode,
                                    "Mode immersive_voice_mode mismatch");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(expected->is_wind_reduction_enabled,
                                    actual->is_wind_reduction_enabled,
                                    "Mode is_wind_reduction_enabled mismatch");
}

void test_bose_volume_get_and_set(void) {
    uint8_t vol = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_get_volume(mock_transport, &ctx, &vol));
    TEST_ASSERT_EQUAL_UINT8(ctx.current_volume, vol);

    vol = 0x0f;
    TEST_ASSERT_EQUAL_INT(0, bose_set_volume(mock_transport, &ctx, vol));
    TEST_ASSERT_EQUAL_UINT8(vol, ctx.current_volume);
}

void test_bose_modes_management(void) {
    uint8_t mode_index = 0;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_current_mode_index(mock_transport, &ctx, &mode_index));
    TEST_ASSERT_EQUAL_UINT8(ctx.current_mode, mode_index);

    mode_index = 0x03;
    TEST_ASSERT_EQUAL_INT(
        0, bose_set_current_mode(mock_transport, &ctx, mode_index));
    TEST_ASSERT_EQUAL_UINT8(mode_index, ctx.current_mode);

    bose_mode mode;
    TEST_ASSERT_EQUAL_INT(0, bose_get_informations_about_mode(
                                 mock_transport, &ctx, mode_index, &mode));
    assert_modes_equal(&ctx.modes[mode_index], &mode);

    uint8_t current_mode;
    uint8_t is_remembering_last_mode;
    bose_mode modes[10];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_list_of_modes(mock_transport, &ctx, &current_mode,
                                  &is_remembering_last_mode, modes));

    for (size_t i = 0; i < 10; i++) {
        assert_modes_equal(&ctx.modes[i], &modes[i]);
    }

    mode.index = 0x03;
    mode.is_wind_reduction_enabled = 0;
    mode.immersive_voice_mode = 0;
    mode.anc_level = 0x09;
    strcpy(mode.name, "Custom");
    TEST_ASSERT_EQUAL_INT(0, bose_create_mode(mock_transport, &ctx, mode));

    uint16_t fav_mask = 0;
    TEST_ASSERT_EQUAL_INT(0,
                          bose_get_favourites(mock_transport, &ctx, &fav_mask));
    TEST_ASSERT_EQUAL_UINT16(ctx.favourites, fav_mask);

    fav_mask = 0b0000000011111111;
    TEST_ASSERT_EQUAL_INT(0,
                          bose_set_favourites(mock_transport, &ctx, fav_mask));
    TEST_ASSERT_EQUAL_UINT16(fav_mask, ctx.favourites);

    uint8_t mode_to_delete = 0x03;
    TEST_ASSERT_EQUAL_INT(
        0, bose_delete_mode(mock_transport, &ctx, mode_to_delete));
    TEST_ASSERT_EQUAL_INT(0, bose_get_informations_about_mode(
                                 mock_transport, &ctx, mode_to_delete, &mode));
    bose_mode null_mode = make_none(mode_to_delete);
    assert_modes_equal(&null_mode, &mode);

    uint8_t remember_last = 0;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_remember_last_mode(mock_transport, &ctx, &remember_last));
    TEST_ASSERT_EQUAL_UINT8(ctx.remember_last_mode, remember_last);

    remember_last = !remember_last;
    TEST_ASSERT_EQUAL_INT(
        0, bose_set_remember_last_mode(mock_transport, &ctx, remember_last));
    TEST_ASSERT_EQUAL_UINT8(remember_last, ctx.remember_last_mode);
}

void test_bose_immersion_mode(void) {
    uint8_t immersion_mode = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_get_current_immersion_mode(
                                 mock_transport, &ctx, &immersion_mode));
    TEST_ASSERT_EQUAL_UINT8(ctx.immersion_mode, immersion_mode);

    TEST_ASSERT_EQUAL_INT(0,
                          bose_set_immersion_mode(mock_transport, &ctx, 0x01));
    TEST_ASSERT_EQUAL_INT(0, bose_get_current_immersion_mode(
                                 mock_transport, &ctx, &immersion_mode));
    TEST_ASSERT_EQUAL_UINT8(ctx.immersion_mode, immersion_mode);

    uint8_t xyz_calib[0x62];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_immersion_calibration(mock_transport, &ctx, xyz_calib));
    for (size_t i = 0; i < sizeof(xyz_calib); i++) {
        TEST_ASSERT_EQUAL_UINT8(0x03, xyz_calib[i]);
    }

    TEST_ASSERT_EQUAL_INT(0,
                          bose_calibrate_immersion_mode(mock_transport, &ctx));
}

void test_bose_equalizer(void) {
    uint8_t eq[3];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_equalizer_settings(mock_transport, &ctx, eq));

    TEST_ASSERT_TRUE(eq[0] <= 0x0a || eq[0] >= 0xf6);
    TEST_ASSERT_TRUE(eq[1] <= 0x0a || eq[1] >= 0xf6);
    TEST_ASSERT_TRUE(eq[2] <= 0x0a || eq[2] >= 0xf6);

    TEST_ASSERT_EQUAL_UINT8(ctx.eq_low, eq[0]);
    TEST_ASSERT_EQUAL_UINT8(ctx.eq_mid, eq[1]);
    TEST_ASSERT_EQUAL_UINT8(ctx.eq_high, eq[2]);

    TEST_ASSERT_EQUAL_INT(
        0, bose_set_equalizer_settings(mock_transport, &ctx, 2, 0x05));
    TEST_ASSERT_EQUAL_UINT8(0x05, ctx.eq_high);
}

void test_bose_shortcut(void) {
    uint8_t shortcut_type = 0;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_current_shortcut(mock_transport, &ctx, &shortcut_type));
    TEST_ASSERT_TRUE(shortcut_type == 0x0e || shortcut_type == 0x03 ||
                     shortcut_type == 0x13 || shortcut_type == 0x01 ||
                     shortcut_type == 0x10);
    TEST_ASSERT_EQUAL_UINT8(ctx.shortcut, shortcut_type);

    TEST_ASSERT_EQUAL_INT(0, bose_set_shortcut(mock_transport, &ctx, 0x03));
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_current_shortcut(mock_transport, &ctx, &shortcut_type));
    TEST_ASSERT_EQUAL_UINT8(ctx.shortcut, shortcut_type);
}

void test_bose_general_settings(void) {
    char dev_name[0x1A];
    TEST_ASSERT_EQUAL_INT(0,
                          bose_get_device_name(mock_transport, &ctx, dev_name));
    TEST_ASSERT_EQUAL_STRING(ctx.device_name, dev_name);

    TEST_ASSERT_EQUAL_INT(
        0, bose_set_device_name(mock_transport, &ctx, "My QC Ultra"));
    TEST_ASSERT_EQUAL_INT(0,
                          bose_get_device_name(mock_transport, &ctx, dev_name));
    TEST_ASSERT_EQUAL_STRING(ctx.device_name, dev_name);

    uint8_t mic_monitor_level = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_get_microphone_monitoring_level(
                                 mock_transport, &ctx, &mic_monitor_level));
    TEST_ASSERT_TRUE(mic_monitor_level <= 3);
    TEST_ASSERT_EQUAL_UINT8(ctx.mic_monitoring, mic_monitor_level);

    TEST_ASSERT_EQUAL_INT(
        0, bose_set_microphone_monitoring_level(mock_transport, &ctx, 2));
    TEST_ASSERT_EQUAL_INT(0, bose_get_microphone_monitoring_level(
                                 mock_transport, &ctx, &mic_monitor_level));
    TEST_ASSERT_EQUAL_UINT8(ctx.mic_monitoring, mic_monitor_level);

    uint32_t auto_off_seconds = 0;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_auto_off_time(mock_transport, &ctx, &auto_off_seconds));
    TEST_ASSERT_EQUAL_UINT32(ctx.auto_off, auto_off_seconds);

    TEST_ASSERT_EQUAL_INT(0,
                          bose_set_auto_off_time(mock_transport, &ctx, 0x14));
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_auto_off_time(mock_transport, &ctx, &auto_off_seconds));
    TEST_ASSERT_EQUAL_UINT32(ctx.auto_off, auto_off_seconds);

    uint8_t auto_stop_music = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_get_auto_stopping_music(mock_transport, &ctx,
                                                          &auto_stop_music));
    TEST_ASSERT_TRUE(auto_stop_music == 0 || auto_stop_music == 1);
    TEST_ASSERT_EQUAL_UINT8(ctx.auto_stop_music, auto_stop_music);

    TEST_ASSERT_EQUAL_INT(0, bose_set_auto_stopping_music(mock_transport, &ctx,
                                                          !auto_stop_music));
    TEST_ASSERT_EQUAL_INT(0, bose_get_auto_stopping_music(mock_transport, &ctx,
                                                          &auto_stop_music));
    TEST_ASSERT_EQUAL_UINT8(ctx.auto_stop_music, auto_stop_music);

    uint8_t auto_call_answer = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_get_auto_call_answering(mock_transport, &ctx,
                                                          &auto_call_answer));
    TEST_ASSERT_TRUE(auto_call_answer == 0 || auto_call_answer == 1);
    TEST_ASSERT_EQUAL_UINT8(ctx.auto_call_answering, auto_call_answer);

    TEST_ASSERT_EQUAL_INT(0, bose_set_auto_call_answering(mock_transport, &ctx,
                                                          !auto_call_answer));
    TEST_ASSERT_EQUAL_INT(0, bose_get_auto_call_answering(mock_transport, &ctx,
                                                          &auto_call_answer));
    TEST_ASSERT_EQUAL_UINT8(ctx.auto_call_answering, auto_call_answer);

    bose_voice_prompts_options prompts;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_voice_prompts_options(mock_transport, &ctx, &prompts));
    TEST_ASSERT_TRUE(prompts.is_default_language == 0 ||
                     prompts.is_default_language == 1);
    TEST_ASSERT_TRUE(prompts.device_prompts_enabled == 0 ||
                     prompts.device_prompts_enabled == 1);
    TEST_ASSERT_TRUE(prompts.battery_info_on_power_up == 0 ||
                     prompts.battery_info_on_power_up == 1);

    TEST_ASSERT_EQUAL_UINT8(ctx.voice_prompts_options.is_default_language,
                            prompts.is_default_language);
    TEST_ASSERT_EQUAL_UINT8(ctx.voice_prompts_options.device_prompts_enabled,
                            prompts.device_prompts_enabled);
    TEST_ASSERT_EQUAL_UINT8(ctx.voice_prompts_options.battery_info_on_power_up,
                            prompts.battery_info_on_power_up);
    TEST_ASSERT_EQUAL_UINT16(ctx.voice_prompts_options.language_code,
                             prompts.language_code);

    prompts.device_prompts_enabled = 0;
    prompts.language_code = 0x0002;
    prompts.battery_info_on_power_up = 0;
    TEST_ASSERT_EQUAL_INT(
        0, bose_set_voice_prompts_options(mock_transport, &ctx, prompts));
    TEST_ASSERT_EQUAL_UINT8(0, ctx.voice_prompts_options.is_default_language);
    TEST_ASSERT_EQUAL_UINT16(prompts.language_code,
                             ctx.voice_prompts_options.language_code);
    TEST_ASSERT_EQUAL_UINT8(prompts.battery_info_on_power_up,
                            ctx.voice_prompts_options.battery_info_on_power_up);
}

void test_bose_bluetooth_settings(void) {
    uint8_t multipoint_enabled = 0;
    TEST_ASSERT_EQUAL_INT(0, bose_are_multipoint_connections_enabled(
                                 mock_transport, &ctx, &multipoint_enabled));
    TEST_ASSERT_TRUE(multipoint_enabled == 0 || multipoint_enabled == 1);
    TEST_ASSERT_EQUAL_UINT8(ctx.multipoint_enabled, multipoint_enabled);

    TEST_ASSERT_EQUAL_INT(0, bose_set_multipoint_connections(
                                 mock_transport, &ctx, !multipoint_enabled));
    TEST_ASSERT_EQUAL_INT(0, bose_are_multipoint_connections_enabled(
                                 mock_transport, &ctx, &multipoint_enabled));
    TEST_ASSERT_EQUAL_UINT8(ctx.multipoint_enabled, multipoint_enabled);

    uint8_t device_ids[4][6];
    size_t devices_len = 4;
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_paired_devices_identifiers(mock_transport, &ctx, device_ids,
                                               &devices_len));
    TEST_ASSERT_EQUAL_UINT32(ctx.paired_device_len, devices_len);
    for (size_t i = 0; i < devices_len; i++) {
        TEST_ASSERT_EQUAL_MEMORY(ctx.paired_device_ids[i], device_ids[i], 6);
    }

    bose_paired_device_info dev_info;
    uint8_t target_id[6] = {0x64, 0x89, 0xF1, 0x26, 0x8E, 0x8E};
    TEST_ASSERT_EQUAL_INT(0, bose_get_paired_device_info(mock_transport, &ctx,
                                                         target_id, &dev_info));
    TEST_ASSERT_TRUE(dev_info.is_connected == 0 || dev_info.is_connected == 1);
    TEST_ASSERT_EQUAL_STRING("Phone", dev_info.name);
}

void test_bose_device_information(void) {
    char media_title[128];
    char media_artist[128];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_current_playing_media_info(
               mock_transport, &ctx, media_title, sizeof(media_title),
               media_artist, sizeof(media_artist)));
    TEST_ASSERT_EQUAL_STRING("Song 1", media_title);
    TEST_ASSERT_EQUAL_STRING("Artist A", media_artist);

    char ver[32];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_firmware_version(mock_transport, &ctx, ver, sizeof(ver)));
    TEST_ASSERT_EQUAL_STRING("1.6.7+g6ebabd2", ver);

    char serial_num[64];
    TEST_ASSERT_EQUAL_INT(
        0, bose_get_serial_number(mock_transport, &ctx, serial_num,
                                  sizeof(serial_num)));
    TEST_ASSERT_EQUAL_STRING("SN1234567890", serial_num);

    uint8_t guid[16];
    TEST_ASSERT_EQUAL_INT(0, bose_get_product_guid(mock_transport, &ctx, guid));
    TEST_ASSERT_EQUAL_MEMORY(ctx.guid, guid, 16);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_bose_volume_get_and_set);
    RUN_TEST(test_bose_modes_management);
    RUN_TEST(test_bose_immersion_mode);
    RUN_TEST(test_bose_equalizer);
    RUN_TEST(test_bose_shortcut);
    RUN_TEST(test_bose_general_settings);
    RUN_TEST(test_bose_bluetooth_settings);
    RUN_TEST(test_bose_device_information);

    return UNITY_END();
}