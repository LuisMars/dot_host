/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file site.c
 * @brief Match exact public URI paths to compiled assets.
 */
#include "site.h"
#include <string.h>
#include "assets.inc"

const site_asset_t *site_lookup(const char *uri)
{
    size_t n = strcspn(uri, "?");
    if ( (1 == n) && ('/' == *uri) )
    {
        uri = "/index.html";
        n = strlen(uri);
    }
    for ( size_t i = 0; sizeof assets / sizeof assets[0] > i; i++ )
    {
        const site_asset_t *a = &assets[i];
        if ( (strlen(a->path) == n) && (!memcmp(uri, a->path, n)) )
        {
            return a;
        }
    }
    return NULL;
}
