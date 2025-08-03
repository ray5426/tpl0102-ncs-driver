/** @file tpl0102.c
 *  @brief TPL0102 Digital Potentiometer Driver Implementation for nRF Connect SDK
 *
 *  This file implements the driver for the Texas Instruments TPL0102 dual-channel,
 *  256-tap, I2C-controlled digital potentiometer, with thread-safe access.
 *
 *  @author jay
 */

#include "tpl0102.h"
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(tpl0102, CONFIG_LOG_DEFAULT_LEVEL);

/** @brief Read a register from the TPL0102 device.
 *
 *  Performs an I2C read operation on the specified register.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] reg Register address to read.
 *  @param[out] val Pointer to store the read value.
 *  @return 0 on success, negative error code on failure.
 */
static int tpl0102_read_reg(const struct device *dev, uint8_t reg, uint8_t *val)
{
    const struct i2c_dt_spec *i2c = &((tpl0102_data_t *)device_get_binding(dev->name))->i2c;
    int ret = i2c_reg_read_byte_dt(i2c, reg, val);
    if (ret < 0) {
        LOG_ERR("Failed to read register 0x%02x: %d", reg, ret);
    }
    return ret;
}

/** @brief Write to a register on the TPL0102 device.
 *
 *  Performs an I2C write operation to the specified register.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] reg Register address to write.
 *  @param[in] val Value to write.
 *  @return 0 on success, negative error code on failure.
 */
static int tpl0102_write_reg(const struct device *dev, uint8_t reg, uint8_t val)
{
    const struct i2c_dt_spec *i2c = &((tpl0102_data_t *)device_get_binding(dev->name))->i2c;
    int ret = i2c_reg_write_byte_dt(i2c, reg, val);
    if (ret < 0) {
        LOG_ERR("Failed to write 0x%02x to register 0x%02x: %d", val, reg, ret);
    }
    return ret;
}

/** @brief Update the Access Control Register (ACR) on the TPL0102 device (no mutex locking).
 *
 *  Writes the current ACR status from the device data structure to the device.
 *  Assumes the mutex is already locked by the caller.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in] data Pointer to the TPL0102 device data structure.
 *  @return 0 on success, negative error code on failure.
 */
static int tpl0102_update_acr_nolock(const struct device *dev, tpl0102_data_t *data)
{
    return tpl0102_write_reg(dev, TPL0102_ACR, data->acr_status);
}

/** @brief Set the access mode (volatile or non-volatile, no mutex locking).
 *
 *  Configures whether wiper changes are stored in volatile or non-volatile memory.
 *  Assumes the mutex is already locked by the caller.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in,out] data Pointer to the TPL0102 device data structure.
 *  @param[in] volatile_mode True for volatile mode, false for non-volatile mode.
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL).
 */
static int tpl0102_set_volatile_mode_nolock(const struct device *dev, tpl0102_data_t *data, bool volatile_mode)
{
    int ret;

    if (volatile_mode) {
        data->acr_status |= VOLATILE_ACCESS_BIT;
    } else {
        data->acr_status &= ~VOLATILE_ACCESS_BIT;
    }

    data->volatile_mode = volatile_mode;
    ret = tpl0102_update_acr_nolock(dev, data);

    if (ret < 0) {
        LOG_ERR("Failed to set volatile mode to %d: %d", volatile_mode, ret);
    } else {
        LOG_DBG("Volatile mode set to %d", volatile_mode);
    }
    return ret;
}

/** @brief Set the wiper position for a specific channel (no mutex locking).
 *
 *  Updates the wiper position for the specified channel (A or B).
 *  Assumes the mutex is already locked by the caller.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @param[in,out] data Pointer to the TPL0102 device data structure.
 *  @param[in] channel Channel to set (TPL0102_CHANNEL_A or TPL0102_CHANNEL_B).
 *  @param[in] value Wiper position value (0 to TPL0102_TAP_NUMBER).
 *  @return 0 on success, negative error code on failure (e.g., -EINVAL).
 */
static int tpl0102_set_wiper_nolock(const struct device *dev, tpl0102_data_t *data, tpl0102_channel_t channel, uint8_t value)
{
    int ret;

    if (!dev || !data || channel > TPL0102_CHANNEL_B || value > TPL0102_TAP_NUMBER) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d, value=%d", (void *)dev, (void *)data, channel, value);
        return -EINVAL;
    }

    value = MIN(value, TPL0102_TAP_NUMBER);

    uint8_t reg = (channel == TPL0102_CHANNEL_A) ? TPL0102_WIPER_ADDR_A : TPL0102_WIPER_ADDR_B;
    ret = tpl0102_write_reg(dev, reg, value);
    if (ret < 0) {
        LOG_ERR("Failed to set wiper for channel %d to %d: %d", channel, value, ret);
        return ret;
    }

    data->wiper_pos[channel] = value;

    LOG_DBG("Wiper for channel %d set to %d", channel, value);
    return 0;
}

/** @brief Initialize the TPL0102 device.
 *
 *  Configures the I2C interface and initializes the device data structure.
 *
 *  @param[in] dev Pointer to the TPL0102 device.
 *  @return 0 on success, negative error code on failure (e.g., -ENODEV, -EINVAL).
 */
static int tpl0102_device_init(const struct device *dev)
{
    tpl0102_data_t *data = dev->data;
    int ret;
    uint8_t acr_val;

    if (!device_is_ready(data->i2c.dev)) {
        LOG_ERR("I2C bus device not ready");
        return -ENODEV;
    }

    if (data->initialised) {
        LOG_INF("Driver already initialised");
        return 0;
    }

    ret = k_mutex_init(&data->mutex);
    if (ret < 0) {
        LOG_ERR("Failed to initialize mutex: %d", ret);
        return ret;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    ret = tpl0102_read_reg(dev, TPL0102_ACR, &acr_val);
    if (ret < 0) {
        LOG_ERR("Failed to read ACR register: %d", ret);
        k_mutex_unlock(&data->mutex);
        return ret;
    }

    data->acr_status = acr_val;
    data->volatile_mode = acr_val & VOLATILE_ACCESS_BIT;

    ret = tpl0102_set_volatile_mode_nolock(dev, data, true);
    if (ret < 0) {
        LOG_ERR("Failed to set volatile mode during init: %d", ret);
        k_mutex_unlock(&data->mutex);
        return ret;
    }

    for (int i = 0; i < 2; i++) {
        uint8_t reg = (i == TPL0102_CHANNEL_A) ? TPL0102_WIPER_ADDR_A : TPL0102_WIPER_ADDR_B;
        ret = tpl0102_read_reg(dev, reg, &data->wiper_pos[i]);
        if (ret < 0) {
            LOG_ERR("Failed to read wiper position for channel %d: %d", i, ret);
            k_mutex_unlock(&data->mutex);
            return ret;
        }
    }

    data->initialised = true;
    LOG_INF("TPL0102 initialized: Wiper A = %d, Wiper B = %d", data->wiper_pos[0], data->wiper_pos[1]);

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_set_volatile_mode(const struct device *dev, bool volatile_mode)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p", (void *)dev, (void *)data);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    ret = tpl0102_set_volatile_mode_nolock(dev, data, volatile_mode);

    k_mutex_unlock(&data->mutex);
    return ret;
}

int tpl0102_get_volatile_mode(const struct device *dev, bool *volatile_mode)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || !volatile_mode) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, volatile_mode=%p", (void *)dev, (void *)data, (void *)volatile_mode);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    *volatile_mode = data->volatile_mode;

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_set_wiper(const struct device *dev, tpl0102_channel_t channel, uint8_t value)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || channel > TPL0102_CHANNEL_B || value > TPL0102_TAP_NUMBER) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d, value=%d", (void *)dev, (void *)data, channel, value);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    ret = tpl0102_set_wiper_nolock(dev, data, channel, value);

    k_mutex_unlock(&data->mutex);
    return ret;
}

int tpl0102_get_wiper(const struct device *dev, tpl0102_channel_t channel, uint8_t *value)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || !value || channel > TPL0102_CHANNEL_B) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d, value=%p", (void *)dev, (void *)data, channel, (void *)value);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    *value = data->wiper_pos[channel];

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_save_wiper(const struct device *dev, tpl0102_channel_t channel)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || channel > TPL0102_CHANNEL_B) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d", (void *)dev, (void *)data, channel);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    ret = tpl0102_set_volatile_mode_nolock(dev, data, false);
    if (ret < 0) {
        LOG_ERR("Failed to switch to non-volatile mode: %d", ret);
        k_mutex_unlock(&data->mutex);
        return ret;
    }

    uint8_t reg = (channel == TPL0102_CHANNEL_A) ? TPL0102_WIPER_ADDR_A : TPL0102_WIPER_ADDR_B;
    ret = tpl0102_write_reg(dev, reg, data->wiper_pos[channel]);
    if (ret < 0) {
        LOG_ERR("Failed to save wiper to non-volatile for channel %d: %d", channel, ret);
        k_mutex_unlock(&data->mutex);
        return ret;
    }

    ret = tpl0102_set_volatile_mode_nolock(dev, data, true);
    if (ret < 0) {
        LOG_ERR("Failed to restore volatile mode: %d", ret);
        k_mutex_unlock(&data->mutex);
        return ret;
    }

    LOG_DBG("Wiper position for channel %d saved to non-volatile", channel);

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_increment(const struct device *dev, tpl0102_channel_t channel)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || channel > TPL0102_CHANNEL_B) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d", (void *)dev, (void *)data, channel);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    uint8_t current = data->wiper_pos[channel];
    if (current < TPL0102_TAP_NUMBER) {
        ret = tpl0102_set_wiper_nolock(dev, data, channel, current + 1);
        if (ret < 0) {
            LOG_ERR("Failed to increment wiper for channel %d: %d", channel, ret);
            k_mutex_unlock(&data->mutex);
            return ret;
        }
    } else {
        LOG_DBG("Wiper for channel %d at maximum (%d)", channel, TPL0102_TAP_NUMBER);
    }

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_decrement(const struct device *dev, tpl0102_channel_t channel)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data || channel > TPL0102_CHANNEL_B) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p, channel=%d", (void *)dev, (void *)data, channel);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    uint8_t current = data->wiper_pos[channel];
    if (current > 0) {
        ret = tpl0102_set_wiper_nolock(dev, data, channel, current - 1);
        if (ret < 0) {
            LOG_ERR("Failed to decrement wiper for channel %d: %d", channel, ret);
            k_mutex_unlock(&data->mutex);
            return ret;
        }
    } else {
        LOG_DBG("Wiper for channel %d at minimum (0)", channel);
    }

    k_mutex_unlock(&data->mutex);
    return 0;
}

int tpl0102_shutdown(const struct device *dev, bool enable)
{
    int ret;
    tpl0102_data_t *data = dev->data;

    if (!dev || !data) {
        LOG_ERR("Invalid parameters: dev=%p, data=%p", (void *)dev, (void *)data);
        return -EINVAL;
    }

    ret = k_mutex_lock(&data->mutex, K_MSEC(100));
    if (ret < 0) {
        LOG_ERR("Failed to lock mutex: %d", ret);
        return ret;
    }

    if (enable) {
        data->acr_status &= ~SHUTDOWN_BIT;
    } else {
        data->acr_status |= SHUTDOWN_BIT;
    }

    ret = tpl0102_update_acr_nolock(dev, data);
    if (ret < 0) {
        LOG_ERR("Failed to update shutdown mode to %d: %d", enable, ret);
    } else {
        LOG_DBG("Shutdown mode set to %d", enable);
    }

    k_mutex_unlock(&data->mutex);
    return ret;
}

#define TPL0102_DEFINE(inst)                                                                       \
    static tpl0102_data_t tpl0102_data_##inst = {                                                  \
        .i2c = I2C_DT_SPEC_INST_GET(inst),                                                         \
        .wiper_pos = {0, 0},                                                                       \
        .volatile_mode = false,                                                                    \
        .acr_status = 0,                                                                           \
        .initialised = false                                                                       \
    };                                                                                             \
    DEVICE_DT_INST_DEFINE(inst, &tpl0102_device_init, NULL, &tpl0102_data_##inst, NULL,             \
                          POST_KERNEL, CONFIG_I2C_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(TPL0102_DEFINE)