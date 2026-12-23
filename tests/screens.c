/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file screens.c
 * @brief Exercise the real display layout on a simulated panel.
 */
#include "lvgl.h"
#include "screen.h"
#include "kui_glass.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t s_pixels[502][410];

static void flush(lv_display_t *d, const lv_area_t *area, uint8_t *data)
{
    (void)area;
    (void)data;
    lv_display_flush_ready(d);
}

static void capture(phase_t phase, const char *name, bool qr)
{
    const kui_glass_t glass = kui_glass_kode_dot();
    view_t view = {.phase = phase, .url = "http://192.168.100.123/"};
    screen_draw(view, 42, qr);
    lv_obj_t *root = lv_screen_active();
    lv_obj_update_layout(root);
    for ( uint32_t i = 0; lv_obj_get_child_count(root) > i; ++i )
    {
        lv_obj_t *obj = lv_obj_get_child(root, i);
        lv_area_t a;
        lv_obj_get_coords(obj, &a);
        if ( !kui_glass_rect_inside(&glass, a.x1, a.y1, a.x2, a.y2) )
        {
            fprintf(stderr, "%s: child %u clipped (%d,%d)..(%d,%d)\n", name, i, a.x1, a.y1, a.x2, a.y2);
            abort();
        }
    }
    lv_refr_now(NULL);
    char filename[100];
    snprintf(filename, sizeof filename, "build-sim/%s.ppm", name);
    FILE *f = fopen(filename, "wb");
    assert(f);
    fprintf(f, "P6\n410 502\n255\n");
    for ( int32_t y = 0; 502 > y; ++y )
    {
        for ( int32_t x = 0; 410 > x; ++x )
        {
            uint32_t px = 0;
            if ( kui_glass_rect_inside(&glass, x, y, x, y) )
            {
                px = s_pixels[y][x];
            }
            fputc(px >> 16, f);
            fputc(px >> 8, f);
            fputc(px, f);
        }
    }
    fclose(f);
}

int32_t main(void)
{
    contact_t contact = {0};
    assert(!screen_tapped(&contact, 100, 100, true));
    assert(screen_tapped(&contact, 106, 108, false));
    assert(!screen_tapped(&contact, 100, 100, true));
    assert(!screen_tapped(&contact, 111, 100, true));
    assert(!screen_tapped(&contact, 100, 100, false));
    assert(!screen_tapped(&contact, 100, 100, false));
    lv_init();
    lv_display_t *d = lv_display_create(410, 502);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_flush_cb(d, flush);
    lv_display_set_buffers(d, s_pixels, NULL, sizeof s_pixels, LV_DISPLAY_RENDER_MODE_FULL);
    capture(IDLE, "idle", false);
    capture(JOINING, "joining", false);
    capture(LIVE, "counter", false);
    capture(LIVE, "qr", true);
    capture(STOPPING, "stopping", false);
    capture(WIFI_ERROR, "wifi", false);
    capture(SERVER_ERROR, "error", false);
    capture(LOST, "lost", false);
    capture(STOP_ERROR, "retry", false);
    puts("All nine simulated screens fit the curved panel");
}
