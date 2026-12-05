#pragma once

#include <stdint.h>

/* 最小 ESP-IDF 错误码垫片，数值不要求与 IDF 完全一致。 */
typedef int esp_err_t;

#define ESP_OK                              0
#define ESP_FAIL                            (-1)

#define ESP_ERR_NO_MEM                      0x101
#define ESP_ERR_INVALID_ARG                 0x102
#define ESP_ERR_INVALID_STATE               0x103
#define ESP_ERR_INVALID_SIZE                0x104
#define ESP_ERR_NOT_FOUND                   0x105
#define ESP_ERR_NOT_SUPPORTED               0x106
#define ESP_ERR_TIMEOUT                     0x107
#define ESP_ERR_INVALID_RESPONSE            0x108
#define ESP_ERR_INVALID_CRC                 0x109
#define ESP_ERR_INVALID_VERSION             0x10A
#define ESP_ERR_INVALID_MAC                 0x10B

#define ESP_ERR_NVS_BASE                    0x1100
#define ESP_ERR_NVS_NOT_INITIALIZED         (ESP_ERR_NVS_BASE + 0x01)
#define ESP_ERR_NVS_NOT_FOUND               (ESP_ERR_NVS_BASE + 0x02)
#define ESP_ERR_NVS_TYPE_MISMATCH           (ESP_ERR_NVS_BASE + 0x03)
#define ESP_ERR_NVS_READ_ONLY               (ESP_ERR_NVS_BASE + 0x04)
#define ESP_ERR_NVS_NOT_ENOUGH_SPACE        (ESP_ERR_NVS_BASE + 0x05)
#define ESP_ERR_NVS_INVALID_NAME            (ESP_ERR_NVS_BASE + 0x06)
#define ESP_ERR_NVS_INVALID_HANDLE          (ESP_ERR_NVS_BASE + 0x07)
#define ESP_ERR_NVS_REMOVE_FAILED           (ESP_ERR_NVS_BASE + 0x08)
#define ESP_ERR_NVS_KEY_TOO_LONG            (ESP_ERR_NVS_BASE + 0x09)
#define ESP_ERR_NVS_PAGE_FULL               (ESP_ERR_NVS_BASE + 0x0A)
#define ESP_ERR_NVS_INVALID_STATE           (ESP_ERR_NVS_BASE + 0x0B)
#define ESP_ERR_NVS_INVALID_LENGTH          (ESP_ERR_NVS_BASE + 0x0C)
#define ESP_ERR_NVS_NO_FREE_PAGES           (ESP_ERR_NVS_BASE + 0x0D)
#define ESP_ERR_NVS_VALUE_TOO_LONG          (ESP_ERR_NVS_BASE + 0x0E)
#define ESP_ERR_NVS_PART_NOT_FOUND          (ESP_ERR_NVS_BASE + 0x0F)
#define ESP_ERR_NVS_NEW_VERSION_FOUND       (ESP_ERR_NVS_BASE + 0x10)
#define ESP_ERR_NVS_XTS_ENCR_FAILED         (ESP_ERR_NVS_BASE + 0x11)
#define ESP_ERR_NVS_XTS_DECR_FAILED         (ESP_ERR_NVS_BASE + 0x12)
#define ESP_ERR_NVS_XTS_CFG_FAILED          (ESP_ERR_NVS_BASE + 0x13)
#define ESP_ERR_NVS_XTS_CFG_NOT_FOUND       (ESP_ERR_NVS_BASE + 0x14)

const char *esp_err_to_name(esp_err_t err);
void esp_error_check_failed(esp_err_t err);

#define ESP_ERROR_CHECK(x) do { \
    esp_err_t sim_err_ = (x); \
    if (sim_err_ != ESP_OK) esp_error_check_failed(sim_err_); \
} while (0)

#define ESP_ERROR_CHECK_WITHOUT_ABORT(x) do { \
    esp_err_t sim_err_ = (x); \
    (void)sim_err_; \
} while (0)
