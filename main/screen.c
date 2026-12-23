/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file screen.c
 * @brief Draw the host controls and distinguish taps from drags.
 */
#include "screen.h"
#include "lvgl.h"
#include "kui_tokens.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>

enum
{
    BG = KUI_PALETTE_PAGE,
    TEXT = KUI_PALETTE_LIGHT_GREY,
    DIM = KUI_PALETTE_MEDIUM_GREY,
    ACCENT = 0x7aded4,
    PANEL = KUI_PALETTE_ROW_DARK
};
#define TAP_LIMIT 10 /**< Maximum contact movement, in pixels. */
#define CENTER_X 205 /**< Horizontal center of the glass. */
#define CENTER_Y 251 /**< Vertical center of the glass. */
#define QR_SIZE 218  /**< Leave room for the QR quiet zone. */

bool screen_tapped(contact_t *contact, int32_t x, int32_t y, bool down)
{
    if ( !contact->held )
    {
        *contact = (contact_t){.held = down, .x = x, .y = y};
        return false;
    }
    const int32_t dx = x - contact->x;
    const int32_t dy = y - contact->y;
    if ( TAP_LIMIT * TAP_LIMIT < dx * dx + dy * dy )
    {
        contact->moved = true;
    }
    contact->held = down;
    return !down && !contact->moved;
}

static lv_obj_t *s_root;

static void label(int32_t x, int32_t y, const char *s, int32_t size, uint32_t ink)
{
    lv_obj_t *l = lv_label_create(s_root);
    const lv_font_t *font = &lv_font_montserrat_18;
    if ( 32 == size )
    {
        font = &lv_font_montserrat_32;
    }
    else if ( 24 == size )
    {
        font = &lv_font_montserrat_24;
    }
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(ink), 0);
    lv_label_set_text(l, s);
    lv_obj_align(l, LV_ALIGN_CENTER, x - CENTER_X, y - CENTER_Y);
}

static void button(int32_t x, int32_t y, int32_t width, const char *s, bool primary)
{
    lv_obj_t *b = lv_obj_create(s_root);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, width, KUI_ACTION_H);
    lv_obj_set_style_radius(b, 16, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    uint32_t fill = PANEL, ink = TEXT;
    if ( primary )
    {
        fill = ACCENT;
        ink = BG;
    }
    lv_obj_set_style_bg_color(b, lv_color_hex(fill), 0);
    lv_obj_align(b, LV_ALIGN_CENTER, x - CENTER_X, y - CENTER_Y);
    label(x, y, s, 24, ink);
}

void screen_draw(view_t v, int32_t value, bool qr)
{
    s_root = lv_screen_active();
    lv_obj_clean(s_root);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_scrollable(s_root, false);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_root, lv_color_hex(BG), 0);
    label(205, 37, "Dot Host", 24, ACCENT);
    if ( LIVE == v.phase )
    {
        label(205, 88, v.url, 24, TEXT);
        if ( qr )
        {
            lv_obj_t *code = lv_qrcode_create(s_root);
            lv_qrcode_set_size(code, QR_SIZE);
            lv_obj_set_style_outline_width(code, KUI_SPACE_LG, 0);
            lv_obj_set_style_outline_color(code, lv_color_hex(0xd0d5d3), 0);
            lv_qrcode_set_quiet_zone(code, true);
            lv_qrcode_set_light_color(code, lv_color_hex(0xd0d5d3));
            lv_qrcode_set_dark_color(code, lv_color_hex(0));
            lv_obj_align(code, LV_ALIGN_CENTER, 0, -13);
            if ( lv_qrcode_update(code, v.url, strlen(v.url)) != LV_RESULT_OK )
            {
                lv_obj_delete(code);
                label(205, 235, "Use the address above", 24, TEXT);
            }
            label(205, 377, "Scan on the same Wi-Fi", 18, DIM);
        }
        else
        {
            char count[16];
            snprintf(count, sizeof count, "%" PRId32, value);
            label(205, 169, "Live counter", 18, DIM);
            label(205, 223, count, 32, TEXT);
            button(130, 305, 132, "-1", false);
            button(280, 305, 132, "+1", false);
            label(205, 375, "A adds one. Up and Down adjust.", 18, DIM);
        }
        const char *toggle = "QR code";
        if ( qr )
        {
            toggle = "Counter";
        }
        button(127, 439, 150, toggle, false);
        button(283, 439, 144, "B  Stop", false);
        return;
    }
    const char *title = "Host a page";
    const char *line1 = "Use your saved Wi-Fi.";
    const char *line2 = "Anyone on it can view the page.";
    const char *action = "A  Start server";
    switch ( v.phase )
    {
        case JOINING:
            title = "Joining Wi-Fi";
            line1 = "Using the saved network.";
            line2 = "This can take 30 seconds.";
            action = "B  Cancel";
            break;
        case STOPPING:
            title = "Stopping";
            line1 = "Waiting for the network.";
            line2 = "";
            action = NULL;
            break;
        case WIFI_ERROR:
            title = "No connection";
            line1 = "Enable Wi-Fi in KodeOS";
            line2 = "and save a network first.";
            action = "A  Retry";
            break;
        case LOST:
            title = "Network changed";
            line1 = "Hosting stopped.";
            line2 = "Reconnect to start again.";
            action = "A  Restart";
            break;
        case SERVER_ERROR:
            title = "Start failed";
            line1 = "Could not open HTTP port 80.";
            line2 = "Try again or reopen Dot Host.";
            action = "A  Retry";
            break;
        case STOP_ERROR:
            title = "Still running";
            line1 = "Server could not stop.";
            line2 = "Retry or exit to KodeOS.";
            action = "B  Retry stop";
            break;
        default:
            break;
    }
    label(205, 162, title, 32, TEXT);
    label(205, 232, line1, 18, DIM);
    if ( 0 != *line2 )
    {
        label(205, 264, line2, 18, DIM);
    }
    if ( action )
    {
        button(205, 405, 262, action, true);
    }
}
