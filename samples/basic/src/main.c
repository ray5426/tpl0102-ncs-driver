/** @file main.c
 *  @brief Sample application for TPL0102 driver
 *
 *  Demonstrates usage of the TPL0102 driver in a multi-threaded environment.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <drivers/tpl0102/include/tpl0102.h>

LOG_MODULE_REGISTER(main, CONFIG_LOG_DEFAULT_LEVEL);

void thread_a(void *arg1, void *arg2, void *arg3)
{
    const struct device *tpl0102 = device_get_binding("TPL0102_0");
    if (!tpl0102) {
        LOG_ERR("Failed to get TPL0102 device");
        return;
    }

    while (1) {
        int ret = tpl0102_increment(tpl0102, TPL0102_CHANNEL_A);
        if (ret < 0) {
            LOG_ERR("Failed to increment wiper A: %d", ret);
        } else {
            uint8_t value;
            ret = tpl0102_get_wiper(tpl0102, TPL0102_CHANNEL_A, &value);
            if (ret == 0) {
                LOG_INF("Wiper A = %d", value);
            }
        }
        k_sleep(K_MSEC(500));
    }
}

void thread_b(void *arg1, void *arg2, void *arg3)
{
    const struct device *tpl0102 = device_get_binding("TPL0102_0");
    if (!tpl0102) {
        LOG_ERR("Failed to get TPL0102 device");
        return;
    }

    while (1) {
        int ret = tpl0102_decrement(tpl0102, TPL0102_CHANNEL_B);
        if (ret < 0) {
            LOG_ERR("Failed to decrement wiper B: %d", ret);
        } else {
            uint8_t value;
            ret = tpl0102_get_wiper(tpl0102, TPL0102_CHANNEL_B, &value);
            if (ret == 0) {
                LOG_INF("Wiper B = %d", value);
            }
        }
        k_sleep(K_MSEC(500));
    }
}

K_THREAD_DEFINE(thread_a_id, 1024, thread_a, NULL, NULL, NULL, 7, 0, 0);
K_THREAD_DEFINE(thread_b_id, 1024, thread_b, NULL, NULL, NULL, 7, 0);

void main(void)
{
    const struct device *tpl0102 = device_get_binding("TPL0102_0");
    if (!tpl0102) {
        LOG_ERR("Failed to get TPL0102 device");
        return;
    }

    LOG_INF("TPL0102 sample application started");
}