/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file app_main.c
 * @brief Handle controls on the GUI task and run Wi-Fi jobs on the main task.
 */
#include "kode.h"
#include "kscreen.h"
#include "dot_host.h"
#include "screen.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include <stdatomic.h>
#include <stdio.h>
#include <inttypes.h>

KODE_APP_MANIFEST("Dot Host", "tools,wireless");

#define UI_STACK_BYTES 16384U /**< LVGL task with QR encoding. */
#define MAX_COUNT 999999 /**< Six visible digits. */
#define UI_POLL_MS 70U /**< Receive connection updates without blocking. */
#define ADDRESS_POLL_MS 200U /**< Stop when the interface changes. */
_Static_assert(sizeof("http://255.255.255.255/") <= sizeof(((view_t *)0)->url), "IPv4 URL fits");

enum
{
    RENDER = MAX_SIG,
    POLL
};
typedef struct
{
    QActive super;
    kscreen_t screen;
    QTimeEvt poll;
} host_t;

static host_t s_host;
static QEvtPtr s_events[2 * KQP_AO_QUEUE_LEN];
static StackType_t s_stack[UI_STACK_BYTES / sizeof(StackType_t)];
static QueueHandle_t s_updates, s_jobs;
static view_t s_view;
static bool s_qr;
static atomic_bool s_requested;
static atomic_int s_counter;
static int64_t s_started;

static int32_t status_json(char *buf, size_t cap)
{
    uint32_t seconds = (uint32_t)((esp_timer_get_time() - s_started) / 1000000);
    return snprintf(buf, cap, "{\"value\":%d,\"uptime\":%" PRIu32 "}", atomic_load(&s_counter), seconds);
}

static void draw(void)
{
    screen_draw(s_view, atomic_load(&s_counter), s_qr);
}

static void key(host_key_t k)
{
    if ( STOPPING == s_view.phase )
    {
        return;
    }
    if ( BACK == k )
    {
        if ( (LIVE != s_view.phase) && (JOINING != s_view.phase) && (STOP_ERROR != s_view.phase) )
        {
            return;
        }
        if ( STOP_ERROR == s_view.phase )
        {
            xQueueOverwrite(s_jobs, &k);
        }
        atomic_store(&s_requested, false);
        s_view.phase = STOPPING;
    }
    else if ( LIVE == s_view.phase )
    {
        if ( TOGGLE_CODE == k )
        {
            s_qr = !s_qr;
        }
        else
        {
            s_qr = false;
            int32_t value = atomic_load(&s_counter);
            if ( MINUS == k )
            {
                if ( 0 < value )
                {
                    --value;
                }
            }
            else if ( MAX_COUNT > value )
            {
                ++value;
            }
            atomic_store(&s_counter, value);
        }
    }
    else if ( (PRIMARY == k) && (JOINING != s_view.phase) && (STOP_ERROR != s_view.phase) )
    {
        s_view.phase = JOINING;
        s_qr = false;
        atomic_store(&s_requested, true);
        xQueueOverwrite(s_jobs, &k);
    }
    else
    {
        return;
    }
    draw();
}

static void tap(int32_t x, int32_t y)
{
    if ( LIVE == s_view.phase )
    {
        if ( (405 <= y) && (476 > y) )
        {
            if ( 205 > x )
            {
                key(TOGGLE_CODE);
            }
            else
            {
                key(BACK);
            }
        }
        else if ( (!s_qr) && (270 <= y) && (340 > y) && (60 <= x) && (350 >= x) )
        {
            if ( 205 > x )
            {
                key(MINUS);
            }
            else
            {
                key(PLUS);
            }
        }
    }
    else if ( (74 <= x) && (336 > x) && (370 <= y) && (440 > y) )
    {
        if ( (JOINING == s_view.phase) || (STOP_ERROR == s_view.phase) )
        {
            key(BACK);
        }
        else
        {
            key(PRIMARY);
        }
    }
}

static QState running(host_t *me, const QEvt *e)
{
    static contact_t contact;
    switch ( e->sig )
    {
        case Q_ENTRY_SIG:
            draw();
            QTimeEvt_armX(&me->poll, KQP_TICKS_PER_MS(UI_POLL_MS), 0);
            break;
        case POLL:
        {
            view_t next;
            if ( xQueueReceive(s_updates, &next, 0) == pdTRUE )
            {
                if ( !((STOPPING == s_view.phase) && (LIVE == next.phase)) )
                {
                    s_view = next;
                    contact = (contact_t){0};
                }
                if ( !me->screen.parked )
                {
                    draw();
                }
            }
            QTimeEvt_armX(&me->poll, KQP_TICKS_PER_MS(UI_POLL_MS), 0);
            break;
        }
        case RENDER:
            kscreen_tick(&me->screen);
            break;
        case TOUCH_EVT_SIG:
        {
            const TouchEvt *t = (const TouchEvt *)e;
            if ( (t->stale) || (me->screen.parked) )
            {
                contact = (contact_t){0};
            }
            else
            {
                if ( screen_tapped(&contact, t->x, t->y, t->pressed) )
                {
                    tap(contact.x, contact.y);
                }
            }
            kscreen_touch(&me->screen, t);
            break;
        }
        case DISPLAY_REPAINT_SIG:
            draw();
            kscreen_repaint(&me->screen);
            break;
        case DISPLAY_PARK_SIG:
            contact = (contact_t){0};
            kscreen_park(&me->screen, ((const DisplayParkEvt *)e)->seq);
            break;
        case POWER_CRITICAL_SIG:
            kscreen_critical(&me->screen, (const PowerCriticalEvt *)e);
            break;
        case BUTTON_EVT_SIG:
        {
            const ButtonEvt *b = (const ButtonEvt *)e;
            if ( (!b->pressed) || (me->screen.parked) )
            {
                break;
            }
            switch ( b->id )
            {
                case KODE_SYS_BUTTON_TOP:
                    key(PRIMARY);
                    break;
                case KODE_SYS_BUTTON_BOT:
                    key(BACK);
                    break;
                case KODE_SYS_BUTTON_UP:
                    key(PLUS);
                    break;
                case KODE_SYS_BUTTON_DOWN:
                    key(MINUS);
                    break;
                case KODE_SYS_BUTTON_LEFT:
                case KODE_SYS_BUTTON_RIGHT:
                    key(TOGGLE_CODE);
                    break;
                default:
                    break;
            }
            break;
        }
        default:
            return Q_SUPER(&QHsm_top);
    }
    return Q_HANDLED();
}

static QState opening(host_t *me, const QEvt *e)
{
    if ( (DISPLAY_STATE_SIG == e->sig) && (kscreen_open(&me->screen, (const DisplayStateEvt *)e) == KODE_OK) )
    {
        return Q_TRAN(&running);
    }
    return Q_SUPER(&QHsm_top);
}

static QState initial(host_t *me, const void *param)
{
    (void)param;
    QActive_subscribe(&me->super, BUTTON_EVT_SIG);
    kscreen_start(&me->screen);
    return Q_TRAN(&opening);
}

static uint32_t address(void)
{
    kode_sys_wifi_status_t s;
    if ( (KODE_OK == kode_sys_wifi_status(&s)) && (KODE_SYS_WIFI_STATE_GOT_IP == s.state) )
    {
        return s.ip4;
    }
    return 0;
}

static void publish(phase_t phase, uint32_t ip)
{
    view_t next = {.phase = phase};
    const uint8_t *p = (const uint8_t *)&ip;
    snprintf(next.url, sizeof next.url, "http://%u.%u.%u.%u/", p[0], p[1], p[2], p[3]);
    xQueueOverwrite(s_updates, &next);
}

// All blocking calls run on the main task. The screen only posts intent.
static void session(void)
{
    phase_t result = IDLE;
    if ( (atomic_load(&s_requested)) && (!address()) )
    {
        (void)kode_wifi_connect(NULL, NULL);
    }
    uint32_t ip = address();
    if ( atomic_load(&s_requested) )
    {
        if ( !ip )
        {
            result = WIFI_ERROR;
        }
        else
        {
            atomic_store(&s_counter, 0);
            s_started = esp_timer_get_time();
            if ( dot_host_start(status_json) != ESP_OK )
            {
                result = SERVER_ERROR;
            }
            else
            {
                if ( atomic_load(&s_requested) )
                {
                    publish(LIVE, ip);
                }
                while ( atomic_load(&s_requested) )
                {
                    vTaskDelay(pdMS_TO_TICKS(ADDRESS_POLL_MS));
                    if ( address() != ip )
                    {
                        result = LOST;
                        break;
                    }
                }
            }
        }
    }
    atomic_store(&s_requested, false);
    while ( dot_host_stop() != ESP_OK )
    {
        publish(STOP_ERROR, 0);
        host_key_t retry;
        xQueueReceive(s_jobs, &retry, portMAX_DELAY);
    }
    publish(result, 0);
}

void app_main(void)
{
    (void)kode_init();
    s_updates = xQueueCreate(1, sizeof(view_t));
    s_jobs = xQueueCreate(1, sizeof(host_key_t));
    configASSERT(s_updates && s_jobs);
    QActive_ctor(&s_host.super, Q_STATE_CAST(&initial));
    kscreen_ctor(&s_host.screen, &s_host.super, (enum_t)RENDER);
    QTimeEvt_ctorX(&s_host.poll, &s_host.super, (enum_t)POLL, 0);
    QActive_setAttr(&s_host.super, TASK_NAME_ATTR, "dot_host");
    QACTIVE_START(&s_host.super, KODE_PRIO_USER_GUI, s_events, Q_DIM(s_events), s_stack, sizeof s_stack,
                  NULL);
    for ( ;; )
    {
        host_key_t start;
        if ( xQueueReceive(s_jobs, &start, portMAX_DELAY) == pdTRUE )
        {
            session();
        }
    }
}
