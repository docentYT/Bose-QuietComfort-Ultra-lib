#ifndef BOSE_QC_ULTRA_H
#define BOSE_QC_ULTRA_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @typedef bose_transport_fn
 * @brief Transport callback used by all Bose QC Ultra API functions.
 *
 * This function pointer defines the low‑level I/O mechanism used to
 * communicate with the device (e.g., over a serial port, USB, or any
 * custom transport layer).  
 *
 * The library calls this function whenever it needs to send a command
 * frame and receive a response frame.
 *
 * @param tx_buf  Pointer to the buffer containing the bytes to transmit.
 * @param tx_len  Number of bytes to transmit from @p tx_buf.
 * @param rx_buf  Pointer to the buffer where the received response should be stored.
 * @param rx_len  Maximum number of bytes that may be written into @p rx_buf.
 * @param ctx     User‑defined context pointer passed to the transport
 *                implementation (e.g., a serial port handle or struct).
 *
 * @return 0, or a negative error code on failure.
 */
typedef int (*bose_transport_fn)(const uint8_t* tx_buf, size_t tx_len, uint8_t* rx_buf, size_t rx_len, void* ctx);

/**
 * @struct bose_mode
 * @brief Represents a single user mode stored on the Bose QC Ultra headphones.
 *
 * A mode contains ANC level, wind‑reduction settings, immersive audio
 * configuration, and metadata such as the mode name and whether it was
 * created by the user.
 */
typedef struct {
    uint8_t index;   /**< Index of the mode in the device's mode list. */
    uint8_t is_created_by_user;  /**< 1 if the mode was created by the user, 0 otherwise. */
    uint8_t is_favourite; /**< 1 if the mode is marked as favourite, 0 otherwise. */
    char name[35];                       /**< Ascii encoded mode name. Max strlen is 34 bytes. */
    uint8_t anc_level;                   /**< ANC level (0 - max, 10 - disabled). */
    uint8_t is_active_sense_enabled;     /**< 1 if active sense is enabled, 0 otherwise. */
    uint8_t immersive_voice_mode;        /**< Immersive voice mode (0 - off, 1 - still, 2 - motion). */
    uint8_t is_wind_reduction_enabled;   /**< 1 if wind reduction is enabled, 0 otherwise. */
} bose_mode;

/**
 * @struct bose_voice_prompts_options
 * @brief Configuration options for voice prompts on the Bose QC Ultra headphones.
 */
typedef struct {
     uint8_t is_default_language;      /**< 1 if the device uses the default language (english), 0 otherwise. */
    uint8_t device_prompts_enabled;   /**< 1 if voice prompts are enabled, 0 otherwise. */
    uint8_t battery_info_on_power_up; /**< 1 if battery level info on startup is enabled, 0 otherwise. */
    uint16_t language_code;           /**< Language identifier (refer to the protocol description https://github.com/docentYT/Bose-QuietComfort-Ultra-Protocol). */
} bose_voice_prompts_options;

/**
 * @struct bose_paired_device_info
 * @brief Information about a device paired with the Bose QC Ultra.
 */
typedef struct {
    uint8_t is_connected; /**< 1 if the device is currently connected, 0 otherwise. */
    char name[64];        /**< Ascii encoded name of the paired device. */
} bose_paired_device_info;


/**
 * @brief Retrieves the current volume level.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param vol        Output pointer where the volume level will be stored.
 *                   Range: 00-1f.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_volume(bose_transport_fn transport, void* ctx, uint8_t* vol);

/**
 * @brief Sets the volume level.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param vol        Volume level to set (00-1f).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_volume(bose_transport_fn transport, void* ctx, uint8_t vol);

/**
 * @brief Retrieves detailed information about a specific mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param mode_index  Index of the mode to retrieve.
 * @param mode        Output pointer to a bose_mode structure.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_informations_about_mode(bose_transport_fn transport,
                                     void* ctx,
                                     uint8_t mode_index,
                                     bose_mode* mode);

/**
 * @brief Retrieves the list of all modes stored on the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param current_mode             Output pointer for the active mode index.
 * @param is_remembering_last_mode Output pointer: 1 if enabled, 0 otherwise.
 * @param modes                    Output array of bose_mode structures. It should fit 10 bose_modes.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_list_of_modes(bose_transport_fn transport,
                           void* ctx,
                           uint8_t* current_mode,
                           uint8_t* is_remembering_last_mode,
                           bose_mode modes[10]);

/**
 * @brief Retrieves the index of the currently active mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param mode_index  Output pointer for the active mode index.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_current_mode_index(bose_transport_fn transport,
                                void* ctx,
                                uint8_t* mode_index);

/**
 * @brief Sets the currently active mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param mode_index  Index of the mode to activate.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_current_mode(bose_transport_fn transport,
                          void* ctx,
                          uint8_t mode_index);

/**
 * @brief Creates a new mode on the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param mode       Mode definition to create.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_create_mode(bose_transport_fn transport,
                     void* ctx,
                     bose_mode mode);

/**
 * @brief Retrieves the favourite mode mask.
 *
 * Each bit in the mask corresponds to a mode index.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param fav_mask   Output pointer to the favourites bitmask (1 if favourite, 0 otherwise). Bits are numerated from right.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_favourites(bose_transport_fn transport,
                        void* ctx,
                        uint16_t* fav_mask);

/**
 * @brief Sets the favourite mode mask.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param fav_mask   Bitmask of favourite modes: 1 to store mode as favourite, 0 otherwise. Bits are numerated from right.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_favourites(bose_transport_fn transport,
                        void* ctx,
                        uint16_t fav_mask);

/**
 * @brief Deletes a mode from the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param mode_index  Index of the mode to delete.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_delete_mode(bose_transport_fn transport,
                     void* ctx,
                     uint8_t mode_index);

/**
 * @brief Retrieves whether the device remembers the last used mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param remember_last  Output pointer: 1 if enabled, 0 otherwise.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_remember_last_mode(bose_transport_fn transport,
                                void* ctx,
                                uint8_t* remember_last);

/**
 * @brief Enables or disables remembering the last used mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param remember_last  1 to enable, 0 to disable.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_remember_last_mode(bose_transport_fn transport,
                                void* ctx,
                                uint8_t remember_last);

                                
/**
 * @brief Retrieves the currently active immersion mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param immersion_mode  Output pointer where the immersion mode value
 *                        will be stored (0 - off, 1 - still, 2 - motion).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_current_immersion_mode(bose_transport_fn transport,
                                    void* ctx,
                                    uint8_t* immersion_mode);

/**
 * @brief Sets the active immersion mode on the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param immersion_mode  Immersion mode value to set (0 - off, 1 - still, 2 - motion).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_immersion_mode(bose_transport_fn transport,
                            void* ctx,
                            uint8_t immersion_mode);

/**
 * @brief Retrieves the XYZ calibration values for immersion mode.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param xyz_calib   Output pointer to a 98-byte long array containing
 *                    calibration values.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_immersion_calibration(bose_transport_fn transport,
                                   void* ctx,
                                   uint8_t xyz_calib[98]);

/**
 * @brief Starts the immersion mode calibration process.
 *
 * The device performs internal calibration and updates its stored
 * calibration values. The head should be pointed forward during calibration.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_calibrate_immersion_mode(bose_transport_fn transport,
                                  void* ctx);


/**
 * @brief Retrieves the current equalizer settings.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param eq         Output array of three values:
 *                   eq[0] = low band,
 *                   eq[1] = mid band,
 *                   eq[2] = high band.
 *                   (00-0a for positive levels, f6-ff for negative levels)
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_equalizer_settings(bose_transport_fn transport,
                                void* ctx,
                                uint8_t eq[3]);

/**
 * @brief Sets a single equalizer band value.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param band       Band index:
 *                   - 0 = low
 *                   - 1 = mid
 *                   - 2 = high
 * @param value      Band value (00-0a for positive levels, f6-ff for negative levels).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_equalizer_settings(bose_transport_fn transport,
                                void* ctx,
                                uint8_t band,
                                uint8_t value);


/**
 * @brief Retrieves the currently configured shortcut action.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param shortcut_type  Output pointer where the shortcut type will be stored
 *  (0x0e - disabled, 0x03 - battery level, 0x13 - immersion mode, 0x01 - voice assistant, 0x10 - spotify shortcut).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_current_shortcut(bose_transport_fn transport,
                              void* ctx,
                              uint8_t* shortcut_type);

/**
 * @brief Sets the shortcut action on the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param shortcut_type  Shortcut type to set (0x0e - disabled, 0x03 - battery level, 0x13 - immersion mode, 0x01 - voice assistant, 0x10 - spotify shortcut).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_shortcut(bose_transport_fn transport,
                      void* ctx,
                      uint8_t shortcut_type);


/**
 * @brief Retrieves the device name stored on the Bose QC Ultra.
 *
 * The returned name is written as a UTF‑8 string. The caller must ensure
 * that the buffer is large enough to hold the full name including the
 * terminating null character.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param name       Output buffer where the ascii encoded device name will be stored. Max name length is 25.
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_device_name(bose_transport_fn transport, void* ctx, char name[26]);

/**
 * @brief Sets the device name on the Bose QC Ultra.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param name       Null‑terminated ascii encoded device name to set. Max name length is 26 chars.
 *
 * @return 0 on success, or a negative error code on failure.
 */

int bose_set_device_name(bose_transport_fn transport, void* ctx, const char* name);

/**
 * @brief Retrieves the microphone monitoring level.
 *
 * This value controls how much of the user's own voice is played back
 * during calls or voice interactions.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param level      Output pointer where the monitoring level will be stored.
 *                   0 - off, 1 - low, 2 - medium, 3 - high.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_microphone_monitoring_level(bose_transport_fn transport,
                                         void* ctx,
                                         uint8_t* level);

/**
 * @brief Sets the microphone monitoring level.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param level      Monitoring level to set (0 - off, 1 - low, 2 - medium, 3 - high).
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_microphone_monitoring_level(bose_transport_fn transport,
                                         void* ctx,
                                         uint8_t level);

/**
 * @brief Retrieves the auto‑off timeout value.
 *
 * The timeout determines how long the device waits before powering off
 * when idle.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param seconds    Output pointer where the timeout (in seconds) will be stored.
 *                   A value of 0 means "never".
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_auto_off_time(bose_transport_fn transport,
                           void* ctx,
                           uint32_t* seconds);

/**
 * @brief Sets the auto‑off timeout value.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param seconds    Timeout in seconds. A value of 0 disables auto‑off.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_auto_off_time(bose_transport_fn transport,
                           void* ctx,
                           uint32_t seconds);

/**
 * @brief Retrieves whether automatic music stopping is enabled.
 *
 * When enabled, the headphones will pause media playback when removed from head.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    Output pointer: 1 if enabled, 0 otherwise.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_auto_stopping_music(bose_transport_fn transport,
                                 void* ctx,
                                 uint8_t* enabled);

/**
 * @brief Enables or disables automatic music stopping.
 * 
 *  When enabled, the headphones will pause media playback when removed from head.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    1 to enable, 0 to disable.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_auto_stopping_music(bose_transport_fn transport,
                                 void* ctx,
                                 uint8_t enabled);

/**
 * @brief Retrieves whether automatic call answering is enabled.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    Output pointer: 1 if enabled, 0 otherwise.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_auto_call_answering(bose_transport_fn transport,
                                 void* ctx,
                                 uint8_t* enabled);

/**
 * @brief Enables or disables automatic call answering.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    1 to enable, 0 to disable.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_auto_call_answering(bose_transport_fn transport,
                                 void* ctx,
                                 uint8_t enabled);

/**
 * @brief Retrieves the current voice prompts configuration.
 *
 * This includes language settings, prompt enable state, and whether
 * battery level is announced at power‑up.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param prompts    Output pointer to a bose_voice_prompts_options structure.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_voice_prompts_options(bose_transport_fn transport,
                                   void* ctx,
                                   bose_voice_prompts_options* prompts);

/**
 * @brief Sets the voice prompts configuration.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param prompts    Structure containing the new voice prompts settings.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_voice_prompts_options(bose_transport_fn transport,
                                   void* ctx,
                                   bose_voice_prompts_options prompts);


/**
 * @brief Checks whether multipoint connections are enabled on the device.
 *
 * Multipoint allows the headphones to maintain simultaneous connections
 * with multiple devices.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    Output pointer: 1 if multipoint is enabled, 0 otherwise.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_are_multipoint_connections_enabled(bose_transport_fn transport,
                                            void* ctx,
                                            uint8_t* enabled);

/**
 * @brief Enables or disables multipoint connections.
 *
 *  Multipoint allows the headphones to maintain simultaneous connections
 * with multiple devices.
 * 
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param enabled    1 to enable multipoint, 0 to disable it.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_set_multipoint_connections(bose_transport_fn transport,
                                    void* ctx,
                                    uint8_t enabled);

/**
 * @brief Retrieves the identifiers of all paired devices.
 *
 * Each identifier is a 6‑byte value uniquely representing a paired device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param device_ids   Output array where each element is a 6‑byte device ID.
 *                     The caller must provide enough space for all entries.
 * @param devices_len  Input/output pointer:
 *                     - On input: maximum number of device IDs the @p device_ids buffer can hold.
 *                     - On output: number of device IDs returned by the device.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_paired_devices_identifiers(bose_transport_fn transport,
                                        void* ctx,
                                        uint8_t device_ids[][6],
                                        size_t* devices_len);

/**
 * @brief Retrieves information about a specific paired device.
 *
 * The device is selected by its 6‑byte identifier. The function returns
 * connection status and the human‑readable device name.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param target_id  6‑byte identifier of the device to query.
 * @param info       Output pointer to a bose_paired_device_info structure.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_paired_device_info(bose_transport_fn transport,
                                void* ctx,
                                const uint8_t target_id[6],
                                bose_paired_device_info* info);


/**
 * @brief Retrieves information about the currently playing media.
 *
 * The device returns the media title and artist name if available.
 * The caller must provide buffers large enough to hold the strings,
 * including the terminating null character.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param title       Output buffer for the media title (ascii string).
 * @param max_title   Maximum number of bytes that can be written to @p title.
 * @param artist      Output buffer for the artist name (ascii string).
 * @param max_artist  Maximum number of bytes that can be written to @p artist.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_current_playing_media_info(bose_transport_fn transport,
                                        void* ctx,
                                        char* title,
                                        size_t max_title,
                                        char* artist,
                                        size_t max_artist);

/**
 * @brief Retrieves the firmware version of the Bose QC Ultra headphones.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param version    Output buffer for the ascii encoded firmware version string.
 * @param max_len    Maximum number of bytes that can be written to @p version.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_firmware_version(bose_transport_fn transport,
                              void* ctx,
                              char* version,
                              size_t max_len);

/**
 * @brief Retrieves the device serial number.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param serial     Output buffer for the ascii encoded serial number string.
 * @param max_len    Maximum number of bytes that can be written to @p serial.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_serial_number(bose_transport_fn transport,
                           void* ctx,
                           char* serial,
                           size_t max_len);

/**
 * @brief Retrieves the 16‑byte product GUID of the device.
 *
 * @param transport  Transport callback used to send and receive frames.
 * @param ctx        User-defined transport context.
 * @param guid       Output array of 16 bytes containing the product GUID.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int bose_get_product_guid(bose_transport_fn transport,
                          void* ctx,
                          uint8_t guid[16]);


#ifdef __cplusplus
}
#endif

#endif // BOSE_QC_ULTRA_H