/* An empty tls-check file runs a handshake-only field check before any GUI workers
 * start. Testers may add one HTTPS origin per line to test current media hosts. */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <mbedtls/ssl.h>
#include "net.h"
#include "pb.h"
#include "app.h"
#include "vp.h"

/* Pinned 2.28.8 diagnostic binary only. Inspect the current five-byte record
 * header on its existing failure path. No payloads, certificate data or
 * session keys are copied. Do not change the backend return value. */
int __real_mbedtls_ssl_handshake(mbedtls_ssl_context *ssl);
int __wrap_mbedtls_ssl_handshake(mbedtls_ssl_context *ssl)
{
    int rc = __real_mbedtls_ssl_handshake(ssl);
    if (rc == MBEDTLS_ERR_SSL_INVALID_RECORD) {
        const unsigned char *h = ssl->in_hdr;
        const char *kind = "unavailable";
        if (h && ssl->in_left >= 5) {
            if (!memcmp(h, "HTTP/", 5)) kind = "plaintext HTTP/";
            else if (*h >= 20 && *h <= 23) kind = "TLS record type";
            else kind = "unrecognized";
        }
        app_log("invalid record host=%.120s state=%d header=%s", ssl->hostname ? ssl->hostname : "unknown",
                ssl->state, kind);
        if (h && ssl->in_left >= 5 && *h >= 20 && *h <= 23)
            app_log("record type=%u version=%u.%u advertised=%u", h[0], h[1], h[2], (unsigned)(h[3]*256+h[4]));
    }
    return rc;
}

int tls_count_image_connections;
static const char *const controls[] = {
    "https://hls.krussdomi.com", "https://st1.advancedairesearchlab.xyz",
    "https://fielddewice-31.trail29.top", "https://coralarch.coastowl.top",
    "https://vault-6.keeply.top", "https://vault-7.keeply.top",
    "https://fetch.nexabloom.top"
};

static int trace(CURL *e, curl_infotype type, char *data, size_t len, void *u)
{
    if (type != CURLINFO_TEXT) return 0;
    const char *prefix[] = {"  Trying ", "Trying ", "Connected to ", "mbedTLS reusing session"};
    for (unsigned i = 0; i < sizeof prefix / sizeof prefix[0]; i++)
        if (len >= strlen(prefix[i]) && !memcmp(data, prefix[i], strlen(prefix[i]))) {
            app_log("probe %.*s", (int)(len < 150 ? len : 150), data);
            break;
        }
    return 0;
}

static void probe(const char *origin)
{
    CURL *e = curl_easy_init();
    if (!e) return;
    pb_curl_prepare(e);
    curl_easy_setopt(e, CURLOPT_SHARE, NULL);
    curl_easy_setopt(e, CURLOPT_URL, origin);
    curl_easy_setopt(e, CURLOPT_CONNECT_ONLY, 1L);
    curl_easy_setopt(e, CURLOPT_FRESH_CONNECT, 1L);
    curl_easy_setopt(e, CURLOPT_VERBOSE, 1L);
    curl_easy_setopt(e, CURLOPT_DEBUGFUNCTION, trace);
    curl_easy_setopt(e, CURLOPT_TIMEOUT, 9L);
    char eb[CURL_ERROR_SIZE];
    curl_easy_setopt(e, CURLOPT_ERRORBUFFER, eb);
    /* First connection has an empty private cache. Second can offer the saved
     * session if the backend retained one. Trace records any actual offer. */
    for (int pass = 0; pass < 2; pass++) {
        eb[0] = 0;
        app_log("probe %s pass %d", origin + 8, pass + 1);
        u64 start = osGetTime();
        CURLcode rc = curl_easy_perform(e);
        char *peer = NULL;
        curl_easy_getinfo(e, CURLINFO_PRIMARY_IP, &peer);
        app_log("probe result curl=%d peer=%s elapsed=%lums %s", rc,
                peer && *peer ? peer : "unknown", (unsigned long)(osGetTime() - start), eb);
    }
    curl_easy_cleanup(e);
}

static void player_log(const char *line) { app_log("%s", line); }

static int origin_ok(const char *url)
{
    if (strncmp(url, "https://", 8)) return 0;
    const char *host = url + 8;
    return *host && host[strspn(host, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:")] == 0;
}

int tls_check_run(void)
{
    FILE *field = fopen("sdmc:/3ds/ani3ds/tls-check", "r");
    FILE *lab = fopen("sdmc:/3ds/ani3ds/tls-lab", "r");
    if (!field && !lab) return 0;
    const curl_version_info_data *v = curl_version_info(CURLVERSION_NOW);
    app_log("check %s %s async_dns=%d TLS input=%d", v->version, v->ssl_version,
            !!(v->features & CURL_VERSION_ASYNCHDNS), MBEDTLS_SSL_IN_CONTENT_LEN);
    printf("Ani3DS TLS check running...\n");
    char line[512];
    if (lab) {
        const vp_ui ui = {.log = player_log};
        vp_set_ui(&ui);
        while (fgets(line, sizeof line, lab)) {
            line[strcspn(line, "\r\n")] = 0;
            if (!strncmp(line, "play http://", 12)) {
                char err[160];
                u64 start = osGetTime();
                int rc = vp_play(line + 5, NULL, "Ani3DS network test", err, sizeof err);
                app_log("lab returned rc=%d elapsed=%lums opens=%d reason=%s", rc,
                        (unsigned long)(osGetTime() - start), vp_net_stats.opens, err);
            } else if (!strncmp(line, "covers ", 7)) {
                tls_count_image_connections = 1;
                CURL *worker = curl_easy_init();
                for (int run = 0; worker && run < 4; run++) {
                    int reuse = run == 1 || run == 2;
                    for (int i = 0; i < 4; i++) {
                        long status; size_t n = 0; char err[160];
                        u64 start = osGetTime();
                        char *p = reuse ? net_image_get(worker, line+7, &status, &n, err, sizeof err)
                                        : net_get(line+7, NULL, &status, &n, err, sizeof err);
                        app_log("cover run=%d i=%d reuse=%d status=%ld bytes=%lu ms=%lu",run,i,reuse,status,
                                (unsigned long)n,(unsigned long)(osGetTime()-start));
                        free(p);
                    }
                }
                if (worker) curl_easy_cleanup(worker);
                tls_count_image_connections = 0;
            }
        }
        vp_set_ui(NULL);
        fclose(lab);
    }
    if (field) {
        int custom = 0;
        while (fgets(line, sizeof line, field)) {
            line[strcspn(line, "\r\n")] = 0;
            if (origin_ok(line)) { probe(line); custom++; }
        }
        if (!custom)
            for (unsigned i=0; i<sizeof controls / sizeof controls[0]; i++) probe(controls[i]);
        fclose(field);
    }
    app_log("TLS check complete");
    return 1;
}
