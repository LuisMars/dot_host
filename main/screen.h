/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file screen.h
 * @brief Presentation and pointer tracking for Dot Host.
 */
#ifndef SCREEN_H_
#define SCREEN_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* ---- Display state ---- */
    typedef enum
    {
        IDLE,
        JOINING,
        LIVE,
        STOPPING,
        WIFI_ERROR,
        SERVER_ERROR,
        LOST,
        STOP_ERROR
    } phase_t;
    typedef struct
    {
        phase_t phase; /**< State owned by the UI. */
        char url[32];  /**< IPv4 address with scheme and trailing slash. */
    } view_t;
    typedef enum
    {
        PRIMARY,
        BACK,
        PLUS,
        MINUS,
        TOGGLE_CODE
    } host_key_t;
    typedef struct
    {
        bool held;  /**< Current contact began on the active screen. */
        bool moved; /**< Drag cancellation lasts until release. */
        int32_t x;  /**< Initial column. */
        int32_t y;  /**< Initial row. */
    } contact_t;

    /* ---- Calls ---- */
    /**
     * @brief Detect a tap, rejecting movement beyond ten pixels.
     * @param contact Persistent state, zeroed when a screen is hidden.
     * @param x Current column.
     * @param y Current row.
     * @param down True until the finger lifts.
     * @return True only on a valid release.
     */
    bool screen_tapped(contact_t *contact, int32_t x, int32_t y, bool down);

    /**
     * @brief Draw the current screen in the LVGL task.
     * @param view Server state and address.
     * @param value Count since startup.
     * @param qr Show the address code on the live screen.
     */
    void screen_draw(view_t view, int32_t value, bool qr);

#ifdef __cplusplus
}
#endif
#endif /* SCREEN_H_ */
