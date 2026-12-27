/*
 * crashtest — misbehaves on purpose, to prove the fallbacks on hardware
 * (docs/safety.md). Experimental: never in release bundles.
 *
 * Setting "mode" (config/crashtest.conf):
 *   none   do nothing (default)
 *   init   crash inside tg_mod_init      → suspect named via breadcrumb, stock UI
 *   fail   return an error from init     → start reported unhealthy, stock UI
 *   later  crash 45 s after each start   → after the health check: respawn, then crash loop → stock UI (4 minutes)
 *   hang   block the UI's main thread in init → no health report → stock UI after 35 s
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "tg.h"

TG_MOD("crashtest");

/* After tgd's health check (35 s), and still three times within its crash window (120 s). */
#define LATER_S 45

/* A real fault: a raised signal does not come again when the loader's handler returns, so the UI
 * would go on. The address is in this library, so the crash record names it. */
static int *volatile nowhere;
static void crash(void) { *nowhere = 0; }

static void *later(void *arg) {
    (void)arg;
    sleep(LATER_S);
    crash();
    return NULL;
}

__attribute__((visibility("default"))) int tg_mod_init(const tg_host *h) {
    char mode[16] = "none";
    h->cfg_get(NULL, "mode", mode, sizeof mode);
    TG_LOG(h, TG_WARN, "crashtest mode=%s", mode);
    if (!strcmp(mode, "init")) crash();
    if (!strcmp(mode, "fail")) return -1;
    if (!strcmp(mode, "hang")) for (;;) pause();
    if (!strcmp(mode, "later")) {
        pthread_t t;
        pthread_create(&t, NULL, later, NULL);
        pthread_detach(t);
    }
    return 0;
}
