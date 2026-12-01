/* slabprobe2: which allocator serves an AF_UNIX send() of N bytes?
 * Diffs every slab cache (not just a fixed list) and /proc/buddyinfo so we can
 * tell kmalloc-N from a kmalloc_large / page-frag buddy allocation. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>

#define MAXC 64
static char names[MAXC][64];
static long long vals[MAXC];
static int nc;

static void snap(void)
{
    FILE *f = fopen("/proc/slabinfo", "r");
    char line[512], nm[64];
    long long a, n;
    int sz, ops, pps;
    nc = 0;
    if (!f) return;
    while (fgets(line, sizeof line, f) && nc < MAXC) {
        if (sscanf(line, "%63s %lld %lld %d %d %d", nm, &a, &n, &sz, &ops, &pps) != 6)
            continue;
        snprintf(names[nc], sizeof names[nc], "%s", nm);
        vals[nc] = n;
        nc++;
    }
    fclose(f);
}

static void buddy(void)
{
    FILE *f = fopen("/proc/buddyinfo", "r");
    char line[512];
    if (!f) return;
    while (fgets(line, sizeof line, f)) fputs(line, stdout);
    fclose(f);
}

int main(int argc, char **argv)
{
    size_t len = argc > 1 ? strtoul(argv[1], 0, 0) : 8192u;
    int n = argc > 2 ? atoi(argv[2]) : 256;
    static char on[MAXC][64];
    static long long ov[MAXC];
    int onc;

    snap();
    memcpy(on, names, sizeof on);
    memcpy(ov, vals, sizeof ov);
    onc = nc;

    int (*sv)[2] = calloc(n, sizeof(*sv));
    for (int i = 0; i < n; i++) {
        if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv[i])) { n = i; break; }
        int snd = 1 << 20;
        setsockopt(sv[i][0], SOL_SOCKET, SO_SNDBUF, &snd, sizeof snd);
    }

    printf("== buddyinfo BEFORE send ==\n");
    buddy();

    char *buf = calloc(1, len);
    int ok = 0;
    for (int i = 0; i < n; i++)
        if (send(sv[i][0], buf, len, 0) == (ssize_t)len) ok++;

    printf("== buddyinfo AFTER %d x %zu B (sent=%d) ==\n", n, len, ok);
    buddy();

    printf("== slab caches with nonzero delta ==\n");
    for (int i = 0; i < nc; i++) {
        long long b = -1;
        for (int j = 0; j < onc; j++)
            if (!strcmp(on[j], names[i])) { b = ov[j]; break; }
        if (b >= 0 && vals[i] != b)
            printf("%-24s %lld -> %lld (delta %+lld)\n", names[i], b, vals[i], vals[i] - b);
    }
    return 0;
}