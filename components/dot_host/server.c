/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file server.c
 * @brief Route HTTP GET requests to the file table or the status callback.
 */
#include "dot_host.h"
#include "site.h"
#include "esp_http_server.h"

#define CLIENT_SOCKETS 4U  /**< Leave sockets for system services. */
#define SERVER_STACK 6144U /**< HTTP parsing and small JSON snapshots. */
#define IO_TIMEOUT 3U      /**< Per-socket read and write timeout in seconds. */
#define STATUS_SIZE 512U   /**< Maximum JSON buffer including terminator. */

static httpd_handle_t s_server;
static dot_host_status_fn s_read_status;

static esp_err_t serve(httpd_req_t *req)
{
    const site_asset_t *a = site_lookup(req->uri);
    if ( !a )
    {
        return httpd_resp_send_404(req);
    }
    httpd_resp_set_type(req, a->type);
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, (const char *)a->data, a->size);
}

static esp_err_t status(httpd_req_t *req)
{
    char body[STATUS_SIZE];
    int32_t n = s_read_status(body, sizeof body);
    if ( (0 > n) || ((size_t)n >= sizeof body) )
    {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Status unavailable");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body, n);
}

esp_err_t dot_host_stop(void)
{
    if ( !s_server )
    {
        return ESP_OK;
    }
    esp_err_t rc = httpd_stop(s_server);
    if ( ESP_OK == rc )
    {
        s_server = NULL;
        s_read_status = NULL;
    }
    return rc;
}

esp_err_t dot_host_start(dot_host_status_fn callback)
{
    if ( s_server )
    {
        return ESP_ERR_INVALID_STATE;
    }
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.max_open_sockets = CLIENT_SOCKETS;
    config.stack_size = SERVER_STACK;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = IO_TIMEOUT;
    config.send_wait_timeout = IO_TIMEOUT;
    esp_err_t rc = httpd_start(&s_server, &config);
    if ( ESP_OK != rc )
    {
        return rc;
    }
    s_read_status = callback;
    const httpd_uri_t api = {.uri = "/api/status", .method = HTTP_GET, .handler = status};
    const httpd_uri_t files = {.uri = "/*", .method = HTTP_GET, .handler = serve};
    if ( callback )
    {
        rc = httpd_register_uri_handler(s_server, &api);
    }
    if ( ESP_OK == rc )
    {
        rc = httpd_register_uri_handler(s_server, &files);
    }
    if ( ESP_OK != rc )
    {
        dot_host_stop();
    }
    return rc;
}
