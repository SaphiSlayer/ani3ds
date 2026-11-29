/* native check of the data the graphical interface shows: ./th [query] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "net.h"
#include "scrape.h"

static void lg(const char *fmt, ...) { va_list a; va_start(a, fmt); vfprintf(stderr, fmt, a); va_end(a); }

static void show(const char *tag, const anime_t *a)
{
    printf("  %s %s al:%s | %s | %s %s %s | sub %d dub %d eps %d dur %d | score %d | latest %d | next %d %s | color %08x\n"
           "     genres: %s | studio: %s\n     cover: %s\n     backdrop: %s\n     banner: %s\n     desc(%zu): %.160s\n",
           tag, a->id, a->al, a->title, a->type, a->status, a->season, a->sub, a->dub, a->eps, a->dur, a->score, a->latest,
           a->next_ep, a->next_at, a->color, a->genres, a->studio, a->cover, a->backdrop, a->banner, strlen(a->desc), a->desc);
}

int main(int argc, char **argv)
{
    const char *q = argc > 1 ? argv[1] : "frieren";
    char err[256];
    net_log = lg;
    net_init(NULL);
    home_t h;
    static const char *names[HOME_N] = { "spotlight", "latest sub", "latest dub", "airing", "upcoming" };
    if (ani_home(&h, err, sizeof err)) printf("home failed: %s\n", err);
    else
        for (int s = 0; s < HOME_N; s++) {
            printf("== %s: %d\n", names[s], h.n[s]);
            for (int i = 0; i < h.n[s] && i < 2; i++) show("", &h.v[s][i]);
        }
    anime_t *a;
    int n = ani_search(q, &a, err, sizeof err);
    printf("== search '%s': %d %s\n", q, n, n <= 0 ? err : "");
    for (int i = 0; i < n && i < 2; i++) show("", &a[i]);
    if (n <= 0) return 1;
    anime_t info = a[0];
    episode_t *e;
    int ne = ani_show(info.id, &info, &e, err, sizeof err);
    printf("== show: %d episodes %s\n", ne, ne <= 0 ? err : "");
    show("info", &info);
    for (int i = 0; i < ne; i++)
        if (i < 3 || i >= ne - 1)
            printf("  ep %s '%s' img %s air %s dur %d filler %d\n     %.120s\n", e[i].num, e[i].title, e[i].img, e[i].air, e[i].dur,
                   e[i].filler, e[i].desc);
    free(e);
    free(a);
    ani_home_free(&h);
    return 0;
}
