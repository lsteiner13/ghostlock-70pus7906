/* slabprobe: measure which kmalloc cache (and therefore which slab order) an
 * AF_UNIX SOCK_STREAM send() of N bytes actually consumes.
 *
 * Why: the reclaim spray needs a kernel data allocation that (a) lives in a
 * single 4 KB page so it can directly reuse a freed order-0 mm_struct slab,
 * and (b) starts exactly at the page base so payload byte 0 == page_base.
 * alloc_skb() adds the skb_shared_info tail, so the send() size that maps to
 * kmalloc-4k is NOT 4096. Measure instead of guessing.
 *
 * usage: slabprobe <len> [count]
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>

static long long cache_objs(const char *name, int *objperslab, int *pagesperslab)
{
    FILE *f = fopen("/proc/slabinfo", "r");
    char line[512], nm[128];
    long long active = -1, num = -1;
    int sz = 0, ops = 0, pps = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%127s %lld %lld %d %d %d", nm, &active, &num, &sz, &ops, &pps) != 6)
            continue;
        if (strcmp(nm, name) == 0) {
            fclose(f);
            if (objperslab) *objperslab = ops;
            if (pagesperslab) *pagesperslab = pps;
            return num;
        }
    }
    fclose(f);
    return -1;
}

int main(int argc, char **argv)
{
    size_t len = argc > 1 ? strtoul(argv[1], 0, 0) : 8192u;
    int n = argc > 2 ? atoi(argv[2]) : 256;
    static const char *names[] = {"kmalloc-1k", "kmalloc-2k", "kmalloc-4k",
                                  "kmalloc-8k", "kmalloc-16k", "mm_struct"};
    long long before[8], after[8];
    int ops[8], pps[8];
    for (int i = 0; i < 6; i++)
        before[i] = cache_objs(names[i], &ops[i], &pps[i]);

    int (*sv)[2] = calloc(n, sizeof(*sv));
    if (!sv) return 1;
    for (int i = 0; i < n; i++) {
        if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv[i])) {
            printf("socketpair failed at %d: %s\n", i, strerror(errno));
            n = i;
            break;
        }
        int snd = 1 << 20;
        setsockopt(sv[i][0], SOL_SOCKET, SO_SNDBUF, &snd, sizeof snd);
    }
    char *buf = calloc(1, len);
    int ok = 0;
    for (int i = 0; i < n; i++) {
        ssize_t r = send(sv[i][0], buf, len, 0);
        if (r == (ssize_t)len) ok++;
        else printf("send[%d] -> %zd errno=%d\n", i, r, errno);
    }
    for (int i = 0; i < 6; i++)
        after[i] = cache_objs(names[i], 0, 0);

    printf("len=%zu count=%d sent=%d\n", len, n, ok);
    for (int i = 0; i < 6; i++) {
        long long d = after[i] - before[i];
        printf("%-18s before=%-8lld after=%-8lld delta=%-8lld objs/slab=%d pages/slab=%d order=%d\n",
               names[i], before[i], after[i], d, ops[i], pps[i],
               pps[i] >= 1 ? pps[i] - 1 : -1);
    }
    return 0;
}