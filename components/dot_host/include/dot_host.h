/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file dot_host.h
 * @brief Serve a static site and an optional read-only status endpoint.
 */
#ifndef DOT_HOST_H_
#define DOT_HOST_H_

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /* ---- Server lifecycle ---- */
    /** @brief Copy a snapshot into dst on the HTTP task and return the JSON byte count or -1. */
    typedef int32_t (*dot_host_status_fn)(char *dst, size_t capacity);

    /**
     * @brief Start hosting after Wi-Fi has an address. Serialize calls from one task.
     * @param status Optional GET /api/status callback. Keep it valid until stop succeeds.
     * @return ESP_OK on success or a server error. Call stop after a failed start.
     */
    esp_err_t dot_host_start(dot_host_status_fn status);

    /**
     * @brief Stop hosting from the same task that started the server.
     * @return ESP_OK if stopped, otherwise the server error.
     */
    esp_err_t dot_host_stop(void);

#ifdef __cplusplus
}
#endif
#endif /* DOT_HOST_H_ */
