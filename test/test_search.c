/* search paging check: build/ts "conan" [pages] */
#include <stdio.h>
#include <stdlib.h>
#include "scrape.h"
#include "net.h"

int main(int argc, char **argv)
{
    const char *q = argc > 1 ? argv[1] : "conan";
    int pages = argc > 2 ? atoi(argv[2]) : 3, total = 0;
    char cur[512] = "", next[512], err[200];
    net_init(NULL);
    for (int p = 0; p < pages; p++) {
        anime_t *r;
        int n = ani_search_page(q, cur, &r, next, sizeof next, err, sizeof err);
        printf("page %d: %d results, next %.16s%s\n", p + 1, n, next, next[0] ? "..." : "(none)");
        if (n > 0) { printf("   first: %s | last: %s\n", r[0].title, r[n - 1].title); total += n; free(r); }
        if (n <= 0 || !next[0]) break;
        snprintf(cur, sizeof cur, "%s", next);
    }
    printf("total %d\n", total);
    return 0;
}
