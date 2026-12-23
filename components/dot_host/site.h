/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file site.h
 * @brief Read-only files embedded in the firmware.
 */
#ifndef SITE_H_
#define SITE_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* ---- File table ---- */
    typedef struct
    {
        const char *path;          /**< Absolute URI path. */
        const char *type;          /**< Content type. */
        const uint8_t *data; /**< Immutable content in flash. */
        size_t size;               /**< Response length in bytes. */
    } site_asset_t;

    /* ---- Calls ---- */
    /**
     * @brief Look up a public file, ignoring the query string.
     * @param uri HTTP request URI.
     * @return The matching asset or NULL.
     */
    const site_asset_t *site_lookup(const char *uri);

#ifdef __cplusplus
}
#endif
#endif /* SITE_H_ */
