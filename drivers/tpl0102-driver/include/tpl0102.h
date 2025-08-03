/** @file tpl0102.h
 *  @brief TPL0102 Digital Potentiometer Driver Header for nRF Connect SDK
 *
 *  This file provides the interface for controlling the Texas Instruments TPL0102
 *  dual-channel, 256-tap, I2C-controlled digital potentiometer.
 *
 *  @author jay
 */

#ifndef TPL0102_H_
#define TPL0102_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>

/** @brief Number of taps in the TPL0102 potentiometer (0 to 255). */
#define TPL0102_TAP_NUMBER              255

/** @brief Nominal end-to-end resistance of the TPL0102 potentiometer (100 kΩ). */
#define TPL0102_NOMINAL_RESISTANCE      100000

/** @brief Register address for Initial Value Register A. */
#define TPL0102_WIPER_ADDR_A  0x00

/** @brief Register address for Initial Value Register B. */
#define TPL0102_WIPER_ADDR_B  0x01

/** @brief Register address for Access Control Register (ACR). */
#define TPL0102_ACR  0x10

/** @brief Volatile access bit in ACR (1 = volatile, 0 = non-volatile). */
#define VOLATILE_ACCESS_BIT   0x80

/** @brief Shutdown bit in ACR (0 = shutdown enabled, 1 = normal operation). */
#define SHUTDOWN_BIT          0x40

/** @brief Write-in-progress bit in ACR (read-only). */
#define WIP_BIT               0x20

/**
 * @brief TPL0102 channel selector
 */
typedef enum {
    TPL0102_CHANNEL_A = 0,  /**< Channel A */
    TPL0102_CHANNEL_B = 1   /**< Channel B */
} tpl0102_channel_t;

/** @brief TPL0102 device data structure.
 *
 *  Stores the state of the TPL0102 device, including wiper positions and control settings.
 */
typedef struct {
    struct i2c_dt_spec i2c;      /**< I2C device tree specification. */
    uint8_t wiper_pos[2];        /**< Wiper positions for channels A and B (0 to 255). */
    bool volatile_mode;          /**< Volatile mode status (true = volatile, false = non-volatile). */
    uint8_t acr_status;          /**< Access Control Register (ACR) status. */
    struct k_mutex mutex;        /**< Mutex for thread-safe access to the device data. */
    bool initialised;            /**< To avoid reinitialisation and data loss. */
} tpl0102_data_t;

/** @brief Set the wiper position for a specific channel.
 *
 *  Updates the wiper position for the specified channel (A or B). Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] channel Channel to set (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @param[in] value Wiper position value (0 to TPL0102_TAP_NUMBER).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_set_wiper(const struct device *dev, tpl0102_channel_t channel, uint8_t value);

/** @brief Get the current wiper position for a specific channel.
 *
 *  Retrieves the wiper position from the device data structure. Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] channel Channel to query (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @param[out] value Pointer to store the wiper position (0 to TPL0102_TAP_NUMBER).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_get_wiper(const struct device *dev, tpl0102_channel_t channel, uint8_t *value);

/** @brief Save the current wiper position to non-volatile memory.
 *
 *  Stores the current wiper position for the specified channel in non-volatile memory. Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] channel Channel to save (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_save_wiper(const struct device *dev, tpl0102_channel_t channel);

/** @brief Increment the wiper position for a specific channel.
 *
 *  Increases the wiper position by one step, if not at the maximum (TPL0102_TAP_NUMBER). Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] channel Channel to increment (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_increment(const struct device *dev, tpl0102_channel_t channel);

/** @brief Decrement the wiper position for a specific channel.
 *
 *  Decreases the wiper position by one step, if not at the minimum (0). Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] channel Channel to decrement (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_decrement(const struct device *dev, tpl0102_channel_t channel);

/** @brief Enable or disable shutdown mode.
 *
 *  Toggles the shutdown mode of the TPL0102 device. In shutdown mode, the wiper outputs are disconnected. Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] enable True to enable normal operation, false to enable shutdown mode.
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_shutdown(const struct device *dev, bool enable);

/** @brief Set the access mode (volatile or non-volatile).
 *
 *  Configures whether wiper changes are stored in volatile or non-volatile memory. Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] volatile_mode True for volatile mode, false for non-volatile mode.
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_set_volatile_mode(const struct device *dev, bool volatile_mode);

/** @brief Get the current access mode.
 *
 *  Retrieves the current volatile/non-volatile mode from the device data structure. Thread-safe.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[out] volatile_mode Pointer to store the volatile mode status (true = volatile, false = non-volatile).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL, -EBUSY).
 */
int tpl0102_get_volatile_mode(const struct device *dev, bool *volatile_mode);

#ifdef __cplusplus
}
#endif

#endif /* TPL0102_H_ */